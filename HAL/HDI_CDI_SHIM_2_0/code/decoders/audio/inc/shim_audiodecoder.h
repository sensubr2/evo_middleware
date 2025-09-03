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
*  File Name           :  shim_audiodecoder.h
*  Author               :  
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of audio decoder module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
*******************************************************************************/
/*CQ=>ULive00476450-Shim has to use cdi proxy for polling on audio and video decoders v1.35 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91 */
/*
    CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95
    CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505
*/

#ifndef SHIM_ADECODER_H
#define SHIM_ADECODER_H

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
#include <demuxelementaryfilter.h>
#include <pcmplayer.h>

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
#include "hdicore.h" /* driver sync sem */

#include "drvinit.h"
#include "drvaudioout.h"
#include "drvvideoout.h"
#include "cdi_proxy.h"
//#include "h2c_av.h"

#define AUDIO_STATE_CHANGED          (0x01)                     /* bit 0 */
#define AUDIO_CODING_CHANGED         (0x02)                     /* bit 1 */
#define AUDIO_DECODING_CHANGED       (0x04)                     /* bit 2 */
#define MAX_TRANSCODE_FORMATS_SUPPORTED (5)                     /*  Maximum number of transcode formats supported */
                                                                /*  While configuring the SPDIF/HDMI if transcoding is required we need to lookup if the the  */
                                                                /*  transcode requested for is supported. For this lookup we would need a max no of transcode supported */
                                                                /*  to avoid un-necessary checks.*/

#define AUDIO_DECODER_OPEN           iCDIP_open

#define MALLOC                       malloc

typedef struct _shim_audio_decoder {
    int                          fd;                          /* the file descriptor of the audio decoder*/
    char                         devName[NDS_MAX_DEV_LENGTH]; /* Name of the device*/
    OS_EVENT                     *sem;                        /* Semaphore to protect the data structure */
    AudioDecoderCapsEx           capsEx;                      /* Audio decoder caps*/
    AudioDecoderConfigurationEx2 config;                      /* Audio decoder configuration*/
    AudioDecoderConfigurationEx3 configEx3;                   /* Audio decoder configuration for SVP */
    BOOLEAN                      bIsSecure;       /* True indicates decoder configured as SECURE mode, false indicates decoder configured as Non Secure mode */
    BOOLEAN                      bIsCapableSecurePipeline;

    BOOLEAN                      bPlayingFromMemory ;         /* flag indicating decoder is decoding from memory*/
    ULONG                        eventQualifierOfClipInMemory;/* event qualifier for play from memory request*/ 
    SHIM_DECODER_STATES          state;                       /* STATE of the device*/
    int                          mode;
    DemuxElementaryfilter        audio_esfilter_config;       /* Save the es filter configuration used in live */
    int                          audio_esfilter_fd;
    bool                         core_started_decoder;        /* this flag indicates that the audio decoder is started by core */

	AudioDecoderCodecTranscodeCaps *transcodecapsEx;          /* Transcode Caps of the Audio decoder */
    uint32_t  curr_transcode_output_format;                   /* Current Transcode Output Format Required */

	XCONNECTION                  xconnection;           /* XConnection associated with the decoder */ 	 
}SHIM_AUDIO_DECODER;

#endif
