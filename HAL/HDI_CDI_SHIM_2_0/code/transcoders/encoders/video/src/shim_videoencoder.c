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
 *  File Name           :  shim_videoencoder.c
 *  Author               :
 *  Originated          :  05/Mar/2013
 *
 *  Description         :  Implementation of Video encoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. Clearcase for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:Sivakumar Arumugam                             $$Date:        $
 *******************************************************************************/
/* 
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01755435 - CDI Issue 20 changes to support blender capability versions. CI_391
CQ=>ULive01506568 - Transcoding support in SHIM CI_397    
CQ=>Changes to remove CDI inclusion dependency to CORE - cq used - ULive01931354 - CI_425 
CQ=> ULive01939003 - PDL->Trailer playback is happening in full screen in composite o/p after streaming is stopped.CI_434
CQ=>ULive01940773 - Last iframe of video played in device is displayed in STB after streaming is stopped. CI_451


*/

#include "type.h"
#include "hditype.h"
#include <fcntl.h>
#include "shim_debug.h"
#include "videoencoder.h"
#include "shim_videoencoder.h"
#include "hdishim_transcoder.h"
#include "shim_transcoder.h"
#include "cdi_proxy.h"
#include "ucos.h"
#include "swconfig.h"
#include "drvinit.h"
#include "errno.h"
#include "blender.h"
#include "shim_blender.h"
#include "shim_decoder.h"
#define PTS VIDEO_PTS
#include "transcodeoutput.h"
#undef PTS
#include "drvvideoout.h"
#include "viewport.h"
#include "shim_viewport.h"
#include "shim_videodecoder.h"
#include "stdio.h"
#include "stdlib.h"
#include "shim_utils.h"


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(VENC_SHIM)
XDEBUG_DEFINE_FILE("shim_videoencoder.c", VENC_SHIM)
static const char *shim_ver = "VENC_SHIM 2.0";
SHIM_XDebugLog(videoenc,VENC_SHIM)
#endif

#ifdef SHIM_TRANSCODING_FEATURE
/************************************Video Encoder*******************************/
SHIM_VIDEO_ENCODER   gVideoEncoder[MAX_NO_VIDEO_ENCODER];
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[MAX_NUM_OF_TRANSCODERS];
extern SHIM_BLENDER_t g_SHIM_blenders[MAX_NUM_BLENDERS];
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[MAX_NUM_LOGICAL_DECODER];
extern TRANSCODE_OUTPUT_BUFFER_INFO  gTransOutputBuffer[MAX_NO_TRANSCODE_OUTPUT_BUFFER];
extern SHIM_VIDEO_DECODER   gVideoDecoder[MAX_NO_VIDEO_DECODER];

HDI_STATUS SHIMInitVideoEncoderDataStructures(void);
HDI_STATUS SHIMSetupVideoEncoder(int encoder );
HDI_STATUS SHIMInitTranscodeOutputDataStructures(void);
HDI_STATUS SHIM_SetVideoEncoderState( int encoder, ENCODER_STATES encState );


/************************externs***********************************/
extern int  SHIM_GetLogicalDecoderFromXconn(XCONNECTION xconn);
extern XCONNECTION SHIM_GetDisplayXconnection(void );
extern HDI_STATUS SHIM_RemoveViewportsFromBlender(int blender,int surfaceid);
extern HDI_STATUS SHIM_RemoveGraphicsViewports(int blender);
extern int  SHIM_AttachBlenderPathToSurface( int decoder,int blender);
extern HDI_STATUS SHIM_TRANSCODER_VIEWPORT_SetWindows(DEVICE_NO decoder, uint8_t viewport,int blender);
extern HDI_STATUS SHIM_MuxerAttachSource(int transcoder,char*sourcename,TRANSCODER_STREAM_COMPS comptype);




/******************************************************************************
 * Function:      SHIMInitVideoEncoderDataStructures()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize the video encoder data structures
 ******************************************************************************/
HDI_STATUS SHIMInitVideoEncoderDataStructures(void)
{
   int count;

   for(count=0;count < MAX_NO_VIDEO_ENCODER;++count)
   {
      gVideoEncoder[count].fd = -1;   
      gVideoEncoder[count].sem =  NULL;
      
      memset(gVideoEncoder[count].devName,0x0,NDS_MAX_DEV_LENGTH);
      memset(&gVideoEncoder[count].enccaps,0x0,sizeof(SHIM_VIDEO_ENCODER_CAPS));
      memset(&gVideoEncoder[count].framerateconv,0x0,sizeof(VideoEncoderFrameRateConversionCaps));      
      memset(&gVideoEncoder[count].encConfig,0x0,sizeof(VideoEncoderConfigure));      
      gVideoEncoder[count].sourcenames = NULL;
      gVideoEncoder[count].versions = 0;
      gVideoEncoder[count].subscribed_events = 0;      
      gVideoEncoder[count].state = ENCODER_CLOSED;
      gVideoEncoder[count].transcodernumber = -1;
      gVideoEncoder[count].blender_idx = -1;
   }

   return OK;
}


/******************************************************************************
 * Function:      SHIMSetupVideoEncoder()
 * Inputs:         encoder - Identifies the encoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the video encoder device and retrieves its capabilities.
 ******************************************************************************/
HDI_STATUS SHIMSetupVideoEncoder(int encoder )
{
   int rval = -1,count;
   HDI_STATUS result = OK;   
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif
   
   
       VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"encoder %d",encoder);

       do
       {
          /* Open the video encoder device */
          sprintf(gVideoEncoder[encoder].devName, "%s%u", VIDEO_ENCODER_DEVICE_X , encoder);

          if((gVideoEncoder[encoder].fd = VIDEOENCODER_OPEN(gVideoEncoder[encoder].devName, flags)) == -1)
        {
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Can't open video encoder %s , errno = %d", gVideoEncoder[encoder].devName, errno);
            result=NOT_OK;
            break;
        }
        else
         {
            uint32_t versions;
            
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Opened video encoder %s Sucessfully", gVideoEncoder[encoder].devName);
            gVideoEncoder[encoder].state = ENCODER_OPENED;

            if (0 == gVideoEncoder[encoder].versions )
            {
               /*Get the caps*/
               if ((rval = VIDEOENCODER_IOCTL(gVideoEncoder[encoder].fd,VIDEO_ENCODER_GET_CAPS_EX_VERSIONS,&versions)) == -1)
               {
                  VIDEODECODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"***SHIMSetupVideoEncoder: get caps versions failed for encoder:%s errno=%d",gVideoEncoder[encoder].devName,errno );       
                  result=NOT_OK;
                  break;            
               }

               gVideoEncoder[encoder].versions = versions;
               
               switch(versions)
               {
                  case VIDEO_ENCODER_CAP_V0:
                  {
                      VideoEncoderCapsV0 enccaps;
                      VideoEncoderCapsEx  capsEx;
                      ConnectionName         sourcename = { 0 };
                     
                     VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Encoder caps version is VIDEO_ENCODER_CAP_V0");

                     capsEx.version = VIDEO_ENCODER_CAP_V0; 
                     capsEx.capability = &enccaps;
                     capsEx.capabilitySize =  sizeof(VideoEncoderCapsV0);

                     if ( (rval = VIDEOENCODER_IOCTL(gVideoEncoder[encoder].fd, VIDEO_ENCODER_GET_CAPS_EX,&capsEx)) == -1 )
                     {
                           VIDEODECODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"***SHIMSetupVideoEncoder: get caps failed for encoder:%s errno=%d",gVideoEncoder[encoder].devName,errno );
                           result = NOT_OK;
                     }                  
                     else
                     {
                        /*Fill the videoencoder caps in to the local structure*/
                        gVideoEncoder[encoder].enccaps.encodedFormats = enccaps.encodedFormats;
                        gVideoEncoder[encoder].enccaps.features               = enccaps.features;
                        gVideoEncoder[encoder].enccaps.numSourceConnections = enccaps.numSourceConnections;
                        gVideoEncoder[encoder].enccaps.sharedHardwareEncoderIndex     =  enccaps.sharedHardwareEncoderIndex;

                        VIDEODECODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"videoencoder:%d encodedFormats:%u features:%d numSourceConnections:%d sharedHardwareEncoderIndex:%d"
                                                                                       ,encoder,enccaps.encodedFormats
                                                                                       ,enccaps.features
                                                                                       ,enccaps.numSourceConnections
                                                                                       ,enccaps.sharedHardwareEncoderIndex);
                           
                        /*Get the source connection names*/
                        gVideoEncoder[encoder].sourcenames  =  malloc( enccaps.numSourceConnections *  sizeof(char*) );
                        for (count=0;count < enccaps.numSourceConnections;++count)   
                        {
                           sourcename .connectionIndex   = count;
                           sourcename .device.name        = malloc(NDS_MAX_DEV_LENGTH); 
                           sourcename .device.length        = NDS_MAX_DEV_LENGTH;
                           if ( (rval = VIDEOENCODER_IOCTL(gVideoEncoder[encoder].fd, VIDEO_ENCODER_GET_CONNECTION_NAME,&sourcename)) == -1 )
                           {
                                 VIDEODECODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"***SHIMSetupVideoEncoder: get source name for encoder:%s for connection index:%d errno=%d",gVideoEncoder[encoder].devName,count,errno );
                                 result = NOT_OK;
                           }
                           else
                           {
                              /*Assigning the name of the sources to the local structure*/
                              gVideoEncoder[encoder].sourcenames[count] =  sourcename .device.name;
                              VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Encoder source:%d is %s",count,gVideoEncoder[encoder].sourcenames[count]);                           
                           }
                        }                                          

                        if ( OK == result )
                        {                        
                           /*Get the Frame Rate Conversion Capabilities*/
                           if ( (rval = VIDEOENCODER_IOCTL(gVideoEncoder[encoder].fd, VIDEO_ENCODER_GET_FRAME_RATE_CONVERSION_CAPS,&gVideoEncoder[encoder].framerateconv)) == -1 )
                           {
                                 VIDEODECODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"***SHIMSetupVideoEncoder: failed to get frame rate conversion caps for encoder:%s errno=%d",gVideoEncoder[encoder].devName,errno );
                                 result = NOT_OK;
                                 break;
                           }
                           else
                           {
                              VideoEncoderCodecCaps codeccaps;
                              VideoEncoderCodecProfileCaps  codecprofilecaps;
                              VideoEncoderCodecProfileLevelCaps  codecprofilelevelcaps;
                              uint32_t encodedformats,encodedprofile,encodedlevel,count1=0,count2=0;

                              encodedformats = gVideoEncoder[encoder].enccaps.encodedFormats;

                              count = SHIM_Count_Bits(encodedformats);

                              gVideoEncoder[encoder].enccaps.numcodecssupported = count;
                              gVideoEncoder[encoder].enccaps.codeccaps = malloc(count * sizeof(SHIM_VIDEOENCODER_CODEC_CAPS));

                              if ( NULL != gVideoEncoder[encoder].enccaps.codeccaps )
                              {
                                 encodedformats = 1;
                                 count = 0;
                                 do
                                 {
                                    if ( gVideoEncoder[encoder].enccaps.encodedFormats & encodedformats ) 
                                    {
                                       codeccaps.encodedFormat = encodedformats;
                                       if (-1 != VIDEOENCODER_IOCTL(gVideoEncoder[encoder].fd,VIDEO_ENCODER_GET_CODEC_CAPS, &codeccaps) )
                                       {
                                          VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"VIDEO_ENCODER_GET_CODEC_CAPS succes for encodedformat:%d & supports encodedFormatProfiles:%d",encodedformats,codeccaps.encodedFormatProfiles);
                                       
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].encodedFormat = encodedformats;
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].encodedFormatProfiles = codeccaps.encodedFormatProfiles;
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].features = codeccaps.features;
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].heightAlignment   =  codeccaps.heightAlignment;
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].scanTypes = codeccaps.scanTypes;
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].rateControls = codeccaps.rateControls;
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].scanTypes = codeccaps.scanTypes;
                                          gVideoEncoder[encoder].enccaps.codeccaps[count].widthAlignment = codeccaps.widthAlignment;                                       

                                          switch ( codeccaps.encodedFormat )
                                           {

                                             case VIDEO_ENCODER_ENCODED_FORMAT_MPEG2:
                                             {
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.displayAspectRatios = codeccaps.u.mpeg2.displayAspectRatios;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.gopTypes = codeccaps.u.mpeg2.gopTypes;                                                
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.gopLengthMax = codeccaps.u.mpeg2.gopLengthMax;                                                                                                
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.numBframesMax = codeccaps.u.mpeg2.numBframesMax;                                                
                                             }
                                                break;
                                             case VIDEO_ENCODER_ENCODED_FORMAT_MPEG4_AVC:
                                             {
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.entropyModes = codeccaps.u.mpeg4avc.entropyModes;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.rauTypes = codeccaps.u.mpeg4avc.rauTypes;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.rauLengthMax = codeccaps.u.mpeg4avc.rauLengthMax;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.numBframesMax = codeccaps.u.mpeg4avc.numBframesMax;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.keyFrameModes = codeccaps.u.mpeg4avc.keyFrameModes;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.restrictedSampleAspectRatioFlag = codeccaps.u.mpeg4avc.restrictedSampleAspectRatioFlag;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.restrictedSampleAspectRatio = codeccaps.u.mpeg4avc.restrictedSampleAspectRatio;                                                
                                             }
                                                break;                                             
                                           }


                                           count1 = SHIM_Count_Bits(gVideoEncoder[encoder].enccaps.codeccaps[count].encodedFormatProfiles);                                       

                                            gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps = malloc(count1 * sizeof(SHIM_ENCODER_FORMAT_PROFILE_CAPS));
                                            gVideoEncoder[encoder].enccaps.codeccaps[count].numcodecsprofilesup = count1;

                                            encodedprofile =  1;
                                            count1 = 0;

                                            do
                                            {
                                              if ( gVideoEncoder[encoder].enccaps.codeccaps[count].encodedFormatProfiles & encodedprofile )
                                                {                                             
                                                 codecprofilecaps.encodedFormat = encodedformats;
                                                 codecprofilecaps.encodedFormatProfile = encodedprofile;

                                                 if (-1 != VIDEOENCODER_IOCTL(gVideoEncoder[encoder].fd,VIDEO_ENCODER_GET_CODEC_PROFILE_CAPS, &codecprofilecaps) )
                                                 {
                                                   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"VIDEO_ENCODER_GET_CODEC_PROFILE_CAPS succes for encodedformat:%d encodedprofile:%d supports encodedFormatProfileLevels:%d",encodedformats,encodedprofile,codecprofilecaps.encodedFormatProfileLevels);
                                                   
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].encodedformatprofile = codecprofilecaps.encodedFormatProfile;
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].encodedformatprofilelevels = codecprofilecaps.encodedFormatProfileLevels;

                                                   count2 = SHIM_Count_Bits(encodedformats);
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps = malloc(count2 * sizeof(SHIM_ENCODER_FORMAT_PROFILE_LEVEL_CAPS));
                                                   gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].numcodecsprofilelevelsup = count2;

                                                   encodedlevel = 1;
                                                   count2 = 0;
                                                   do
                                                   {
                                                      if (gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].encodedformatprofilelevels & encodedlevel)
                                                      {
                                                         codecprofilelevelcaps.encodedFormat = encodedformats;
                                                         codecprofilelevelcaps.encodedFormatProfile = encodedprofile;
                                                         codecprofilelevelcaps.encodedFormatProfileLevel = encodedlevel;
                                                         
                                                         if (-1 != VIDEOENCODER_IOCTL(gVideoEncoder[encoder].fd,VIDEO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS,&codecprofilelevelcaps) )
                                                          {
                                                            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"VIDEO_ENCODER_GET_CODEC_PROFILE_CAPS succes for encodedformat:%d encodedprofile:%d supports encodedFormatProfileLevels:%d frame rates:%d",encodedformats,encodedprofile,encodedlevel,codecprofilelevelcaps.frameRates);                                                          
                                                            gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].encodedformatprofilelevel = codecprofilelevelcaps.encodedFormatProfileLevel;
                                                            gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitRateMax = codecprofilelevelcaps.bitRateMax;
                                                            gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitRateMin = codecprofilelevelcaps.bitRateMin;
                                                            gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].frameRates = codecprofilelevelcaps.frameRates;
                                                            gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].resolutionMin = codecprofilelevelcaps.resolutionMin;
                                                            gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].resolutionMax = codecprofilelevelcaps.resolutionMax;                                                         
 
                                                            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Encoder source:%d codec:%d profile:%d profilelevelcaps:%d frameRates:%d bitRateMax:%d bitRateMin:%d resolutionMin:%d resolutionMax:%d"
                                                                                                         ,encoder,count,count1,count2,codecprofilelevelcaps.frameRates
                                                                                                         ,codecprofilelevelcaps.bitRateMax
                                                                                                         ,codecprofilelevelcaps.bitRateMin
                                                                                                         ,codecprofilelevelcaps.resolutionMin
                                                                                                         ,codecprofilelevelcaps.resolutionMax);
                                                                                                      
                                                          }                                                      
                                                         ++count2;
                                                      }
                                                      encodedlevel = encodedlevel << 1;
                                                   }while(count2 < gVideoEncoder[encoder].enccaps.codeccaps[count].profilecaps[count1].numcodecsprofilelevelsup);
                                                   
                                                 }
                                                 ++count1;
                                              }
                                              encodedprofile = encodedprofile << 1;
                                            }while(count1 < gVideoEncoder[encoder].enccaps.codeccaps[count].numcodecsprofilesup);                                          
                                       }

                                       ++count;
                                    }
                                    encodedformats = encodedformats << 1;
                                 }while(count<gVideoEncoder[encoder].enccaps.numcodecssupported);
                                 
                                  
                                /*Get Codec capabilities*/ 

                              }
                              
                           }
                       }
                     }                  
                  }
                     break;
                  default:
                   {
                     VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Invalid version reported for encoder:%d versions:%d",encoder,versions);                                       
                     result = NOT_OK;
                   }
               }            
            } 

              VIDEOENCODER_CLOSE( gVideoEncoder[encoder].fd);
              gVideoEncoder[encoder].fd = -1;
              gVideoEncoder[encoder].state = ENCODER_CLOSED;
         }          
       }while(0);

       VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"encoder %d result:%d",encoder,result);       

       return result;
}


/******************************************************************************
 * Function:      SHIMSetupVideoEncoder()
 * Inputs:         encoder - Identifies the encoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the video encoder device and retrieves its capabilities.
 ******************************************************************************/
HDI_STATUS   SHIM_GetVideoEncoderCodecCaps( int VideoEncoder, VIDEO_ENCODER_CODEC_CAPABILITIES * codec_caps)
{
   HDI_STATUS hdistatus = OK;
   int count;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"VideoEncoder :%d",VideoEncoder);

   if (VideoEncoder < MAX_NO_VIDEO_ENCODER)
   {               
      for (count=0;count<gVideoEncoder[VideoEncoder].enccaps.numcodecssupported;++count)
      {         
         if (gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].encodedFormat == codec_caps ->encoder_format)
         {
            switch(codec_caps ->encoder_format)
            {
               case VIDEO_ENCODING_FORMAT_MPEG2:
               {
                  codec_caps->codec.mpeg2.display_aspect_ratios = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.displayAspectRatios;
                  codec_caps->codec.mpeg2.gop_max_length =  gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.gopLengthMax;
                  codec_caps->codec.mpeg2.gop_types         =  gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.gopTypes;
                  codec_caps->codec.mpeg2.max_num_b_frames  =  gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg2caps.numBframesMax;                           
               } 
                  break;
               case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
               {
                  codec_caps->codec.mpeg4_avc.entropy_modes = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.entropyModes;
                  codec_caps->codec.mpeg4_avc.key_frame_modes = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.keyFrameModes;
                  codec_caps->codec.mpeg4_avc.num_max_b_frames = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.numBframesMax;
                  codec_caps->codec.mpeg4_avc.rau_max_length = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.rauLengthMax;
                  codec_caps->codec.mpeg4_avc.rau_types = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.rauTypes;
                  codec_caps->codec.mpeg4_avc.restricted_sample_aspect_ratio = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.restrictedSampleAspectRatio;
                  codec_caps->codec.mpeg4_avc.restricted_sample_aspect_ratio_flag = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].CodecSpecificCaps.mpeg4caps.restrictedSampleAspectRatioFlag;
               }
                  break;
            } 
               codec_caps->features = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].features;
               codec_caps->rate_controls   =  gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].rateControls;
               codec_caps->widthAlignment = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].widthAlignment;
               codec_caps->heightAlignment = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].heightAlignment;
               codec_caps->scanTypes         = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].scanTypes;            

         }  
      }
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"VideoEncoder number is invalid %d",VideoEncoder);   
      hdistatus = NOT_OK;
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;   
}


/******************************************************************************
 * Function:      SHIM_GetVideoEncoderCodecProfileLevelCapabilities()
 * Inputs:         encoder - Identifies the encoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the video encoder device and retrieves its capabilities.
 ******************************************************************************/
HDI_STATUS SHIM_GetVideoEncoderCodecProfileLevelCapabilities(int VideoEncoder, VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps)
{
   HDI_STATUS hdistatus = NOT_OK;
   int count,count1,count2;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"VideoEncoder :%d encoded_format:%d encoded_format_profile:%d encoder_format_profile_level:%d"
      ,VideoEncoder,profile_level_caps ->encoder_format,profile_level_caps ->encoder_format_profile,profile_level_caps ->encoder_format_profile_level);

   if (VideoEncoder < MAX_NUM_OF_TRANSCODERS)
   {
      for (count=0;count<gVideoEncoder[VideoEncoder].enccaps.numcodecssupported;++count)
      {
         if ( gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].encodedFormat == profile_level_caps ->encoder_format)
         {
            for (count1=0;count1<gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].numcodecsprofilesup;++count1)
            {
               if ( gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].encodedformatprofile == profile_level_caps ->encoder_format_profile)
               {
                  for (count2=0;count2<gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].numcodecsprofilelevelsup;++count2)                  
                  {
                     if ( gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].encodedformatprofilelevel == profile_level_caps ->encoder_format_profile_level)                                             
                     {
                          profile_level_caps ->frame_rates = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].frameRates;
                          profile_level_caps ->max_resolution_height = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].resolutionMax.height;
                          profile_level_caps ->max_resolution_width = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].resolutionMax.width;
                          profile_level_caps ->min_resolution_height = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].resolutionMin.height;
                          profile_level_caps ->min_resolution_width = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].resolutionMin.width;
                          profile_level_caps ->max_bit_rate = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitRateMax;
                          profile_level_caps ->min_bit_rate = gVideoEncoder[VideoEncoder].enccaps.codeccaps[count].profilecaps[count1].profilelevelcaps[count2].bitRateMin;                          

                          VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"videoencoder:%d frame_rates:%d max_resolution_height:%d"
                                                               ,VideoEncoder,profile_level_caps ->frame_rates,profile_level_caps ->max_resolution_height);

                          hdistatus = OK;
                          break;
                     }
                  }/*Codecs Level*/
               }               
            }            /*Codecs Profile*/
         }
      }/*Codecs*/
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"VideoEncoder number is invalid %d",VideoEncoder);   
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;   
}

/******************************************************************************
 * Function:      SHIM_ConfigureVideoEncoder()
 * Inputs:         transcoder - Identifies the transcoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the video encoder device and retrieves its capabilities.
 ******************************************************************************/
HDI_STATUS SHIM_ConfigureVideoEncoder(int transcoder)
{
   HDI_STATUS hdistatus = NOT_OK;
   VideoEncoderConfigure *pencconfig;
   int count,count1,videoencoder,videodecoder,logdecoder;
   Dimension pDimension;
      Dimension temp_pDimension;
   SHIM_SCAN_PARAM scan_param = { 0 };
    int viewportId;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"transcoder:%d",transcoder);

   videoencoder = gTransCodeInfo[transcoder].videoencoder;
   pencconfig = &gVideoEncoder[videoencoder].encConfig;
#ifdef DEFAULT_ENCODER_CONFIG
printf("SHIM_ConfigureVideoEncoder: %d, %d,%d, %d,%d, %d,%d, %d,%d, %d,%d, %d,%d, %d,%d, %d,%d, %d, %d \n",pencconfig->autoSceneDetect,
								    pencconfig->averageBitRate,
								    pencconfig->ceilingBitRate,
								    pencconfig->encodedFormat,
								    pencconfig->encodedFormatProfile,
								    pencconfig->encodedFormatProfileLevel,
								    pencconfig->frameRate,
								    pencconfig->priority,
								    pencconfig->rateControl,
								    pencconfig->resolution,
								    pencconfig->scanType,
								    pencconfig->u.mpeg4avc.entropyMode,
								    pencconfig->u.mpeg4avc.extendedSampleAspectRatioHeight,
								    pencconfig->u.mpeg4avc.extendedSampleAspectRatioWidth,
								    pencconfig->u.mpeg4avc.keyFrameMode,
								    pencconfig->u.mpeg4avc.numBframes,
								    pencconfig->u.mpeg4avc.rauLength,
								    pencconfig->u.mpeg4avc.rauType,
								    pencconfig->u.mpeg4avc.sampleAspectRatio
								    );




	pencconfig->averageBitRate = 1048576;
	pencconfig->ceilingBitRate = 1048576;
	pencconfig->encodedFormat = VIDEO_ENCODING_FORMAT_MPEG4_AVC;
	pencconfig->encodedFormatProfile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_HiP;
	pencconfig->encodedFormatProfileLevel = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4;
	pencconfig->frameRate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_25;
	pencconfig->priority = ENCODING_PRIORITY_NONREAL_TIME;
	pencconfig->autoSceneDetect = 1;
	pencconfig->rateControl = BIT_RATE_VARIABLE;
	pencconfig->resolution.width = 400;
	pencconfig->resolution.height = 224;
	pencconfig->scanType = HDISHIM_VIDEO_ENCODER_SCAN_TYPE_PROGRESSIVE;
	pencconfig->u.mpeg4avc.entropyMode = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE_CAVLC;
	pencconfig->u.mpeg4avc.extendedSampleAspectRatioHeight = 29285;
	pencconfig->u.mpeg4avc.extendedSampleAspectRatioWidth = 29811;
	pencconfig->u.mpeg4avc.keyFrameMode = 0x65;
	pencconfig->u.mpeg4avc.numBframes = 0;
	pencconfig->u.mpeg4avc.rauLength = 10;
	pencconfig->u.mpeg4avc.rauType = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE_CLOSE;
	pencconfig->u.mpeg4avc.sampleAspectRatio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_1_1;
#endif/*DEFAULT_ENCODER_CONFIG*/

    /*Attach viewport to surface*/
    logdecoder  = SHIM_GetLogicalDecoderFromXconn(gTransCodeInfo[transcoder].xconnection);    
    videodecoder = gSHIMDecoderContext[logdecoder].decoderContext.VideoDecoderNr;   

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"videoencoder:%d blender_idx:%d transcoding_blenders:%d",videoencoder,gVideoEncoder[videoencoder].blender_idx,NUM_OF_TRANSCODING_BLENDERS);

   if ( gVideoEncoder[videoencoder].fd == -1)
   {
          /* Open the video encoder device */
          sprintf(gVideoEncoder[videoencoder].devName, "%s%u", VIDEO_ENCODER_DEVICE_X , videoencoder);

          if((gVideoEncoder[videoencoder].fd = VIDEOENCODER_OPEN(gVideoEncoder[videoencoder].devName, flags)) == -1)
        {
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Can't open video encoder %s , errno = %d", gVideoEncoder[videoencoder].devName, errno);
            hdistatus=NOT_OK;

            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);
            return hdistatus;
        }
        else
        {
            gVideoEncoder[videoencoder].state = ENCODER_OPENED;
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Sucessfully opened the video encoder:%d",videoencoder);
        }
   }
  
   /*Attach blender to VideoEncoder for the first time only*/
   if ( -1 == gVideoEncoder[videoencoder].blender_idx )
   {
      if (NUM_OF_TRANSCODING_BLENDERS > 0)
      {
         for (count=0;count <gVideoEncoder[videoencoder].enccaps.numSourceConnections; ++count )
         {      
            for (count1 = SHIM_VIDEO_BLENDER_MAX;count1 < MAX_NUM_BLENDERS; ++count1)
            {         
               if (0 ==  strcmp(gVideoEncoder[videoencoder].sourcenames[count],g_SHIM_blenders[count1].name)) 
               {
                  if (TRUE == g_SHIM_blenders[count1].IsLiveBlender)
                  {
                     /*Should free it when transcoder is freed*/
                     g_SHIM_blenders[count1].IsLiveBlender = FALSE;
                     gVideoEncoder[videoencoder].blender_idx = count1;
                     hdistatus = OK;
                     break;
                  }
               }
            }      
            
            if ( count1 >=  MAX_NUM_BLENDERS  )
           {
               VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Videoencoder:%d No able to find blender name:%s",videoencoder,gVideoEncoder[videoencoder].sourcenames[count]);
           }
           else
           {
               VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Videoencoder:%d blender name:%s is chosed",videoencoder,gVideoEncoder[videoencoder].sourcenames[count]);
               break;
           }
         }
      }
      else
      {
         /*In case of some chipsets there will not be dedicated blenders for transcoding,in that case use the Video SD blender for transcoder */
         /*Search for the SD blender from list*/
         for (count1=0;count1<SHIM_VIDEO_BLENDER_MAX;++count1)
         {
            if (SD_BLENDER == g_SHIM_blenders[count1].VideoStandardType
               && (TRUE == g_SHIM_blenders[count1].IsLiveBlender))
            {
                XCONNECTION playxconn;
                int log_decoder;
                
                /*Should free it when transcoder is freed*/
               g_SHIM_blenders[count1].IsLiveBlender = FALSE;
               gVideoEncoder[videoencoder].blender_idx = count1;
               /*Check if Live is going on*/
               if ( (playxconn = SHIM_GetDisplayXconnection()) != 0 )
               {
                  log_decoder = SHIM_GetLogicalDecoderFromXconn(playxconn);
                  
                  SHIM_RemoveViewportsFromBlender(count1, gVideoDecoder[gSHIMDecoderContext[log_decoder].decoderContext.VideoDecoderNr].videoSurfaceNumber);
               }
               VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Videoencoder:%d blender name:%s is chosed",videoencoder,g_SHIM_blenders[count1].name);
               hdistatus = OK;
               break;
            }
         }
      }
      
      /*Attach blender to video encoder*/
      if ( hdistatus == OK )
     {
         DeviceName Devname;

         Devname .length = NDS_MAX_DEV_LENGTH;
         Devname .name = g_SHIM_blenders[count1].name;
         count = gVideoEncoder[videoencoder].blender_idx;  

//         printf("SHIM_ConfigureVideoEncoder: length:%d name:%s blender_idx:%d\n",devname .length,devname.name,count);

         
         if (-1 != VIDEOENCODER_IOCTL(gVideoEncoder[videoencoder].fd,VIDEO_ENCODER_ATTACH_SOURCE,&Devname) ) 
         {
             VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Videoencoder:%d blender name:%s is attached",videoencoder,Devname.name);
         }
         else
         {
             VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Videoencoder:%d blender name:%s is attachment failed",videoencoder,g_SHIM_blenders[count].name);
             hdistatus = NOT_OK;
         }
     }          
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"blender_idx:%d this case should not hit,as reset always done at disabletranscoder",gVideoEncoder[videoencoder].blender_idx);   
      hdistatus = NOT_OK;
   }       

  if( OK == hdistatus )
  {
      int lcount,blender_idx;
    
      uint8_t *zlist;
      BlenderCapsV1 *blender_caps;
#ifdef BLENDER_CAP_V2	  
	BlenderCapsV2 *blender_capsV2;	  
#endif  /*BLENDER_CAP_V2*/
      SHIM_VIEWPORT_t *viewport_t;
     HDI_STATUS HdiStatus = OK;
          

      blender_idx = gVideoEncoder[videoencoder].blender_idx;
     VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"videoencoder:%d VIDEO_ENCODER_CONFIGURE success",videoencoder);
         

      if ( -1 != logdecoder )
      {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"logdecoder:%d video decoder number:%d",logdecoder,gSHIMDecoderContext[logdecoder].decoderContext.VideoDecoderNr);
      }
      else
      {
          VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Not able to get the Logical Decoder From xconn:%lu",gTransCodeInfo[transcoder].xconnection);
          return  NOT_OK;
      }      

       /*Remove the graphics viewports attached to the blender before setting the new viewport*/
       SHIM_RemoveGraphicsViewports(blender_idx);
       /*Over riding the surface to viewport connection dynamically based on the video decoder chosen*/


	   	   
if(g_SHIM_blenders[blender_idx].caps.version==BLENDER_CAP_V1)	   
	{
       	blender_caps =(BlenderCapsV1 *)g_SHIM_blenders[blender_idx].caps.capability;
	}
#ifdef 	BLENDER_CAP_V2
	else if(g_SHIM_blenders[blender_idx].caps.version==BLENDER_CAP_V2)
	{
		blender_capsV2 =(BlenderCapsV2 *)g_SHIM_blenders[blender_idx].caps.capability;
	}
#endif

       viewportId = SHIM_AttachBlenderPathToSurface(videodecoder, blender_idx);

       if (-1 == viewportId)
       {
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"blender_idx:%d to surface:%d attachement failed",blender_idx,gVideoDecoder[videodecoder].videoSurfaceNumber);         
            return NOT_OK;
       }

      pDimension.width =  pencconfig->resolution.width;
      pDimension.height = pencconfig->resolution.height;
      /*In case of 7356 the input video will be treated as interlaced and height is reduced by half by video encoder so we need to increase the height by half to compensate*/
      if ( NUM_OF_TRANSCODING_BLENDERS == 0 )
      {
         pDimension.height *= 2;
      }
	temp_pDimension.height =  g_SHIM_blenders[gVideoEncoder[videoencoder].blender_idx].dimension.height;
	temp_pDimension.width =  g_SHIM_blenders[gVideoEncoder[videoencoder].blender_idx].dimension.width;
	
       g_SHIM_blenders[gVideoEncoder[videoencoder].blender_idx].dimension.width  = pDimension.width;
       g_SHIM_blenders[gVideoEncoder[videoencoder].blender_idx].dimension.height =  pDimension.height;       
	
       hdistatus = SHIM_TRANSCODER_VIEWPORT_SetWindows(gSHIMDecoderContext[logdecoder].decoderContext.VideoDecoderNr, viewportId,gVideoEncoder[videoencoder].blender_idx);
	   

	
      if (OK != VoBlenderSetCanvasDimensions(gVideoEncoder[videoencoder].blender_idx, &pDimension, &scan_param) )
      {
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"VoBlenderSetCanvasDimensions for blender:%d videoencoder:%d",gVideoEncoder[videoencoder].blender_idx,videoencoder);
            hdistatus = NOT_OK;
      }
      else
      {
  		g_SHIM_blenders[gVideoEncoder[videoencoder].blender_idx].dimension.width  = 	temp_pDimension.width;
	       g_SHIM_blenders[gVideoEncoder[videoencoder].blender_idx].dimension.height =        temp_pDimension.height; 
		   VoViewPortEnable(viewportId,TRUE);
            if ( OK == hdistatus )
            {
                  VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Sucessfully set Windows for  viewportId:%d",viewportId);                        
                  if ( OK == SHIM_MuxerAttachSource(transcoder, gVideoEncoder[videoencoder].devName,VIDEO_STREAM))
                  {
                       if ( -1 == VIDEOENCODER_IOCTL(gVideoEncoder[videoencoder].fd,VIDEO_ENCODER_CONFIGURE,pencconfig) )
                       {
                           hdistatus = NOT_OK;
                           VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"VIDEO_ENCODER_CONFIGURE failed errno:%d",errno);
                       }
                  }
                  else
                  {
                       hdistatus = NOT_OK;                        
                       VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Failed to attach muxer:%d to source:%s",gTransCodeInfo[transcoder].muxer,gVideoEncoder[videoencoder].devName);                        
                  }
               }
			
         }
   }

    VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

    return hdistatus;
}

HDI_STATUS SHIM_TermVideoEncoder(int transcoder) 
{
   int  videoencoder;
   int blender;

    VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"transcoder:%d",transcoder);

   videoencoder = gTransCodeInfo[transcoder].videoencoder;
      
   blender = gVideoEncoder[videoencoder].blender_idx;
   if (blender != -1)
   {
      g_SHIM_blenders[blender].IsLiveBlender = TRUE;
      gVideoEncoder[videoencoder].blender_idx = -1;
   }

   VIDEOENCODER_CLOSE(gVideoEncoder[videoencoder].fd);
   gVideoEncoder[videoencoder].fd = -1;
   gVideoEncoder[videoencoder].state = ENCODER_CLOSED;

    VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"Retuned OK");
   return OK;
}

int  SHIM_GetTranscoderNumber(XCONNECTION xconn)
{
   int count;

   for (count=0;count<MAX_NUM_OF_TRANSCODERS;++count)
   {
      if ( gTransCodeInfo[count].xconnection == xconn )
      {
         return count;
      }
   }

   return -1;
}


HDI_STATUS SHIMInitTranscodeOutputDataStructures(void)
{
   int count;
   for (count=0;count<MAX_NO_TRANSCODE_OUTPUT_BUFFER;++count)
   {
      memset(gTransOutputBuffer[count].devName,0x0,NDS_MAX_DEV_LENGTH);   
      gTransOutputBuffer[count].transcoder = -1;
      memset(&gTransOutputBuffer[count].transcaps,0x0,sizeof(SHIM_TRANSCODE_OUTPUT_CAPS));
      gTransOutputBuffer[count].source = NULL;
  }

   return OK;
}

HDI_STATUS SHIMSetupTranscodeOutputBuff( int transcodeoutput )
{
   int fd,count;
   HDI_STATUS status = OK;
   uint32_t versions;
   TranscodeOutputCapsEx   transcodeoutputcaps = { 0 };
   TranscodeOutputCapsV0   capsv0;
   

    /* Open the video encoder device */
    sprintf(gTransOutputBuffer[transcodeoutput].devName, "%s%u", TRANSCODE_OUTPUT_DEVICE_X , transcodeoutput);
   
    if ( (fd = VIDEOENCODER_OPEN(gTransOutputBuffer[transcodeoutput].devName,O_RDWR)) == -1 )
    {
        VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Failed to open transcode output buffer",gTransCodeInfo[transcodeoutput].xconnection);
        status = NOT_OK;
    }
    else
    {
       if (-1 != VIDEOENCODER_IOCTL(fd,TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS,&versions) )
      {
         switch (versions)
         {
            case TRANSCODE_OUTPUT_CAP_V0:
            {
                  ConnectionName name;
                     
                  transcodeoutputcaps.capability = &capsv0;
                  transcodeoutputcaps.capabilitySize = sizeof (TranscodeOutputCapsV0);
                  transcodeoutputcaps.version = TRANSCODE_OUTPUT_CAP_V0;

                 
                  
                 if ( -1 != VIDEOENCODER_IOCTL(fd,TRANSCODE_OUTPUT_GET_CAPS_EX,&transcodeoutputcaps) )
                  {
                      gTransOutputBuffer[transcodeoutput].transcaps.dataTypes  =  capsv0.dataTypes;
                      gTransOutputBuffer[transcodeoutput].transcaps.features      = capsv0.features;
                      gTransOutputBuffer[transcodeoutput].transcaps.lengthMax     = capsv0.lengthMax;
                      gTransOutputBuffer[transcodeoutput].transcaps.numMetadataDataBlocksMax  = capsv0.numMetadataDataBlocksMax;
                      gTransOutputBuffer[transcodeoutput].transcaps.numSourceConnections = capsv0.numSourceConnections;
                     
                     VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"numSourceConnections:%d",capsv0.numSourceConnections);

                  
                     gTransOutputBuffer[transcodeoutput].source = malloc(capsv0.numSourceConnections * sizeof(char*));
                     for (count=0;count<capsv0.numSourceConnections;++count)
                     {
                        gTransOutputBuffer[transcodeoutput].source[count]   = malloc(NDS_MAX_DEV_LENGTH);                     
                        name.connectionIndex          = count;
                        name.device.name                = gTransOutputBuffer[transcodeoutput].source[count];
                        name.device.length               =  NDS_MAX_DEV_LENGTH;
                        
                        if (-1 == VIDEOENCODER_IOCTL(fd,TRANSCODE_OUTPUT_GET_CONNECTION_NAME,&name) )
                        {
                           VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Failed to TRANSCODE_OUTPUT_GET_CONNECTION_NAME");                              
                        }
                     }                     
                  }
            }
               break;
            default:
            {
               VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Failed to open transcode output buffer",gTransCodeInfo[transcodeoutput].xconnection);                  
               status = NOT_OK;
            }
         }
      }
       VIDEOENCODER_CLOSE(fd);
    }

    return status;
}


HDI_STATUS  SHIM_FillVideoEncoderConfiguration(int transcoder,VIDEO_ENCODER_CONFIG *config)
{
   HDI_STATUS hdistatus = OK;
   VideoEncoderConfigure *pencconfig = NULL;
   int   videoencoder;

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"transcoder:%d",transcoder);

   videoencoder = gTransCodeInfo[transcoder].videoencoder;

   pencconfig = &gVideoEncoder[videoencoder].encConfig;
   
   pencconfig ->autoSceneDetect  =  config->auto_scene_detect;
   pencconfig->priority = config->priority;
   pencconfig->encodedFormat =config->format;
   pencconfig->encodedFormatProfile = config->format_profile;
   pencconfig->encodedFormatProfileLevel = config->format_profile_level;
   pencconfig->rateControl = config->rate_control;
   pencconfig->ceilingBitRate = config->ceiling_bit_rate;
   pencconfig->averageBitRate = config->avg_bit_rate;
   pencconfig->scanType = config->scan_type;
   pencconfig->frameRate = config->frame_rate;
   pencconfig->resolution.height = config->resolution_height;
   pencconfig->resolution.width = config->resolution_width;
   pencconfig->autoSceneDetect = config->auto_scene_detect;

   switch(config->format)
   {
      case VIDEO_ENCODING_FORMAT_MPEG2:
      {
            pencconfig->u.mpeg2.displayAspectRatio = config->codec.mpeg2.display_aspect_ratio;
            pencconfig->u.mpeg2.gopLength         =  config->codec.mpeg2.gop_length;
            pencconfig->u.mpeg2.gopType           = config->codec.mpeg2.gop_type;
            pencconfig->u.mpeg2.numBframes     = config->codec.mpeg2.num_b_frames;
      }
         break;
      case  VIDEO_ENCODING_FORMAT_MPEG4_AVC:
      {
         pencconfig->u.mpeg4avc.entropyMode    =  config->codec.mpeg4avc.entropy_mode;
         pencconfig->u.mpeg4avc.extendedSampleAspectRatioHeight = config->codec.mpeg4avc.ext_sample_aspect_ratio_height;
         pencconfig->u.mpeg4avc.extendedSampleAspectRatioWidth = config->codec.mpeg4avc.ext_sample_aspect_ratio_width;
         pencconfig->u.mpeg4avc.keyFrameMode = config->codec.mpeg4avc .key_frame_rate;
         pencconfig->u.mpeg4avc.numBframes =config->codec.mpeg4avc .num_b_frames;
         pencconfig->u.mpeg4avc.rauLength = config->codec.mpeg4avc .rau_length;
         pencconfig->u.mpeg4avc.rauType =config->codec.mpeg4avc.rau_type;
         pencconfig->u.mpeg4avc.sampleAspectRatio = config->codec.mpeg4avc.sample_aspect_ratio;
      }
         break;
       default:
       {
            hdistatus = NOT_OK;
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Invalid Video Encoder format:%d passed",config ->format);            
       }
   }

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;
   
}


HDI_STATUS SHIM_SetVideoEncoderState( int encoder, ENCODER_STATES encState )
{

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"video encoder:%d",encoder);
   
   gVideoEncoder[encoder].state = encState;

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:OK");   

   return OK;
}


#endif /* SHIM_TRANSCODING_FEATURE */
