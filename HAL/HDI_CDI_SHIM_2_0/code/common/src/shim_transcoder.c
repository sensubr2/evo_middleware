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
 *  File Name           :  shim_transcoder.c
 *  Author               :  
 *  Originated          :  18/11/2008
 *
 *  Description         :  Implementation of Video decoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ----------------------------------------------------------------
 -----------
 *  $Revision:   1.0  $$Author:Sivakumar Arumugam                             $$Date:             $
 *******************************************************************************/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/
/*CQ=>ULive01506568 - Transcoding support in SHIM CI_397*/
/*CQ=>Changes to remove CDI inclusion dependency to CORE - cq used - ULive01931354 - CI_425  */
/*CQ=>ULive01948364 - Removing the viewport disabling at stop video for transcoding scenario CI_447*/
/*CQ=>ULive02060612 - Video coming in shrunken window in composite output when coming out of standby after streaming CI_458*/

#include "shim_debug.h"
#include "hdishim_transcoder.h"
#include "swconfig.h"
#include "drvinit.h"
#include "shim_muxer.h"
#include "shim_videoencoder.h"
#include "shim_audioencoder.h"
#include "shim_denc.h"
#include "xtvtypes.h"
#include "shim_decoder.h"
#include "clocksync.h"
#include "shim_audiodecoder.h"
#include "shim_videodecoder.h"
#include "shim_blender.h"
#include "shim_transcoder.h"
#include "shim_ip.h"

#ifdef SHIM_TRANSCODING_FEATURE
SHIM_TRANSCODER_INFO   gTransCodeInfo[MAX_NUM_OF_TRANSCODERS];
TRANSCODE_OUTPUT_BUFFER_INFO  gTransOutputBuffer[MAX_NO_TRANSCODE_OUTPUT_BUFFER];
extern SHIM_MUXER gMuxer[MAX_NO_MUXER];
extern SHIM_VIDEO_ENCODER   gVideoEncoder[MAX_NO_VIDEO_ENCODER];
extern SHIM_AUDIO_ENCODER   gAudioEncoder[MAX_NO_AUDIO_ENCODER];
extern SHIM_DENC_t g_SHIM_denc;
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[MAX_NUM_LOGICAL_DECODER];
extern SHIM_AUDIO_DECODER gAudioDecoder[MAX_NO_AUDIO_DECODER];
extern SHIM_VIDEO_DECODER   gVideoDecoder[MAX_NO_VIDEO_DECODER];

extern HDI_STATUS SHIMInitVideoEncoderDataStructures(void);
extern HDI_STATUS SHIMSetupVideoEncoder(int encoder );
extern HDI_STATUS SHIMInitAudioEncoderDataStructures(void);
extern HDI_STATUS SHIMSetupAudioEncoder(int encoder );
extern HDI_STATUS SHIMInitMuxerDataStructures(void);
extern HDI_STATUS SHIMSetupMuxer(int muxer);
extern HDI_STATUS SHIMInitTranscodeOutputDataStructures(void);
extern HDI_STATUS SHIMSetupTranscodeOutputBuff( int transcodeoutput );
extern HDI_STATUS HDI2MSSetPATPMTHandle(XCONNECTION xconn,HDI_SHIM_PSI_DATA *psi_data);
extern HDI_STATUS   SHIM_GetVideoEncoderCodecCaps( int VideoEncoder, VIDEO_ENCODER_CODEC_CAPABILITIES * codec_caps);
extern HDI_STATUS SHIM_GetVideoEncoderCodecProfileLevelCapabilities(int VideoEncoder, VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps);
extern HDI_STATUS SHIM_GetAudioEncoderCaps(DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_CAPABILITIES *codec_caps);
extern HDI_STATUS   SHIM_GetAudioEncoderCodecProfileLevelCapabilities(DEVICE_NO audioencoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps);
extern HDI_STATUS SHIM_GetAudioEncoderCodecProfileLevelBitrateCaps( DEVICE_NO audioencoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_BIT_RATE_CAPABILITIES * profile_level_caps);
extern int  SHIM_GetLogicalDecoderFromXconn(XCONNECTION xconn);
extern HDI_STATUS SHIM_SetClockSyncFeedBackControl( int clkSourceIndex, int feedbackControlType,bool bSetNRT);
extern HDI_STATUS SHIM_RemoveViewportsFromBlender(int blender,int surfaceid);
extern HDI_STATUS SHIM_RestoreGraphicsViewports(int blender);
extern HDI_STATUS SHIM_TermVideoEncoder(int transcoder); 
extern HDI_STATUS SHIM_TermAudioEncoder(int transcoder); 
extern HDI_STATUS SHIMDeattachAudioMixer(int audiomixerid,char *devname);
extern HDI_STATUS  SHIM_RestorePlaybackConnection(int blender,int alter_videodec);
extern HDI_STATUS SHIM_ConfigureMuxer(int muxer,MUXER_CONFIG *config);
extern HDI_STATUS  SHIM_FillVideoEncoderConfiguration(int transcoder,VIDEO_ENCODER_CONFIG *config);
extern HDI_STATUS  SHIM_FillAudioEncoderConfig(DEVICE_NO audioencoder, AUDIO_ENCODER_CONFIG *config);
extern HDI_STATUS SHIM_SetMuxerState( int Muxer, MUXER_STATES muxerState );
extern HDI_STATUS SHIM_SetVideoEncoderState( int encoder, ENCODER_STATES encState );
extern HDI_STATUS SHIM_SetAudioEncoderState( int encoder, ENCODER_STATES encState );
extern HDI_STATUS SHIMSetDencStandard(int  dencStd);
extern HDI_STATUS SHIM_CloseVBIDevice(int vbi_index);



HDI_STATUS SHIM_UpdateTrancoderStatus( int Transcoder, TRANSCODING_DEVICES TranscodingDevice,ENCODER_STATES encStates,MUXER_STATES muxerStates );
HDI_STATUS   HDISHIM_GetMulitplexerContainerCapabilities(DEVICE_NO transcoder, MUXER_CONTAINER_CAPABILITIES * container_caps);
void SHIM_InitializeTranscodeOutputBuffer(void);
/******************************************************************************
 * Function:      TranscodersInit()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize the transcoder devices
 ******************************************************************************/
HDI_STATUS TranscodersInit(void)
{
   int count,rval;
   HDI_STATUS result = OK;
   
    VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY," ");

     for(count = 0;count < MAX_NUM_OF_TRANSCODERS; ++count)
     {
         gTransCodeInfo[count].xconnection = XCONNECTION_INVALID;
         gTransCodeInfo[count].audioencoder = -1;
         gTransCodeInfo[count].videoencoder = -1;
         gTransCodeInfo[count].muxer = -1;         
         gTransCodeInfo[count].transcodeoutputbuffer = -1;         
     }

     SHIMInitVideoEncoderDataStructures();
     for (count=0;count<MAX_NO_VIDEO_ENCODER;++count)
      {
        /*Open and get the encoder caps*/
        result = SHIMSetupVideoEncoder(count);
      }

     SHIMInitAudioEncoderDataStructures();
     for (count=0;count<MAX_NO_AUDIO_ENCODER;++count)
      {
        /*Open and get the encoder caps*/
        result = SHIMSetupAudioEncoder(count);
      }

    SHIMInitMuxerDataStructures();
     for (count=0;count<MAX_NO_MUXER;++count)
     {
       result = SHIMSetupMuxer(count);
     }

     SHIMInitTranscodeOutputDataStructures();
     for (count=0;count<MAX_NO_TRANSCODE_OUTPUT_BUFFER;++count)
     {
         SHIMSetupTranscodeOutputBuff(count);
     }
     

    SHIMFormTranscoderStructure(MAX_NUM_OF_TRANSCODERS);


   /*Setting number of transcoders supported*/
   if( (rval = CORESetTranscoders(MAX_NUM_OF_TRANSCODERS)) != OK )
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"CORESetTranscoders failed");
/*      return  NOT_OK; */
   }

   for (count=0;count<MAX_NUM_OF_TRANSCODERS;++count)
   {
      TRANSCODER_DEVICE_CAPABILITIES capabilities;

      memset(&capabilities,0x0,sizeof(TRANSCODER_DEVICE_CAPABILITIES));

      if ( OK == SHIMFillTranscoderCaps(count, &capabilities) )
      {
         if( (rval = CORESetTranscoderCapabilities(count, &capabilities)) != OK)
         {
               VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"CORESetTranscoderCapabilities failed");
     /*          return  NOT_OK;             */
         }
      }   
   }

   /*Open and get the muxer caps*/
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT," ");
   
     return OK; 
}



/******************************************************************************
 * Function:      SHIMFormTranscoderStructure()
 * Inputs:         int numoftranscoders
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will form the devices uses in the transcoder devices
 ******************************************************************************/
HDI_STATUS SHIMFormTranscoderStructure ( int numoftranscoders )
{
  int count,count1;
   int sourceindex,muxer = -1;
   char *name;  
  
   /*Based on the capabilities of encoder and muxer the transcoder will be assigned*/   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"numoftranscoders :%d",numoftranscoders);

   for (count=0;count<numoftranscoders;++count)
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"transcoder:%d",count);
   
      /*Each transcoder should be capable of both video encoding and audio audio encoding*/
      for (count1=0;count1<MAX_NO_TRANSCODE_OUTPUT_BUFFER;++count1)
      {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"transcodeoutputbuffer:%d transcoder:%d",count1,gTransOutputBuffer[count1].transcoder);
         /*Get the free video encoder device*/
         if (gTransOutputBuffer[count1].transcoder == -1)
         {            
            gTransCodeInfo[count].transcodeoutputbuffer = count1;
            gTransOutputBuffer[count1].transcoder = count;            
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"transcoder:%d transcodeoutputbuffer:%d",count,count1);
            
            break;
         }         
      }     

     if (count1 < MAX_NO_TRANSCODE_OUTPUT_BUFFER)
     {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"numSourceConnections:%d",gTransOutputBuffer[count1].transcaps.numSourceConnections);               
         /*Each transcoder should be capable of both video encoding and audio audio encoding*/
         for (sourceindex=0;sourceindex<gTransOutputBuffer[count1].transcaps.numSourceConnections;++sourceindex)
         {
            name = gTransOutputBuffer[count1].source[sourceindex];
            /*Only if muxer is source*/
            if ( NULL != strstr( name,MUXER_DEVICE_X ) )
            {
                muxer = name[MUXER_BASE_LENGTH]-'0';
                VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"checking muxer:%d state:%d transcodernumber:%d",muxer,gMuxer[muxer].state,gMuxer[muxer].transcodernumber);

                if ((MUXER_OPENED ==  gMuxer[muxer].state)
                && (gMuxer[muxer].transcodernumber == -1))
                {
                   gTransCodeInfo[count].muxer = muxer;
                   gMuxer[muxer].transcodernumber = count;                  
                  VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"transcodernumber:%d muxer:%d",count,muxer);               
                   break;
                }
           }
         }
     } 

      if (muxer < MAX_NO_MUXER)
      {
         int sourcecount,tempencoder;
         /*Each transcoder should be capable of both video encoding and audio audio encoding*/
         for (sourceindex=0;sourceindex<gMuxer[muxer].muxercaps.numPorts;++sourceindex)
         {            
            for(sourcecount=0;sourcecount< gMuxer[muxer].shimportcaps[sourceindex].portcaps.numSourceConnections;++sourcecount)
            {
               if (-1 == gTransCodeInfo[count].videoencoder )
               {
                  if (NULL != strstr( gMuxer[muxer].shimportcaps[sourceindex].sourcenames[sourcecount],VIDEO_ENCODER_DEVICE_X))
                  {
                     name = gMuxer[muxer].shimportcaps[sourceindex].sourcenames[sourcecount];                  
                     tempencoder = name[VIDEOENCODER_BASE_LENGTH]-'0';                     
                     
                    if ( gVideoEncoder[tempencoder].transcodernumber == -1 )
                     {
                        gTransCodeInfo[count].videoencoder = tempencoder;
                        VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Video Encoder :%s muxer:%d",gMuxer[muxer].shimportcaps[sourceindex].sourcenames[sourcecount],muxer);
                        gVideoEncoder[gTransCodeInfo[count].videoencoder].transcodernumber = count;                        
                        break;
                     }                                       

                  }
               }
               
               if (-1 == gTransCodeInfo[count].audioencoder )
               {
                  if (NULL != strstr( gMuxer[muxer].shimportcaps[sourceindex].sourcenames[sourcecount],AUDIO_ENCODER_DEVICE_X))
                  {                     
                      name = gMuxer[muxer].shimportcaps[sourceindex].sourcenames[sourcecount];
                      tempencoder = name[AUDIOENCODER_BASE_LENGTH]-'0';                      

                       if ( gAudioEncoder[tempencoder].transcodernumber == -1 )
                       {
                         gTransCodeInfo[count].audioencoder = tempencoder;
                         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"Audio Encoder :%s muxer:%d",gMuxer[muxer].shimportcaps[sourceindex].sourcenames[sourcecount],muxer);
                         gAudioEncoder[gTransCodeInfo[count].audioencoder].transcodernumber = count;
                         break;
                      } 
                  }
               }               
            } 
         }                  
      }      


      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"transcoder:%d  video encoder:%d audio encoder:%d muxer:%d"
                                                                                                                     ,count
                                                                                                                     , gTransCodeInfo[count].videoencoder
                                                                                                                     ,gTransCodeInfo[count].audioencoder
                                                                                                                     ,gTransCodeInfo[count].muxer);
    }

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"");
   return OK;
}


/******************************************************************************
 * Function:      SHIMFormTranscoderStructure()
 * Inputs:         int numoftranscoders
 *                    TRANSCODER_DEVICE_CAPABILITIES *ptranscaps
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will form the devices uses in the transcoder devices
 ******************************************************************************/
HDI_STATUS   SHIMFillTranscoderCaps (int transcodernumber,TRANSCODER_DEVICE_CAPABILITIES *ptranscaps)
{
   HDI_STATUS status = OK;
   int videoenc,audioenc,muxer;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcodernumber);

   videoenc = gTransCodeInfo[transcodernumber].videoencoder;
   audioenc = gTransCodeInfo[transcodernumber].audioencoder;
   muxer = gTransCodeInfo[transcodernumber].muxer;
   
   if ( NULL != ptranscaps )
   {
      ptranscaps ->video_encoder.encoding_formats = gVideoEncoder[videoenc].enccaps.encodedFormats;
      ptranscaps ->video_encoder.features                = gVideoEncoder[videoenc].enccaps.features;         

      ptranscaps ->audio_encoder.encoding_formats     = gAudioEncoder[audioenc].enccaps.encodedFormats;
      ptranscaps ->audio_encoder.features                   = gAudioEncoder[audioenc].enccaps.features;

      ptranscaps ->muxer.container_types                    =  gMuxer[muxer].muxercaps.containerTypes;
      ptranscaps ->muxer.max_streams                        = gMuxer[muxer].muxercaps.numPorts;
      
   }
   else
   {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"ptranscaps is null");      
         status = NOT_OK;
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"");

   return status;
}


/******************************************************************************
 * Function:      HDISHIM_GetMulitplexerCapabilities()
 * Inputs:         DEVICE_NO transcoder
 *                    MUXER_CONTAINER_CAPABILITIES * capabilities
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will get the multiplexer capabilities
 ******************************************************************************/
HDI_STATUS   HDISHIM_GetMulitplexerContainerCapabilities(DEVICE_NO transcoder, MUXER_CONTAINER_CAPABILITIES * container_caps)
{
   HDI_STATUS hdistatus = OK;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
      switch (container_caps ->container_type)
      {
         case MUXER_CONTAINER_TYPE_MPEG2_TS:
         {
            container_caps ->container.mpeg2_ts .features =  gMuxer[gTransCodeInfo[transcoder].muxer].containertypecaps.u.mpeg2ts.features;
            container_caps ->container.mpeg2_ts.packet_sizes =  gMuxer[gTransCodeInfo[transcoder].muxer].containertypecaps.u.mpeg2ts.packetSizes;
            container_caps ->container.mpeg2_ts.rate_controls   = gMuxer[gTransCodeInfo[transcoder].muxer].containertypecaps.u.mpeg2ts.rateControls;
         }
            break;
         default:
          {
               VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"capabilities.container_type:%d is invalid",container_caps ->container_type);               
               hdistatus = NOT_OK;
          }
      }
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
      hdistatus = NOT_OK;
   }

  VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);

  return hdistatus;
}


/******************************************************************************
 * Function:      HDISHIM_GetVideoEncoderCodecCapabilities()
 * Inputs:         DEVICE_NO transcoder
 *                    VIDEO_ENCODING_FORMAT encoding_format
 * Ouputs:        VIDEO_ENCODER_CODEC_CAPABILITIES * codec_caps
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will get the Videoencoder codec capabilities
 ******************************************************************************/
HDI_STATUS HDISHIM_GetVideoEncoderCodecCapabilities(DEVICE_NO transcoder, VIDEO_ENCODER_CODEC_CAPABILITIES * codec_caps)
{
   HDI_STATUS hdistatus = OK;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if ((transcoder < MAX_NUM_OF_TRANSCODERS) && (NULL != codec_caps))
   {
      if( (hdistatus = SHIM_GetVideoEncoderCodecCaps(gTransCodeInfo[transcoder].videoencoder, codec_caps) != OK))
      {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
         hdistatus = NOT_OK;         
      }    
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"Invalid input params transcoders number %d codec_caps:0x%x",transcoder,codec_caps);   
      hdistatus = NOT_OK;
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;
}

/******************************************************************************
 * Function:      HDISHIM_GetVideoEncoderCodecProfileLevelCapabilities()
 * Inputs:         DEVICE_NO transcoder
 *                     VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps 
 * Ouputs:        VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will get the Videoencoder codec capabilities
 ******************************************************************************/
HDI_STATUS HDISHIM_GetVideoEncoderCodecProfileLevelCapabilities(DEVICE_NO transcoder, VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps)
{
   HDI_STATUS hdistatus = OK;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if ((transcoder < MAX_NUM_OF_TRANSCODERS) && (NULL != profile_level_caps))
   {
      if( (hdistatus = SHIM_GetVideoEncoderCodecProfileLevelCapabilities(gTransCodeInfo[transcoder].videoencoder,  profile_level_caps)) != OK)
      {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
         hdistatus = NOT_OK;         
      }    
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"Invalid input params transcoders number %d codec_caps:0x%x",transcoder,profile_level_caps);   
      hdistatus = NOT_OK;
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;   
}


HDI_STATUS	HDISHIM_GetAudioCodecCapabilities(DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_CAPABILITIES *codec_caps)
{
      HDI_STATUS hdistatus = OK;
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
      hdistatus = SHIM_GetAudioEncoderCaps(transcoder, codec_caps);
   }
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"hdistatus :%d",hdistatus);   

   return hdistatus;
}

/******************************************************************************
 * Function:      HDISHIM_GetAudioEncoderCodecProfileLevelCapabilities()
 * Inputs:         DEVICE_NO transcoder
 *                     AUDIO_ENCODING_FORMAT encoding_format
 *                      ULONG encoder_profile
 *                      ULONG encoder_profile_level
 * Ouputs:        AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * prof_level_caps
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will get the audioencoder codec capabilities
 ******************************************************************************/
HDI_STATUS   HDISHIM_GetAudioEncoderCodecProfileLevelCapabilities(DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * prof_level_caps)
{
   HDI_STATUS hdistatus = OK;
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
     hdistatus = SHIM_GetAudioEncoderCodecProfileLevelCapabilities( gTransCodeInfo[transcoder].audioencoder,prof_level_caps);
   }
   else
   {
      AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
      hdistatus = NOT_OK;
   }
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);
   
   return hdistatus;   
}

 HDI_STATUS HDISHIM_GetAudioEncoderCodecProfileLevelBitRateCapabilities( DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_BIT_RATE_CAPABILITIES * profile_level_caps)
 {
   HDI_STATUS hdistatus = OK;

   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
      hdistatus = SHIM_GetAudioEncoderCodecProfileLevelBitrateCaps(  transcoder, profile_level_caps);
   }
   else
   {
      AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
      hdistatus = NOT_OK;
   }   


   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);   

   return hdistatus;
 }


/******************************************************************************
 * Function:      HDISHIM_EnableTranscoderXt()
 * Inputs:         DEVICE_NO transcoder
 *                    XCONNECTION xconn
 * Ouputs:        
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will get the audioencoder codec capabilities
 ******************************************************************************/
HDI_STATUS	HDISHIM_EnableTranscoderXt(DEVICE_NO transcoder, XCONNECTION xconn)
{
   HDI_STATUS hdistatus = OK;
   int logdecoder,videodecoder;

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

#ifdef ENABLE_LP64_SUPPORT_TRANSCODE_HACK

VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_DEBUG_HIGH,"transcoding not enabled error");
#else
   if ( XCONNECTION_INVALID !=  xconn )
   {     
      gTransCodeInfo[transcoder].xconnection = xconn;
      /*There is no dedicated transcoder blenders for transcoding*/

      if( NUM_OF_TRANSCODING_BLENDERS == 0)
      { 
         int idx;
         
          /* Close the VBI And re-configure */
		for (idx=0;idx<MAX_NO_VBI_DEVICES;idx++  )
		{
			/*In case of the two vbi device present Considering 1 as vbi device connected to HD denc*/						
			hdistatus =  SHIM_CloseVBIDevice(idx);
			if(hdistatus !=OK)
			{
			   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Failed to close VBI Device");
			}						 
		}

        /*Closing DENC and using the SD blender for transcoding */
        SHIM_DENC_DeInit();

#if 0
         /*HD_YUV is set since SD will not be supported atall*/
         g_SHIM_denc.output_mode = DENC_HD_YUV;
         
        /*Live SD blender is used for transcoding purpose*/ 
        SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
#endif/*#if 0*/
      }

    logdecoder  = SHIM_GetLogicalDecoderFromXconn(gTransCodeInfo[transcoder].xconnection);    
    videodecoder = gSHIMDecoderContext[logdecoder].decoderContext.VideoDecoderNr;   

      if ( OK != SHIM_SetClockSyncFeedBackControl(videodecoder, CLOCK_SYNC_FEEDBACK_PULL, TRUE) )
      {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"Failed to set the feedback conrol");
         hdistatus = NOT_OK;         
      }
   }
   else
   {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"invalid xconnection set:%lu",xconn);   
         hdistatus = NOT_OK;
   }   
#endif

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;
   
}


/******************************************************************************
 * Function:      HDISHIM_GetAudioEncoderCodecProfileLevelCapabilities()
 * Inputs:         DEVICE_NO transcoder
 *                     AUDIO_ENCODING_FORMAT encoding_format
 *                      ULONG encoder_profile
 *                      ULONG encoder_profile_level
 * Ouputs:        AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * prof_level_caps
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will get the audioencoder codec capabilities
 ******************************************************************************/
HDI_STATUS	HDISHIM_DisableTranscoderXt(DEVICE_NO transcoder, XCONNECTION xconn)
{
  HDI_STATUS hdistatus = OK;
  int audioencoder,audiodecoder = -1,audioencoder_source,logicaldecoder,videodecoder = -1;
#ifdef SHIM_TRANSCODING_FEATURE
      DEVICE_NO  device_no;
      PRODUCER_DEV_TYPE   x_prod_type;
      DEVICE_NO           x_prod_dev_no;
      CONSUMER_DEV_TYPE   x_cons_type;
      DEVICE_NO           x_cons_dev_no;
#endif/*SHIM_TRANSCODING_FEATURE*/

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

#ifdef SHIM_TRANSCODING_FEATURE
     hdistatus = COREResolveXconnectionXt((XCONNECTION)xconn, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
     if(hdistatus != OK)
     {
         PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"***Demux_StartStopVideoElementryFilter: COREResolveXconnectionXt returned %u\n", hdistatus);
         return  NOT_OK;
     }   
#endif/*SHIM_TRANSCODING_FEATURE*/

   audioencoder = gTransCodeInfo[transcoder].audioencoder;

   logicaldecoder = SHIM_GetLogicalDecoderFromXconn(xconn);
   if (logicaldecoder == -1)
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"error logicaldecoder :%d",logicaldecoder);   
      return NOT_OK;
  }

   if( NUM_OF_TRANSCODING_BLENDERS == 0)
   {   
        /*Closing DENC and reusing SD blender for live */
/*        SHIM_DENC_DeInit(); */

         /*SHIM_CONFIG_DENC_CONFIG_MODE is set back when transcoding is disabled */
//         g_SHIM_denc.output_mode = SHIM_CONFIG_DENC_CONFIG_MODE;
         
        /*Live SD blender is used for transcoding purpose*/ 
    //    SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);


        if ( -1 != logicaldecoder )
        {
           videodecoder = gSHIMDecoderContext[logicaldecoder].decoderContext.VideoDecoderNr;
        }
         
        SHIM_RemoveViewportsFromBlender(gVideoEncoder[gTransCodeInfo[transcoder].videoencoder].blender_idx,gVideoDecoder[videodecoder].videoSurfaceNumber);

       /*Restore the graphics viewports again when transcoding stops*/
        SHIM_RestoreGraphicsViewports(gVideoEncoder[gTransCodeInfo[transcoder].videoencoder].blender_idx);
   }   
   
   if (logicaldecoder < MAX_NUM_LOGICAL_DECODER )   
   {
      audiodecoder = gSHIMDecoderContext[logicaldecoder].decoderContext.AudioDecoderNr;
   }

   audioencoder_source = gAudioEncoder[audioencoder].encodersource;  


   
#ifdef SHIM_TRANSCODING_FEATURE
    if ((x_cons_type ==  CDT_DECODER_TO_DRM_TO_NETWORK)
      ||(x_cons_type ==  CDT_DECODER_TO_DRM_TO_FILE))
    {

       if ( gMuxer[gTransCodeInfo[transcoder].muxer].state != MUXER_CONFIGURED )
       {
          SHIM_UpdateTrancoderStatus(transcoder, MUXER , -1, MUXER_ATTACHED);
       } 

       SHIM_DetachMuxerPorts(gSHIMDecoderContext[logicaldecoder].xconn, AUDIO_STREAM);
       SHIM_DetachMuxerPorts(gSHIMDecoderContext[logicaldecoder].xconn, VIDEO_STREAM);
       
       SHIM_UpdateTrancoderStatus(transcoder,(VIDEO_ENCODER | AUDIO_ENCODER), ENCODER_STOPPED, 0);
    }         
#endif /* SHIM_TRANSCODING_FEATURE */
   SHIM_TermVideoEncoder(transcoder);
   SHIM_TermAudioEncoder(transcoder);

   audioencoder = gTransCodeInfo[transcoder].audioencoder;
   SHIMDeattachAudioMixer(audioencoder_source, gAudioDecoder[audiodecoder].devName);

   if( NUM_OF_TRANSCODING_BLENDERS == 0)
   {
      hdistatus = SHIM_RestorePlaybackConnection(SD_BLENDER,videodecoder);
   }




   gTransCodeInfo[transcoder].xconnection = XCONNECTION_INVALID;


   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;      
}

/******************************************************************************
 * Function:      HDISHIM_SetMultiplexerParams()
 * Inputs:         DEVICE_NO transcoder
 *                     MUXER_CONFIG *config
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will Configure Multiplexer
 ******************************************************************************/
HDI_STATUS	HDISHIM_SetMultiplexerParams(DEVICE_NO transcoder, MUXER_CONFIG *config)
{
   HDI_STATUS hdistatus = OK;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
      if ( (hdistatus = SHIM_ConfigureMuxer(gTransCodeInfo[transcoder].muxer, config)) != OK )
      {
         VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"Muxer configuration failed %d");            
      }
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
      hdistatus = NOT_OK;
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;
      
}


/******************************************************************************
 * Function:      HDISHIM_SetVideoEncoderParams()
 * Inputs:         DEVICE_NO transcoder
 *                     VIDEO_ENCODER_CONFIG *config
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will Configure Video Encoder
 ******************************************************************************/
HDI_STATUS	HDISHIM_SetVideoEncoderParams(DEVICE_NO transcoder, VIDEO_ENCODER_CONFIG *config)
{
   HDI_STATUS hdistatus = OK;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
         if ( OK != SHIM_FillVideoEncoderConfiguration(transcoder, config) )
         {
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);
            hdistatus = NOT_OK;
         }
         else
         {
               if(OK != SHIM_ConfigureVideoEncoder(transcoder) )
               {
                  VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR," Configure video encoder failed transcoder:%d",transcoder);   
                  hdistatus = NOT_OK;
               }
         }
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
      hdistatus = NOT_OK;
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;
      
   
}

/******************************************************************************
 * Function:      HDISHIM_SetAudioEncoderParams()
 * Inputs:         DEVICE_NO transcoder
 *                     AUDIO_ENCODER_CONFIG *config
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will Configure Audio Encoder
 ******************************************************************************/
HDI_STATUS	HDISHIM_SetAudioEncoderParams(DEVICE_NO transcoder, AUDIO_ENCODER_CONFIG *config)
{
   HDI_STATUS hdistatus = OK;
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
         if ( OK != SHIM_FillAudioEncoderConfig(gTransCodeInfo[transcoder].audioencoder, config) )
         {
            AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);
            hdistatus = NOT_OK;            
         }      
         else
         {
               if (OK != SHIM_ConfigureAudioEncoder(transcoder) )
               {
                  AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Configure audio encoder failed");
                  hdistatus = NOT_OK;
                }
         }
   }
   else
   {
      AUDIOENCODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
      hdistatus = NOT_OK;
   }
   
   AUDIOENCODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;   
}

/******************************************************************************
 * Function:      SHIM_InitializeTranscodeOutputBuffer()
 * Inputs:         None
 *                     
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will Initialize the Transcode output buffer
 ******************************************************************************/
void SHIM_InitializeTranscodeOutputBuffer( void  )
{
   int count;
   for(count = 0;count < MAX_NO_TRANSCODE_OUTPUT_BUFFER; ++count)
   {
      gTransOutputBuffer[count].transcoder = -1;
   }
}


/*
   HDI_STATUS hdistatus = OK;
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"transcodernumber :%d",transcoder);

   if (transcoder < MAX_NUM_OF_TRANSCODERS)
   {
      
   }
   else
   {
      VIDEOENCODER_DBG(FEATURE_VIDEOENCODER, SHIM_LOG_ERROR,"transcoders number is invalid %d",transcoder);   
      hdistatus = NOT_OK;
   }
   
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:%d",hdistatus);

   return hdistatus;

*/

/*
HDI_STATUS SHIM_ResetTranscoderInfo(int transcoder)
{
   int videoencoder;
   
   videoencoder = gTransCodeInfo[transcoder].videoencoder;
   if(-1 != gVideoEncoder[videoencoder].blender_idx)
   {
      g_SHIM_blenders[gVideoEncoder[videoencoder].blender_idx].IsUsed = FALSE;
   }   
}
*/


HDI_STATUS SHIM_UpdateTrancoderStatus( int Transcoder, TRANSCODING_DEVICES TranscodingDevice,ENCODER_STATES encStates,MUXER_STATES muxerStates )
{
   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_ENTRY,"transcodernumber :%d",Transcoder);
    
   if ( TranscodingDevice & MUXER)
   {
      SHIM_SetMuxerState(gTransCodeInfo[Transcoder].muxer, muxerStates);
   }
   
   if ( TranscodingDevice &  VIDEO_ENCODER )
   {
      SHIM_SetVideoEncoderState(gTransCodeInfo[Transcoder].videoencoder, encStates);
   }

   if ( TranscodingDevice &  AUDIO_ENCODER )
   {
      SHIM_SetAudioEncoderState(gTransCodeInfo[Transcoder].audioencoder, encStates);
   }   

   VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_INTERNAL_EXIT,"hdistatus:OK");   
   return OK;   
}
#endif /*SHIM_TRANSCODING_FEATURE*/

