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
 *  File Name           :  shim_videoencoder.h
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
 /*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/
/*CQ=>ULive01506568 - Transcoding support in SHIM CI_397*/
#ifndef __SHIM_VIDEO_ENCODER_H__
#define __SHIM_VIDEO_ENCODER_H__


 #include "type.h"
 #include "hditype.h"
 #include "ucos.h"
 #include "hdishim_transcoder.h"
 #include "videoencoder.h" 

#define SHIM_MAX_ENCODER_CODECS_SUPPORTED 4



typedef struct _shimVideoEncoderMPEG2Caps
{
    uint8_t   gopTypes;
    uint32_t  gopLengthMax;
    uint32_t  numBframesMax;
    uint32_t  displayAspectRatios;
}SHIM_VIDEO_ENCODER_MPEG2_CAPS;

typedef struct _shimVideoEncoderMPEG4AVCCaps
{
    uint8_t   entropyModes;
    uint8_t   rauTypes;
    uint32_t  rauLengthMax;
    uint32_t  numBframesMax;
    uint8_t   keyFrameModes;
    uint8_t   restrictedSampleAspectRatioFlag;
    uint32_t  restrictedSampleAspectRatio;
}SHIM_VIDEO_ENCODER_MPEG4_CAPS;

typedef union _shimVideoEnccaps
{
   SHIM_VIDEO_ENCODER_MPEG2_CAPS mpeg2caps;
   SHIM_VIDEO_ENCODER_MPEG4_CAPS mpeg4caps;
}SHIM_VIDEO_ENCODER_CODEC_SPECIFIC_CAPS;

typedef struct _videoencoderprofilelevelcaps
{
   uint32_t encodedformatprofilelevel;
    uint32_t   bitRateMin;
    uint32_t   bitRateMax;
    uint32_t   frameRates;
    Dimension  resolutionMin;
    Dimension  resolutionMax;   
   
}SHIM_ENCODER_FORMAT_PROFILE_LEVEL_CAPS;

typedef struct _videoencoderformatprofilescaps
{
   uint32_t encodedformatprofile;
   uint32_t encodedformatprofilelevels;
   int           numcodecsprofilelevelsup;
   SHIM_ENCODER_FORMAT_PROFILE_LEVEL_CAPS *profilelevelcaps; 
   
}SHIM_ENCODER_FORMAT_PROFILE_CAPS;

typedef struct _videoencodercodeccaps
{
    uint32_t  encodedFormat;
    uint32_t  encodedFormatProfiles;
    int           numcodecsprofilesup;
    SHIM_ENCODER_FORMAT_PROFILE_CAPS *profilecaps;  
    uint32_t  features;
    uint8_t   rateControls;
    int32_t   widthAlignment;
    int32_t   heightAlignment;
    uint8_t   scanTypes;   
    SHIM_VIDEO_ENCODER_CODEC_SPECIFIC_CAPS   CodecSpecificCaps;
    
}SHIM_VIDEOENCODER_CODEC_CAPS;

/* VideoEncoderCapsV0 structure */
typedef struct _videoencodercaps
{
    uint32_t  features;
    uint32_t  encodedFormats;
    int           numcodecssupported;
    SHIM_VIDEOENCODER_CODEC_CAPS *codeccaps;
    uint8_t   sharedHardwareEncoderIndex;
    uint8_t   numSourceConnections;
} SHIM_VIDEO_ENCODER_CAPS;


typedef struct _shim_video_encoder
{
   int                          fd;        /* Encoder file descriptor */
   OS_EVENT                     *sem;      /* Semaphore to protect the instance of the encoder */   
   char                         devName[NDS_MAX_DEV_LENGTH];  /* Encoder device name */
   ENCODER_STATES     state;/*State of the video encoder*/
   SHIM_VIDEO_ENCODER_CAPS    enccaps; /* Videoencoder basic capabilities */
   VideoEncoderFrameRateConversionCaps  framerateconv;                /* VideoEncoder Frame rate conversion caps */  
   VideoEncoderConfigure            encConfig;        /*Encoder Configured params*/
    uint32_t                    subscribed_events;  /* Video encoder events subscribed */
    uint32_t                     versions;
    char**                       sourcenames;   /*Connection source names of the video encoder*/
    int                             transcodernumber; /*Which transcoder is using this encoder*/
    int                             blender_idx; /*Blender Index*/
    
} SHIM_VIDEO_ENCODER;


/****************Function****************************/

HDI_STATUS SHIM_ConfigureVideoEncoder(int transcoder);
HDI_STATUS   SHIM_GetVideoEncoderCodecCaps( int VideoEncoder, VIDEO_ENCODER_CODEC_CAPABILITIES * codec_caps);
HDI_STATUS SHIM_GetVideoEncoderCodecProfileLevelCapabilities(int VideoEncoder, VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps);
HDI_STATUS SHIM_TermVideoEncoder(int transcoder);
int  SHIM_GetTranscoderNumber(XCONNECTION xconn);
HDI_STATUS SHIMSetupTranscodeOutputBuff( int transcodeoutput );
HDI_STATUS  SHIM_FillVideoEncoderConfiguration(int transcoder,VIDEO_ENCODER_CONFIG *config);

#endif/*__SHIM_VIDEO_ENCODER_H__*/

