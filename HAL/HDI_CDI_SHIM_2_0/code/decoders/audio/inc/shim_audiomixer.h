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
*  File Name           :  shim_audiomixer.h
*  Author               :
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of Audio Mixer module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
*******************************************************************************/
/* ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated--v1.50 */
 /*ULive01145331-Karaoke changes on SHIM_2.0_MAIN 2.52*/
/*
    CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
    CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505
*/

#ifndef SHIM_AVMIXER_H
#define SHIM_AVMIXER_H

/******************************************************************************
 *  Variable declarations - Audio Mixer (AUDIO_MIXER_SUPPORTED)
 *******************************************************************************/
#ifdef AUDIO_MIXER_SUPPORTED
 #define SHIM_AUDIO_MIXER_TOTAL_WEIGHT 1 /* total combined weight of audiomixer input devices */

enum
{
	PORT_AUDIO_DECODER=0,
	PORT_PCM_PLAYER
};

typedef struct _shim_audio_mixer_port_info {
	AudioMixerPortAttach portDeviceInfo; /* audio mixer port attachments information*/
	BOOLEAN  bPortIsEmpty;                                                        /*flag indicating port is empty*/
}SHIM_AUDIO_MIXER_PORT_INFO;

typedef struct _shim_audio_mixer {
	int                                             fd;               /* the file descriptor of the audio mixer*/
	AudioMixerCapsEx                      capsEx; /*caps of audio mixer*/
	AudioMixerConfiguration              config; /*config of audio mixer*/
	AudioMixerPortConfiguration        *pPortConfig; /*port config*/
	AudioMixerMixConfiguration         MixConfig;
        int                                                num_attachedports;/*number of ports used*/
       AudioMixerOutputPortConfiguration  *mixerOutputPortConfiguration;
       AudioMixerConfigurationEx            configEx;
	SHIM_AUDIO_MIXER_PORT_INFO *pPortInfo; /*info of ports*/
	SHIM_DEVICE_STATE                  state;          /*state of audio mixer*/
     int                                              MaxAudioMixerAttenuation;
     OS_EVENT                        *pSem;                                  /*  Semaphore to synchronize audiomixer calls*/
}SHIM_AUDIO_MIXER;







#endif
#endif /* SHIM_AVMIXER_H */
