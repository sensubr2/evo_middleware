/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name         :  HDI to CDI Conversion Layer
*  File Name                  :  shim_watermark.h
*  Author                      :  vedhanayagamg
*  Originated                 :  06/Aug/2013
*
******************************************************************************/
/*
CQ=> ULive01738313 - Watermarking feature support - CI_0418_01
*/

#ifndef _SHIM_WATERMARK_H
#define _SHIM_WATERMARK_H

#include "common.h"
#include "drvinit.h"

typedef enum
{
	WATERMARK_TARGET_DEVICE_NONE,	/* Watermark channel device initialized with NONE until find the target device */
	WATERMARK_TARGET_DEVICE_VIDEO,		/* Watermark channel device can be attached to target device that processes video ES */
	WATERMARK_TARGET_DEVICE_AUDIO,       /* Watermark channel device can be attached to target device that processes audio ES */
	WATERMARK_TARGET_DEVICE_AUDIO_VIDEO       /* considered two Watermark channel devices, each one can be attached to each target devices that processes ES */	
} WATERMARK_TARGET_DEVICE_TYPE;


HDI_STATUS SHIM_WatermarkingSetup(void);
void SHIM_WatermarkingAttachTarget(DEVICE_NO decoder_no, 
										WATERMARK_TARGET_DEVICE_TYPE targetDeviceType, 
										USHORT esPid, 
										ULONG  encodedFormats);
void SHIM_WatermarkingDetachTarget(DEVICE_NO decoder_no, 
										WATERMARK_TARGET_DEVICE_TYPE targetDeviceType);
#endif 

