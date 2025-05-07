/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    INCLUDE
*  Task/Module Name    :    API HDI CORE and APPLICATIONS
*  File Name           :    device.h
*  Author              :    
*  Originated          :
*
*  Description         :	definitions for additional hardware, external
*                      :	to the box
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   BERRYW  $$Date:   Mar 22 2002 09:46:46  $
*
******************************************************************************/

#ifndef DEVICE_H       
#define DEVICE_H      

/* Definitions for modem */
typedef enum pulse_ratios               
{
    RATIO_39_61  = 0,
    RATIO_33_67  = 1,
	RATIO_35_65  = 2  /* India */
} PULSE_RATIOS;

typedef enum mod_standard
{
    V_22_MOD       = 0,
    V_22_BIS_MOD   = 1,
    BELL_212A_MOD  = 2,
    BELL_103_MOD   = 3,
    AUTO_MOD       = 4,
    V_34_MOD       = 5,
    V_32_MOD       = 6,
    V_32_BIS_MOD   = 7,
	V_90_MOD	   = 8
} MOD_STANDARD;

typedef enum dial_mode
{
    PULSE_DIAL_MODE = 0,
    TONE_DIAL_MODE  = 1,
    AUTO_DIAL_MODE  = 2
} DIAL_MODE;

typedef enum error_mode
{
    NO_ERROR_CORRECTION    = 0,
    V_42_ERROR_CORRECTION  = 1,
    AUTO_ERROR_CORRECTION  = 2
} ERROR_MODE;

typedef enum flow_mode
{
    NO_MODEM_FLOW_CONTROL  = 0,
    SW_MODEM_FLOW_CONTROL  = 1
} FLOW_MODE;

typedef enum compression_mode
{
    NO_COMPRESSION        = 0,
    V_42_BIS_COMPRESSION  = 1,
    AUTO_DATA_COMPRESSION = 2,
    MNP5_DATA_COMPRESSION = 3
} COMPRESSION_MODE;

typedef struct modem_params
{
    UBYTE        dial_tone_wait;
    UBYTE        carrier_wait;
    UBYTE        dial_pause_time;
    UBYTE        carrier_detect_time;
    UBYTE        carrier_loss_time;
    UBYTE        conn_inact_time;
    UBYTE        dtmf_interval;
    PULSE_RATIOS pulse_ratio;
    MOD_STANDARD modulation_type;
    DIAL_MODE    dialling_mode;
    ERROR_MODE   error_correction;
    FLOW_MODE    flow_control;
    USHORT       update_mask;
    COMPRESSION_MODE data_compression;
} MODEM_PARAMS;

/* definitions for IR Mouse interface */
typedef enum
{
	IR_DEVICE_VCR	 = 0,
	IR_DEVICE_TV	 = 1,
	IR_DEVICE_STEREO = 2,
	IR_DEVICE_DVD	 = 3
} IR_DEVICE_TYPE;

typedef enum
{
	IR_COMMAND_ZERO		 	= 0,  			 
	IR_COMMAND_ONE			= 1, 			 
	IR_COMMAND_TWO			= 2,				 			   	 	
	IR_COMMAND_THREE		= 3,			 		   		
	IR_COMMAND_FOUR			= 4,			  		 			   		
	IR_COMMAND_FIVE			= 5,			  		 			   	
	IR_COMMAND_SIX			= 6,		 		   
	IR_COMMAND_SEVEN		= 7,		 	 	   
	IR_COMMAND_EIGHT		= 8,		 	 
	IR_COMMAND_NINE			= 9,		 	 
	IR_COMMAND_POWER_ON  	= 10,	 	 
	IR_COMMAND_POWER_OFF 	= 11,	 	 						   
	IR_COMMAND_RECORD	 	= 12,	 	 						   
	IR_COMMAND_STOP		 	= 13,	 		 					   
	IR_COMMAND_ENTER		= 14,	 	 					   
	IR_COMMAND_CHANNEL_UP	= 15,	 	 					   
	IR_COMMAND_CHANNEL_DOWN	= 16,	 			 			   
	IR_COMMAND_PLAY			= 17,	 	 					   
	IR_COMMAND_FAST_FORWARD	= 18,	 		 				   
	IR_COMMAND_REWIND		= 19,	 	 
	IR_COMMAND_PAUSE		= 20,
	IR_COMMAND_SKIP_FORWARD	= 21,
	IR_COMMAND_SKIP_REWIND	= 22,
	IR_COMMAND_FACE_HAPPY	= 23,
	IR_COMMAND_FACE_SAD  	= 24
		 	 
} IR_COMMAND;

/* definitions for SCART */
typedef enum av_routing_modes
{
    AV_LOOPTHROUGH_MODE  = 0,
    AV_SOURCE_MODE       = 1,
    AV_BOTH_MODES        = 2
} AV_ROUTING_MODES;

typedef enum scart_pin8_levels
{
    PIN_8_INACTIVE    = 0,
    ASPECT_RATIO_4_3  = 1,
    ASPECT_RATIO_16_9 = 2
} SCART_PIN8_LEVELS;

typedef enum scart_video_formats
{
    V_COMPOSITE_AND_RGB  = 0,
    V_COMPOSITE_ONLY     = 1,
    V_COMPOSITE_AND_Y_C  = 2,
    V_Y_C                = 3
} SCART_VIDEO_FORMATS;

/* defines for relay contacts */
typedef enum contacts
{
	CONTACT_0  = 0,
	CONTACT_1  = 1,
	CONTACT_2  = 2,
	CONTACT_3  = 3,
	CONTACT_4  = 4,
	CONTACT_5  = 5,
	CONTACT_6  = 6,
	CONTACT_7  = 7
} CONTACTS;

#endif /* #ifndef TYPE_H */

