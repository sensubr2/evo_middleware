/*****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd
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
 *  File Name           :  shim_audioencoder.h
 *  Author               :
 *  Originated          :  06/Mar/2013
 *
 *  Description         :  Implementation of Video encoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. Clearcase for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:Sivakumar Arumugam                             $$Date:        $
 *******************************************************************************/
/* CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373 */
#ifndef __SHIM_AUDIO_ENCODER_H__
#define __SHIM_AUDIO_ENCODER_H__
 
#include "type.h"
#include "hditype.h"
#include "ucos.h"
#include "swconfig.h"
#include "hdishim_transcoder.h"
#include "drvinit.h"
#include "audioencoder.h"
 
typedef struct _shim_encoder_mpegisocaps
{
    uint32_t  features;
    
}SHIM_AUDIO_ENCODER_MPEG_ISO_CAPS;


typedef struct _shim_audioencoder_sample_rates
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevel;
    uint32_t  sampleRate;
    uint32_t numofbitrates;
    uint32_t *bitrates;
      
}SHIM_AUDIO_ENCODER_BIT_RATE_CAPS;

   

typedef struct _shim_audio_encoder_profile_level_caps
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevel;
    uint32_t  sampleRates;
    uint32_t NumSampleRatesSupp;   
    SHIM_AUDIO_ENCODER_BIT_RATE_CAPS *bitratecaps;
    
}SHIM_AUDIO_ENCODER_PROFILE_LEVEL_CAPS;

typedef struct _shim_encoder_codec_profile_caps
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfile;
    uint32_t  encodedFormatProfileLevels;
    uint32_t NumLevelSupp;
    SHIM_AUDIO_ENCODER_PROFILE_LEVEL_CAPS *profilelevelcaps;
    
}SHIM_AUDIO_ENCODER_CODEC_PROFILE_CAPS;

typedef struct _shimaudio_enc_codec_caps
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfiles;
    uint32_t  NumProfilesSup;
    SHIM_AUDIO_ENCODER_CODEC_PROFILE_CAPS *profilecaps;
    uint32_t  features;
    uint8_t   rateControls;
    union
    {
        SHIM_AUDIO_ENCODER_MPEG_ISO_CAPS  mpegISO;
    } u;
   
}SHIM_AUDIO_ENCODER_CODEC_CAPS;

typedef struct _audio_enc_caps
{
    uint32_t  features;
    uint32_t  encodedFormats;
    uint32_t   numcodecssup;
    SHIM_AUDIO_ENCODER_CODEC_CAPS *codeccaps;
    uint8_t   sharedHardwareEncoderIndex;
    uint8_t   numSourceConnections;
} SHIM_AUDIO_ENCODER_CAPS;

 typedef struct _shim_audio_encoder
{
   int fd;/*audio encoder file descriptor*/
   OS_EVENT                     *sem;      /* Semaphore to protect the instance of the encoder */
   char                         devName[NDS_MAX_DEV_LENGTH];  /* Encoder device name */
   ENCODER_STATES    state; /*Audio encoder states*/
   SHIM_AUDIO_ENCODER_CAPS enccaps; /*Audio encoder caps*/
   uint32_t                     versions;   
   char**                        sourcename; /*List of source names*/
   uint32_t                    subscribed_events;  /* Video encoder events subscribed */
   AudioEncoderConfigure   encconfg; /*Audio encoder configured params*/
   int                               transcodernumber; /*which transcoder is using this audio encoder*/
   int                              encodersource; /*encoder source attached*/
   
}SHIM_AUDIO_ENCODER;


/******************************************************FUNCTIONS******************************************/
HDI_STATUS SHIM_ConfigureAudioEncoder (int transcoder);

#endif/*__SHIM_AUDIO_ENCODER_H__*/

