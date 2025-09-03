/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name            :  Fusion 1 (F1)
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name                  :  shim_audioout.h
 *  Author                      :
 *  Originated                 :
 *
 *  Description               :  Header file of Audio Output Module
 *
 ******************************************************************************/
#ifndef SHIM_AUDIOOUT_H
#define SHIM_AUDIOOUT_H

/******************************************************************************
 *  Variable declarations - Audio Output Device (AUDIO_OUT_PUT_SUPPORTED)
 *******************************************************************************/
 
 /*
    CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505
 */
#ifdef AUDIO_OUT_PUT_SUPPORTED
typedef struct _shim_audio_output {
	int                                fd;                           /* the file descriptor of the audio decoder*/
	AudioOutputCapsEx	 capsEx;                  /*caps of the audio output device*/
	SHIM_MUTE_STATUS      mute;                      /*mute status*/
    int16_t               attenuation;                                    /*attenuation */
	SHIM_DEVICE_STATE     state;                      /* STATE of the device*/
    int               attenuation_offset;        /*This is valid in case of Decoder caps V5 and above*/
}SHIM_AUDIO_OUTPUT;
#endif
#endif /* SHIM_AUDIOOUT_H */


