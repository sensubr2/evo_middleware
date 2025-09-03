/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_audioencoder.c
 *  Author               :
 *  Originated          :  06/Mar/2013
 *
 *  Description         :  Implementation of audio encoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. Clearcase for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:Sivakumar Arumugam                             $$Date:        $
 *******************************************************************************/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/ 
/*CQ=>ULive01506568 - Transcoding support in SHIM CI_397*/
/*CQ=>ULive02216821 - Audio encoder capabilities not returned properly CI_487*/


#include "shim_debug.h"
#include "shim_audioencoder.h"
#include <fcntl.h>
#include "errno.h"
#include "shim_decoder.h"
#include "shim_audiodecoder.h"
#include "swconfig.h"
#include "shim_utils.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(AENC_SHIM)
XDEBUG_DEFINE_FILE("shim_audioencoder.c", AENC_SHIM)
static const char *shim_ver = "AENC_SHIM 2.0";
SHIM_XDebugLog(audioenc,AENC_SHIM)
#endif

#ifdef SHIM_TRANSCODING_FEATURE

SHIM_AUDIO_ENCODER   gAudioEncoder[MAX_NO_AUDIO_ENCODER];
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[MAX_NUM_OF_TRANSCODERS];
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[MAX_NUM_LOGICAL_DECODER];
extern SHIM_AUDIO_DECODER gAudioDecoder[MAX_NO_AUDIO_DECODER];

HDI_STATUS SHIMInitAudioEncoderDataStructures(void);
HDI_STATUS SHIMSetupAudioEncoder(int encoder );
HDI_STATUS   SHIM_GetAudioEncoderCodecProfileLevelCapabilities(DEVICE_NO audioencoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps);
HDI_STATUS SHIM_GetAudioEncoderCodecProfileLevelBitrateCaps( DEVICE_NO audioencoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_BIT_RATE_CAPABILITIES * profile_level_caps);
HDI_STATUS SHIM_ConfigureAudioEncoder (int transcoder);
HDI_STATUS SHIM_TermAudioEncoder(int transcoder);
HDI_STATUS SHIM_GetAudioEncoderCaps(DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_CAPABILITIES *codec_caps);
HDI_STATUS  SHIM_FillAudioEncoderConfig(DEVICE_NO audioencoder, AUDIO_ENCODER_CONFIG *config);
HDI_STATUS SHIM_SetAudioEncoderState( int encoder, ENCODER_STATES encState );

/******************************************externs*****************************/
extern HDI_STATUS SHIMDeattachAudioMixer(int audiomixerid,char *devname);
extern HDI_STATUS SHIMDeattachSPDIFDevice( int iSPDIFindex,int decoderNumber );
extern HDI_STATUS SHIMAttachAudioMixer(int audiomixer,char *device);
extern HDI_STATUS SHIM_MuxerAttachSource(int transcoder,char*sourcename,TRANSCODER_STREAM_COMPS comptype);

/******************************************static*****************************/
static BOOLEAN SHIM_CheckIfEncoderSourceAlreadyIsInUsed(int  encodersource);

/******************************************************************************
 * Function:      SHIMInitAudioEncoderDataStructures()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize the video encoder data structures
 ******************************************************************************/
HDI_STATUS SHIMInitAudioEncoderDataStructures(void)
{
   int count;

   for(count=0;count < MAX_NO_AUDIO_ENCODER;++count)
   {
      gAudioEncoder[count].fd = -1;   
      gAudioEncoder[count].sem =  NULL;
      
      memset(gAudioEncoder[count].devName,0x0,NDS_MAX_DEV_LENGTH);
      memset(&gAudioEncoder[count].enccaps,0x0,sizeof(SHIM_AUDIO_ENCODER_CAPS));      
      memset(&gAudioEncoder[count].encconfg,0x0,sizeof(AudioEncoderConfigure));            
      gAudioEncoder[count].sourcename = NULL;
      gAudioEncoder[count].versions = 0;

      gAudioEncoder[count].subscribed_events = 0;      
      gAudioEncoder[count].state = ENCODER_CLOSED;
      gAudioEncoder[count].transcodernumber = -1;
      gAudioEncoder[count].encodersource = -1;
   }

   return OK;
}


/******************************************************************************
 * Function:      SHIMSetupAudioEncoder()
 * Inputs:         decoder - Identifies the encoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the Audio encoder device and retrieves its capabilities.
 ******************************************************************************/
HDI_STATUS SHIMSetupAudioEncoder(int encoder )
{
   int rval = -1,count_temp;
   HDI_STATUS result = OK;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"encoder %d",encoder);

   do
   {
          /* Open the audio encoder device */
          sprintf(gAudioEncoder[encoder].devName, "%s%u", AUDIO_ENCODER_DEVICE_X, encoder);
          if((gAudioEncoder[encoder] .fd = AUDIOENCODER_OPEN(gAudioEncoder[encoder].devName,flags)) == -1)
         {
            AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to open the encoder device:%s",gAudioEncoder[encoder].devName);            
            result = NOT_OK;
            break;
         }
         else
         {
            AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"opened the encoder device:%s successfully",gAudioEncoder[encoder].devName);                     
            gAudioEncoder[encoder].state = ENCODER_OPENED;         
            
            AUDIOENCODER_IOCTL(gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CAPS_EX_VERSIONS,&gAudioEncoder[encoder].versions);

            switch(gAudioEncoder[encoder].versions)
            {
               case AUDIO_ENCODER_CAP_V0:
               {
                  AudioEncoderCapsV0 encapsv0;
                  AudioEncoderCapsEx   enccaps;/*Audio encoder caps*/   
                  ConnectionName       sourcename;
                  
                    AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"audio encoder caps v0 is supported for encoder:%d",encoder);                     


                    enccaps.capability = &encapsv0;
                    enccaps.capabilitySize = sizeof(AudioEncoderCapsV0);
                    enccaps.version     = AUDIO_ENCODER_CAP_V0;

                    if ((rval = AUDIOENCODER_IOCTL(gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CAPS_EX,&enccaps)) ==  -1) 
                     {
                        AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"audio encoder get caps failed for encoder:%d",encoder);                                             
                        result = NOT_OK;
                     }
                    else
                     {
                        AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"encodedFormats:%d supported",encapsv0.encodedFormats);
                     
                         gAudioEncoder[encoder].enccaps.encodedFormats = encapsv0.encodedFormats;
                         gAudioEncoder[encoder].enccaps.features              = encapsv0.features;
                         gAudioEncoder[encoder].enccaps.numSourceConnections  = encapsv0.numSourceConnections;
                         gAudioEncoder[encoder].enccaps.sharedHardwareEncoderIndex  = encapsv0.sharedHardwareEncoderIndex;
                           
                         gAudioEncoder[encoder].sourcename = malloc(encapsv0.numSourceConnections * sizeof(char*));
                         
                        for(count_temp=0;count_temp<encapsv0.numSourceConnections;++count_temp)
                        {
                           sourcename.connectionIndex = count_temp;
                           sourcename.device.name  =  malloc(NDS_MAX_DEV_LENGTH);
                           sourcename.device.length  = NDS_MAX_DEV_LENGTH;
                           if( (rval = AUDIOENCODER_IOCTL(gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CONNECTION_NAME,&sourcename)) == -1)
                           {
                              AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to get source connection name Index:%d for audio encoder:%d",count_temp,encoder);
                              result = NOT_OK;
                           }
                           else
                           {
                              gAudioEncoder[encoder].sourcename[count_temp] = sourcename.device.name;
                              AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"sucessfully got the connection index:%d connection name:%s for encoder:%d",count_temp,sourcename.device.name,encoder);                                                            
                           }
                        }  
                     }

                    if (OK == result)
                    {
                      int encodedformat,count=0,encodedprofile,count1=0,encodedlevel,count2=0,count3 = 0;
                      unsigned long samplerate;
                      AudioEncoderCodecCaps audiocodeccaps;
                      AudioEncoderCodecProfileCaps audiocodecprofilecaps;
                      AudioEncoderCodecProfileLevelCaps codeclevelcaps;
                      AudioEncoderCodecProfileNumBitRates profilenumbitrates;
                      AudioEncoderCodecProfileBitRateCaps codecbitratecaps;
                      
                      count = SHIM_Count_Bits(gAudioEncoder[encoder].enccaps.encodedFormats);
                      gAudioEncoder[encoder].enccaps.numcodecssup = count;
                      gAudioEncoder[encoder].enccaps.codeccaps = malloc(count * sizeof(SHIM_AUDIO_ENCODER_CODEC_CAPS));

                      encodedformat = 1;
                      count = 0;

                      do
                      {
                        if (gAudioEncoder[encoder].enccaps.encodedFormats & encodedformat)
                        {
                           audiocodeccaps.encodedFormat = encodedformat;
                           if (-1 != AUDIOENCODER_IOCTL(gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CODEC_CAPS,&audiocodeccaps))
                           {
                              AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_ENCODER_GET_CODEC_CAPS success for encodedformat:%d supports encodedFormatProfiles:%d",encodedformat,audiocodeccaps.encodedFormatProfiles);

                              gAudioEncoder[encoder].enccaps.codeccaps[count].encodedFormat = encodedformat;
                              gAudioEncoder[encoder].enccaps.codeccaps[count].encodedFormatProfiles = audiocodeccaps.encodedFormatProfiles;
                              gAudioEncoder[encoder].enccaps.codeccaps[count].features = audiocodeccaps.features;
                              gAudioEncoder[encoder].enccaps.codeccaps[count].rateControls = audiocodeccaps.rateControls;
                              if ( encodedformat ==  AUDIO_ENCODER_ENCODED_MPEG_ISO)
                              {                                 
                                 gAudioEncoder[encoder].enccaps.codeccaps[count].u.mpegISO.features = audiocodeccaps.u.mpegISO.features;
                              }   
                              else
                              {
                                 AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Not Audio MpegISO ");
                              }                              

                              count1 = SHIM_Count_Bits(audiocodeccaps.encodedFormatProfiles);
                               gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps = malloc(count1 * sizeof(AudioEncoderCodecProfileCaps));
                               gAudioEncoder[encoder].enccaps.codeccaps[count].NumProfilesSup = count1;

                              encodedprofile = 1; 
                              count1 = 0;
                              do
                              {
                                 if (gAudioEncoder[encoder].enccaps.codeccaps[count].encodedFormatProfiles & encodedprofile)
                                 {
                                       audiocodecprofilecaps .encodedFormat = audiocodeccaps.encodedFormat;
                                       audiocodecprofilecaps .encodedFormatProfile = encodedprofile;
                                       if (-1 != AUDIOENCODER_IOCTL(gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CODEC_PROFILE_CAPS,&audiocodecprofilecaps) )
                                       {
                                          AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_ENCODER_GET_CODEC_PROFILE_CAPS success for encodedformat:%d  encodedFormatProfile:%d  supports encodedFormatProfileLevels:%d",encodedformat,encodedprofile,audiocodecprofilecaps.encodedFormatProfileLevels);
                                          
                                          gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].encodedFormat = audiocodecprofilecaps.encodedFormat;
                                          gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].encodedFormatProfile = audiocodecprofilecaps.encodedFormatProfile;
                                          gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].encodedFormatProfileLevels = audiocodecprofilecaps.encodedFormatProfileLevels;

                                          count2 = SHIM_Count_Bits(audiocodecprofilecaps.encodedFormatProfileLevels);
                                          gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].NumLevelSupp = count2;
                                          gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps = malloc(count2 * sizeof(AudioEncoderCodecProfileLevelCaps));

                                          encodedlevel = 1;
                                          count2 = 0;

                                          do
                                          {
                                             if ( gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].encodedFormatProfileLevels & encodedlevel )
                                             {      
                                                codeclevelcaps.encodedFormat = audiocodeccaps.encodedFormat;
                                                codeclevelcaps.encodedFormatProfile = audiocodecprofilecaps .encodedFormatProfile;
                                                codeclevelcaps.encodedFormatProfileLevel = encodedlevel;
                                                
                                                if(-1 != AUDIOENCODER_IOCTL( gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS,&codeclevelcaps))
                                                {
                                                   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS success for encodedformat:%d  encodedFormatProfile:%d  encodedlevel:%d supports sampleRates:%d",audiocodeccaps.encodedFormat,audiocodecprofilecaps .encodedFormatProfile,encodedlevel,codeclevelcaps.sampleRates);
                                                
                                                   gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].encodedFormat = codeclevelcaps.encodedFormat;
                                                   gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].encodedFormatProfile = codeclevelcaps.encodedFormatProfile;
                                                   gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].encodedFormatProfileLevel = codeclevelcaps.encodedFormatProfileLevel;
                                                   gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].sampleRates = codeclevelcaps.sampleRates;

                                                    count3 = SHIM_Count_Bits(codeclevelcaps.sampleRates);
                                                    gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].NumSampleRatesSupp = count3;
                                                    gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].sampleRates = codeclevelcaps.sampleRates;
                                                    gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps = malloc(count3 * sizeof(AudioEncoderCodecProfileNumBitRates));

                                                    samplerate = 1;
                                                    count3 = 0;

                                                    do
                                                    {
                                                       if(gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].sampleRates & samplerate)
                                                       {
                                                          profilenumbitrates .encodedFormat = codeclevelcaps.encodedFormat;
                                                          profilenumbitrates .encodedFormatProfile = codeclevelcaps.encodedFormatProfile;
                                                          profilenumbitrates .encodedFormatProfileLevel = encodedlevel;
                                                          profilenumbitrates .sampleRate = samplerate;

                                                          if (-1 != AUDIOENCODER_IOCTL(gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CODEC_PROFILE_NUM_BITRATES,&profilenumbitrates) )
                                                          {
                                                             gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].numofbitrates = profilenumbitrates.numBitRates;
                                                             gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].encodedFormat = profilenumbitrates .encodedFormat;
                                                             gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].encodedFormatProfile = profilenumbitrates .encodedFormatProfile;                                                             
                                                             gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].encodedFormatProfileLevel = profilenumbitrates .encodedFormatProfileLevel;
                                                            gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].sampleRate = profilenumbitrates .sampleRate;                                                             

                                                             codecbitratecaps .encodedFormat = codeclevelcaps.encodedFormat;
                                                             codecbitratecaps .encodedFormatProfile = codeclevelcaps.encodedFormatProfile;
                                                             codecbitratecaps .encodedFormatProfileLevel = encodedlevel;
                                                             codecbitratecaps .numBitRates = profilenumbitrates .numBitRates;
                                                             codecbitratecaps .sampleRate = samplerate;      

                                                              AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio encoder:%d numBitRates:%d",encoder,profilenumbitrates .numBitRates);                                                             


                                                             codecbitratecaps.bitRates = gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].bitrates = malloc(profilenumbitrates .numBitRates * sizeof(uint32_t));


                                                             if (-1 != AUDIOENCODER_IOCTL(gAudioEncoder[encoder].fd,AUDIO_ENCODER_GET_CODEC_PROFILE_BITRATE_CAPS,&codecbitratecaps) )  
                                                             {
                                                               AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio encoder:%d get profile bitrate caps success samplerate%u",encoder,samplerate);
                                                             }
                                                          }
                                                          ++count3;
                                                       }
                                                       samplerate = samplerate << 1;
                                                    }while(count3 < gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].NumSampleRatesSupp);
                                                    
                                                }
                                                ++count2;
                                             }
                                             encodedlevel = encodedlevel << 1;
                                          }while(count2 < gAudioEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].NumLevelSupp);
                                          
                                       }
                                       else
                                       {
                                          AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get codec profile caps");
                                       }
                                    ++count1;   
                                 }
                                 encodedprofile = encodedprofile << 1;
                             }while(count1 < gAudioEncoder[encoder].enccaps.codeccaps[count].NumProfilesSup);
                           }                           
                           ++count;                           
                        }                          
                        encodedformat = encodedformat << 1;
                      }while(count  < gAudioEncoder[encoder].enccaps.numcodecssup);                      
                      
                    }
               }
                  break;
                default:
                {
                     AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid version reported for encoder device:%s",gAudioEncoder[encoder].devName);
                }
            }
            AUDIOENCODER_CLOSE(gAudioEncoder[encoder] .fd);
            gAudioEncoder[encoder] .fd = -1;
            gAudioEncoder[encoder] .state = ENCODER_CLOSED;
         }
          
   }while(0);

     AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"encoder %d",encoder);
     
      return result;
}

/******************************************************************************
 * Function:      SHIM_GetAudioEncoderCodecProfileLevelCapabilities()
 * Inputs:         decoder - Identifies the encoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will get audio encoder codec profile level capabilities
 ******************************************************************************/
HDI_STATUS   SHIM_GetAudioEncoderCodecProfileLevelCapabilities(DEVICE_NO audioencoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps)
{
   HDI_STATUS hdistatus = NOT_OK;
   int count,count1,count2;

   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"audioencoder :%d profile_level_caps:0x%x",audioencoder,profile_level_caps);

   if (audioencoder < MAX_NO_AUDIO_ENCODER)
   {

      for(count=0;count<gAudioEncoder[audioencoder].enccaps.numcodecssup;++count)
      {
          if ( profile_level_caps->encoder_format == gAudioEncoder[audioencoder].enccaps.codeccaps[count].encodedFormat)        
          {
            for (count1=0;count1<gAudioEncoder[audioencoder].enccaps.codeccaps[count].NumProfilesSup;++count1)
            {
               if (profile_level_caps->encoder_format_profile  ==gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].encodedFormatProfile)
               {
                  for (count2=0;count2<gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].NumLevelSupp;++count2)
                  {
                     if (profile_level_caps->encoder_format_profile_level == gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].encodedFormatProfileLevel)
                     {
                        profile_level_caps ->sample_rates = gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].sampleRates;
                        hdistatus = OK;
                        return OK;
                     }
                  }
               }
            }
          }
      }

   }
   else
   {
      AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"audioencoder number is invalid %d",audioencoder);   
   }
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;      
}


HDI_STATUS SHIM_GetAudioEncoderCodecProfileLevelBitrateCaps( DEVICE_NO audioencoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_BIT_RATE_CAPABILITIES * profile_level_caps)
{
   HDI_STATUS hdistatus = OK;
   int count,count1,count2,count3,bitratecount;
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"audioencoder :%d",audioencoder);

   if (audioencoder < MAX_NO_AUDIO_ENCODER)
   {
      for(count=0;count<gAudioEncoder[audioencoder].enccaps.numcodecssup;++count)
      {
          if (profile_level_caps->encoder_format == gAudioEncoder[audioencoder].enccaps.codeccaps[count].encodedFormat)        
          {
            for (count1=0;count1<gAudioEncoder[audioencoder].enccaps.codeccaps[count].NumProfilesSup;++count1)
            {
               if (profile_level_caps->encoder_format_profile ==gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].encodedFormatProfile)
               {
                  for (count2=0;count2<gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].NumLevelSupp;++count2)
                  {
                     if (profile_level_caps->encoder_format_profile_level == gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].encodedFormatProfileLevel)
                     {
                        for (count3=0;count3<gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].NumSampleRatesSupp;++count3)
                        {
                           if (profile_level_caps ->sample_rate == gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].sampleRate)
                           {
                              bitratecount = MAX_NUM_ENCODER_BITRATES;
                              profile_level_caps ->num_bit_rates = gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].numofbitrates;
                              if ( profile_level_caps ->num_bit_rates > bitratecount )
                              {
                                 profile_level_caps ->num_bit_rates = bitratecount; 
                              }                                                            
                              
                              memcpy(profile_level_caps ->bit_rates,gAudioEncoder[audioencoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitratecaps[count3].bitrates,profile_level_caps ->num_bit_rates * sizeof(uint32_t)); 

                              return OK;
                           }
                        }                        
                     }
                  }
               }
            }
          }
      }

   }
   else
   {
      AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"transcoders number is invalid %d",audioencoder);   
      hdistatus = NOT_OK;
   }
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;      
}

/******************************************************************************
 * Function:      SHIM_ConfigureAudioEncoder()
 * Inputs:         decoder - Identifies the encoder
 *                     AUDIO_ENCODER_CONFIG *config 
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will audio encoder
 ******************************************************************************/
HDI_STATUS SHIM_ConfigureAudioEncoder (int transcoder)
{
   HDI_STATUS hdistatus = OK;
   AudioEncoderConfigure *pencconfig = NULL;
   int audioencoder,count,audiodecoder = -1;
   char sourcename[NDS_MAX_DEV_LENGTH];
   DeviceName  devname;
#ifdef	SHIM_ENABLE_MULTI_CLIENT_TRANSCODE
   int tempEncoderSource=-1;
   char tempSourcename[NDS_MAX_DEV_LENGTH]={0};
#endif /*SHIM_ENABLE_MULTI_CLIENT_TRANSCODE*/
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"transcoder :%d",transcoder);

   audioencoder = gTransCodeInfo[transcoder].audioencoder;
   if (audioencoder < MAX_NO_AUDIO_ENCODER)
   {
         for (count=0;count<MAX_NUM_LOGICAL_DECODER;++count)
         {
            if (gSHIMDecoderContext[count].xconn == gTransCodeInfo[transcoder].xconnection)
            {
               break;
            }
         }
         
         if (count < MAX_NUM_LOGICAL_DECODER)
          {
             int iSPDIFindex;
             
               audiodecoder = gSHIMDecoderContext[count].decoderContext.AudioDecoderNr;

            	AUDIOENCODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"audiodecoder:%d ",audiodecoder);

               if (OK != SHIMDeattachAudioMixer(PRIMARY_AUDIO_MIXER_ID, gAudioDecoder[audiodecoder].devName) )
               {
            	   AUDIOENCODER_DBG(ALL_FEATURES,LOG_ERROR,"SHIMDeattachAudioMixer failed for audiomixer0 from audiodecoder:%d ",audiodecoder);
               } 

               for (iSPDIFindex = 0;iSPDIFindex <SHIM_CONFIG_NUM_SPDIF_DEVICES;  ++iSPDIFindex)
               {
                  SHIMDeattachSPDIFDevice(iSPDIFindex, audiodecoder);
               }
          }

         if ( gAudioEncoder[audioencoder] .fd == -1 )
         {
             sprintf(gAudioEncoder[audioencoder].devName, "%s%u", AUDIO_ENCODER_DEVICE_X, audioencoder);
             if((gAudioEncoder[audioencoder] .fd = AUDIOENCODER_OPEN(gAudioEncoder[audioencoder].devName,flags)) == -1)
            {
               AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to open the encoder device:%s",gAudioEncoder[audioencoder].devName);            
               hdistatus = NOT_OK;

               AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);            
               return hdistatus;
            }          
            else
            {
               AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Sucessfully opened the encoder device:%s",gAudioEncoder[audioencoder].devName);                        
            }
         }
         
      /*Connect Audio encoder to the Audio mixer only once*/
      if ( -1 == gAudioEncoder[audioencoder].encodersource )
      { 
          /*Source name should not be audio mixer 0*/
           sprintf(sourcename,"%s%d",AUDIO_MIXER_DEVICE_BASE,PRIMARY_AUDIO_MIXER_ID);

 
         for (count=0;count<gAudioEncoder[audioencoder].enccaps.numSourceConnections;++count)
         {
            if (( NULL != strstr(gAudioEncoder[audioencoder].sourcename[count],AUDIO_MIXER_DEVICE_BASE) ) && (0 != strcmp(gAudioEncoder[audioencoder].sourcename[count],sourcename)))
            {     
#ifdef	SHIM_ENABLE_MULTI_CLIENT_TRANSCODE
               strcpy(tempSourcename,gAudioEncoder[audioencoder].sourcename[count]);
               tempEncoderSource = tempSourcename[strlen(sourcename)-1] - '0';
               /*If mixer is already assigned to some encoder then skip that mixer*/
               if(SHIM_CheckIfEncoderSourceAlreadyIsInUsed(tempEncoderSource)== TRUE)
                 continue;
#endif /*SHIM_ENABLE_MULTI_CLIENT_TRANSCODE*/

                  strcpy(sourcename,gAudioEncoder[audioencoder].sourcename[count]);
                  
                  /*Fixing the encoder source here*/
                   gAudioEncoder[audioencoder].encodersource =  sourcename[strlen(sourcename)-1] - '0';
                  AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"audiomixer :%s is chosen for transcoding",gAudioEncoder[audioencoder].sourcename[count]);
                  break;
            }
         }

          SHIMAttachAudioMixer(gAudioEncoder[audioencoder].encodersource, gAudioDecoder[audiodecoder].devName);



        if (count >= gAudioEncoder[audioencoder].enccaps.numSourceConnections )
        {
            AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to get source for audio encoder device");     
            return NOT_OK;
        }
         devname.name = sourcename;
         devname.length = NDS_MAX_DEV_LENGTH;
         if(-1 != AUDIOENCODER_IOCTL(gAudioEncoder[audioencoder].fd,AUDIO_ENCODER_ATTACH_SOURCE,&devname))
         {
            AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"audioencoder attach source success:%d",audioencoder);         
         }
         else
         {
            AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"audioencoder attach source failed devname:%s",sourcename);   
            hdistatus = NOT_OK;         
         }

         if (hdistatus == OK)
         {
            if(OK != SHIM_MuxerAttachSource(transcoder, gAudioEncoder[audioencoder].devName, AUDIO_STREAM))
            {
               AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_MuxerAttachSource failed");            
            }
            else
            {
               AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_MuxerAttachSource success");            
            }   
         }         
      }
      else
      {
           AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"encodersource:%d this case should not hit,as reset always done at disabletranscoder",gAudioEncoder[audioencoder].encodersource);             
           hdistatus = NOT_OK;
      }
      
      pencconfig = &gAudioEncoder[audioencoder].encconfg;      
#ifdef DEFAULT_ENCODER_CONFIG
      printf("SHIM_ConfigureAudioEncoder: %d, %d,%d, %d,%d, %d,%d, %d,%d, %d,%d, %d \n",pencconfig->averageBitRate,
	  	       pencconfig->ceilingBitRate,
	  	       pencconfig->channelSelect,
	  	       pencconfig->encodedFormat,
	  	       pencconfig->encodedFormatProfile,
	  	       pencconfig->encodedFormatProfileLevel,
	  	       pencconfig->priority,
	  	       pencconfig->rateControl,
	  	       pencconfig->sampleRate,
	  	       pencconfig->u.mpegISO.emphasis,
	  	       pencconfig->u.mpegISO.generateCRC,
	  	       pencconfig->u.mpegISO.headerflags);


			   pencconfig->averageBitRate = 3;
	  	       pencconfig->ceilingBitRate = 0;
	  	       pencconfig->channelSelect = HDISHIM_AUDIO_ENCODER_CHANNEL_DEFAULT;
	  	       pencconfig->encodedFormat = AUDIO_ENCODING_AAC_ADTS;
	  	       pencconfig->encodedFormatProfile = AUDIO_ENCODER_AAC_CODEC_PROFILE_HE;
	  	       pencconfig->encodedFormatProfileLevel = 0;
	  	       pencconfig->priority = ENCODING_PRIORITY_NONREAL_TIME;
	  	       pencconfig->rateControl = BIT_RATE_VARIABLE;
	  	       pencconfig->sampleRate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_AUTO;
#endif/*DEFAULT_ENCODER_CONFIG*/






      /*Assuming the audio decoder is able to decode the configured stream*/    
      if ( -1 == AUDIOENCODER_IOCTL(gAudioEncoder[audioencoder].fd,AUDIO_ENCODER_CONFIGURE,pencconfig) )
      {
            AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AUDIO_ENCODER_CONFIGURE failed errno:%d",errno);    
            hdistatus = NOT_OK;
      }
   }
   else
   {
      AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"audioencoder number is invalid %d",audioencoder);   
      hdistatus = NOT_OK;
   }
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;      
}

HDI_STATUS SHIM_TermAudioEncoder(int transcoder) 
{
   int  audioencoder;

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"transcoder:%d",transcoder);         

   audioencoder = gTransCodeInfo[transcoder].audioencoder;
      
   gAudioEncoder[audioencoder].encodersource = -1;

   AUDIOENCODER_CLOSE(gAudioEncoder[audioencoder].fd);
   gAudioEncoder[audioencoder].fd = -1;
   gAudioEncoder[audioencoder].state = ENCODER_CLOSED;

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Returned OK");         

   return OK;
}


HDI_STATUS SHIM_GetAudioEncoderCaps(DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_CAPABILITIES *codec_caps)
{
   HDI_STATUS hdistatus = NOT_OK;
   int audioencoder,count;
   

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"transcoder:%d encoder:%d encoder_format:%d",transcoder,gTransCodeInfo[transcoder].audioencoder,codec_caps ->encoder_format);      

   audioencoder = gTransCodeInfo[transcoder].audioencoder;
   if (audioencoder < MAX_NO_AUDIO_ENCODER)
   {
       AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"numcodecssup:%d",gAudioEncoder[audioencoder].enccaps.numcodecssup);         
      
      for(count=0;count<gAudioEncoder[audioencoder].enccaps.numcodecssup;++count)
      {
         if ( codec_caps ->encoder_format == gAudioEncoder[audioencoder].enccaps.codeccaps[count].encodedFormat )
         {
            codec_caps ->encoder_format_profiles = gAudioEncoder[audioencoder].enccaps.codeccaps[count].encodedFormatProfiles;
            codec_caps ->features               = gAudioEncoder[audioencoder].enccaps.codeccaps[count].features;
            codec_caps ->rate_controls  = gAudioEncoder[audioencoder].enccaps.codeccaps[count].rateControls;

            if ( codec_caps ->encoder_format == AUDIO_ENCODING_MPEG_ISO )
            {
               codec_caps ->codec.mpeg_iso ->features = gAudioEncoder[audioencoder].enccaps.codeccaps[count].u.mpegISO.features;
            }  
            AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,"encoder_format:%d encoder_format_profiles:%d",codec_caps ->encoder_format,codec_caps ->encoder_format_profiles);                              
            hdistatus = OK;
         }
      }
   }  

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);
   
    return hdistatus;
}

HDI_STATUS  SHIM_FillAudioEncoderConfig(DEVICE_NO audioencoder, AUDIO_ENCODER_CONFIG *config)
{
   HDI_STATUS hdistatus = OK;
   AudioEncoderConfigure   *pencconfig = NULL;

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"audioencoder:%d ",audioencoder);      
   

   pencconfig = &gAudioEncoder[audioencoder].encconfg;

   pencconfig ->averageBitRate = config ->avg_bit_rate;
   pencconfig ->priority = config->priority;
   pencconfig ->encodedFormat = config->format;
   pencconfig ->encodedFormatProfile = config->format_profile;
   pencconfig ->encodedFormatProfileLevel = config->format_profile_level;
   pencconfig ->rateControl = config->rate_control;
   pencconfig ->ceilingBitRate  = config->ceilng_bit_rate;
   pencconfig ->sampleRate = config->sample_rate;
   pencconfig ->channelSelect = config->channel_select;

   switch(pencconfig ->encodedFormat)
   {
      case AUDIO_ENCODER_ENCODED_MPEG_ISO:
      {
          pencconfig ->u.mpegISO.headerflags = config->codec.mpeg_iso .header_flags;
          pencconfig ->u.mpegISO.generateCRC = config->codec.mpeg_iso .generate_crc;
          pencconfig ->u.mpegISO.emphasis = config->codec.mpeg_iso .emphasis;

      }
         break;
      default:
      {
         AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Configuration not needed for encoded format:%d ",pencconfig->encodedFormat);               
      }
   }

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);
   
   return hdistatus;
}

HDI_STATUS SHIM_SetAudioEncoderState( int encoder, ENCODER_STATES encState )
{
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"audio encoder:%d ",encoder); 

   gAudioEncoder[encoder].state = encState;

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:OK" );
   return OK;
}

#ifdef	SHIM_ENABLE_MULTI_CLIENT_TRANSCODE
static BOOLEAN SHIM_CheckIfEncoderSourceAlreadyIsInUsed(int  encodersource)
{
     BOOLEAN retStatus = FALSE;
     int encoderIndex=0;
     AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"encoder source :%i ",encodersource); 
     for (encoderIndex = 0;encoderIndex<MAX_NO_AUDIO_ENCODER;encoderIndex++)
       if(gAudioEncoder[encoderIndex].encodersource == encodersource)
       {
          retStatus = TRUE;
          break;
       }
     AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%i",retStatus );
     return retStatus;

}
#endif /*SHIM_ENABLE_MULTI_CLIENT_TRANSCODE*/

#endif /* SHIM_TRANSCODING_FEATURE */

