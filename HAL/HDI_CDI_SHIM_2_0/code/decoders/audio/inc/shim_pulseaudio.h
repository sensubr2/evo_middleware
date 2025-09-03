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
#ifndef SHIM_PULSEAUDIO_H
#define SHIM_PULSEAUDIO_H
#include <audiocapture.h>

HDI_STATUS SHIMInitializePulseAudio(AudioCapturePCMStreamFormat *stream_audio_format);
HDI_STATUS SHIMTerminatePulseAudio(void);
HDI_STATUS SHIMPulseAudioStreamFormatChange(AudioCapturePCMStreamFormat *stream_audio_format);
HDI_STATUS SHIMPulseFlushAudioBuffer(void);
HDI_STATUS SHIMPulseMuteUnMute(int mute_status);
HDI_STATUS SHIMPulseSetVolume(int vol_level);
int SHIMGetPulseAudioState(void);
void SHIMPulseAudioBufferRead(uint8_t* buffer, uint32_t* bytes_read);
HDI_STATUS SHIMPulseAudioBufferWrite(uint8_t* buffer, uint32_t buffer_size);
void SHIMPulseConvertMStoBytes(uint32_t time_ms, uint32_t*bytes);
#endif
