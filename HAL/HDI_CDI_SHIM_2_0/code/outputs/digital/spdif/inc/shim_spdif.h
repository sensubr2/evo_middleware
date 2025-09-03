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
 *  File Name                  :  shim_spdif.h
 *  Author                      :  
 *  Originated                 :  
 *
 *  Description                :  Header file for SPDIF Formatter Module
 *
 ******************************************************************************/
#ifndef SHIM_SPDIF_H
#define SHIM_SPDIF_H

/******************************************************************************
 *  Variable declarations - SPDif Formatter (SPDIF_SUPPORTED)
 *******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00571323 - Dual SPDIF implementation will not work if spdifID = 1 is returned from ioctl_HDMI_GET_CONNECTION_IDS v1.89 */
/*CQ=>ULive01120508 - porting to main the linear volume control for all audio output devices v2.35*/
/*CQ=>ULive01461778 ->Changes to support Dolby TB 11 audio level matching across outputs. CI_252 */
/*
    CQ=>ULive01461778-Changes to support Dolby TB 11 audio level matching across outputs. CI_294
    CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505
*/

#include "hdishim_av.h"
#ifdef SPDIF_SUPPORTED


#define  SPDIF_DECODER_ATTACH_ID    0
#define  SPDIF_MIXER_ATTACH_ID         0xff  /*none*/
#define  NO_AUDIO_DELAY     0


typedef enum
{
    SHIM_SPDIFF_NO_ATTACHMENT     = 0, /* Indicates that the SPDIFF is not attached to any outputs */
    SHIM_SPDIFF_HDMI_ATTACHMENT   = 1, /* SPDIFF is attached to HDMI device */
    SHIM_SPDIFF_IEC958_ATTACHMENT = 2 /* SPDIFF is attached to IEC958 outputs */
}SHIM_SPDIFF_CONSUMER_ATTACHMENTS;


typedef struct _shim_spdif_formatter
{
    int                                  fd;                               /* the file descriptor of the spdif formatter*/
    SHIM_MUTE_STATUS      mute;                            /*mute status of spdif*/
    SPDIFCapsEx                  capsEx;                            /*Caps of spdif formatter*/
    SPDIFAttachments          attachments;       /*attachments of spdif*/
	DIGITAL_AUDIO_SOURCES source;            /* specifies the audio source for spdiffs*/
    uint8_t                            audioMode;               /*spdif current mode*/   
    uint16_t                          delayApplied;            /* Variable indicating if there is delay applied on SPDIF */
    bool                                bIsRunning;                 /*flag to indicate spdif running status*/
    int16_t                            attenuation;                   /*attenuation applied on spdif...cdi value*/ 
    int16_t                            attenuation_offset;
    bool                                is_delay_set;        /*is delay set by core*/
    uint16_t                          delay;                    /*delay set*/
    uint16_t              delayMax; /* delay max supported by spdif formatter */
    SHIM_DEVICE_STATE      state;                     /*state of spdif device */    
    SHIM_SPDIFF_CONSUMER_ATTACHMENTS  consumer;  /* indicates the output attachment for SPDIFF */
    DeviceName                      sourceName;                /*use this only of V4 capabilities and later*/
#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
   DIGITAL_AUDIO_USER_PREFERNCE    		   	user_set_mode; /*based on user settings  mode PCM.AC3.AC3+*/
   int 									last_set_volume;
#endif
}SHIM_SPDIF_FORMATTER;

typedef enum _digital_attenuation_option
{
    FULL_VOLUME_CONTROL=1,
    PARTIAL_VOLUME_CONTROL=2,
    NO_VOLUME_CONTROL=3,
    NO_VOLUME_CONTROL_ON_SPDIF=4
}DIGITAL_ATTENUATION_OPTION;



#endif
#endif /* SHIM_SPDIF_H */

