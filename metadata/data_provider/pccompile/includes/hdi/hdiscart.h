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
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdiscart.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   jhlee  $$Date:   Mar 07 2008 15:44:16  $
*
******************************************************************************/

#ifndef _HDISCART_H
#define _HDISCART_H

#ifndef DEVICE_H
#include "device.h"
#endif

typedef enum component_sources
{
    RF_TUNER      = 0,
    MPEG_DECODER  = 1
} COMPONENT_SOURCES;


/* VCR_SCART, TV_SCART and RF_bit-mask values */
#define AV_OUTPUT_DEVICE_NOT_FITTED			0x00
#define AV_LOOPTHROUGH_MODE_SUPPORTED		0x01
#define AV_SOURCE_MODE_SUPPORTED			0x02
#define AV_BOTH_MODES_SUPPORTED				0x04

/* Additional bit-mask values for VCR_SCART and TV_SCART */
#define SCART_V_COMPOSITE_AND_RGB_SUPPORTED	0x10
#define SCART_V_COMPOSITE_ONLY_SUPPORTED	0x20
#define SCART_V_COMPOSITE_AND_Y_C_SUPPORTED	0x40
#define SCART_V_Y_C_SUPPORTED				0x80

typedef struct sd_analog_output_capability{
	UBYTE VCR_SCART;
	UBYTE TV_SCART;
	UBYTE RF_OUT;
	UBYTE Reserved;
}SD_ANALOG_OUTPUT_CAPABILITY;


extern HDI_STATUS CORESetSDAnalogOutCapabilities(SD_ANALOG_OUTPUT_CAPABILITY *capabilities);
extern HDI_STATUS HDISetAVRoutingMode (AV_ROUTING_MODES scart_routing_mode,
                                       AV_ROUTING_MODES rf_routing_mode);
extern HDI_STATUS HDISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level,
                                   SCART_PIN8_LEVELS tv_pin8_level);
extern HDI_STATUS HDISetScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format,
                                          SCART_VIDEO_FORMATS tv_video_format);
extern HDI_STATUS HDISetRFModulatorFrequency (ULONG vision_carrier);
extern HDI_STATUS HDISetIRReceiverPower (BOOLEAN state);
/*
 * Included to support analogue channel selection
 *  (mainly cable systems).
 *
 *  IPW 5th January 2001
 */
extern HDI_STATUS HDISelectAnalogueOutput(BOOLEAN enabled);

#endif /* #ifndef _HDISCART_H */

