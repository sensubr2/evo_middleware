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
*  File Name           :  shim_output.h
*  Author               :  
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of audio/video output states
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29  $
*******************************************************************************/
/*
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 
CQ=>ULive00962805- (actually modified to address the compilation error in TataSKy platform)
CQ=>ULive01275697 - Need to provide SHIM Configurations to control MAX and MIN Volume for projects v2.83
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
*/
#ifndef SHIM_OUTPUT_H
#define SHIM_OUTPUT_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h> 
#include <common.h>
#include <audiomixer.h>
#include <audiopostprocessor.h>
#include <audiooutput.h>
#include <digitaloutput.h>
#include <spdifformatter.h>
#include "type.h"
#include "hditype.h"
#include "hdiaudio.h"
#include "ucos.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvaudioout.h"
#include "drvvideoout.h"
#include "shim_decoder.h"

typedef enum _shim_device_state{
	SHIM_DEVICE_CLOSED,
	SHIM_DEVICE_OPENED,
	SHIM_DEVICE_CONFIGURED,
	SHIM_DEVICE_ATTACHED,
	SHIM_DEVICE_STOPPED,
	SHIM_DEVICE_RUNNING,
	SHIM_DEVICE_MUTED
}SHIM_DEVICE_STATE;

typedef enum _mute_status{
       AUDIO_UN_MUTE =0,
       AUDIO_MUTE
}SHIM_MUTE_STATUS;

#define MALLOC malloc
#define OPEN open

/* The value of EPG_MAX_VOLUME is changed from 40 to 90. This is done because the audio 
 * attenuation levels are different in M5.x and M6.x drivers. Having a value of 40 is creating a 
 * problem in boxes when they are upgraded to M6.x drivers. The problem is because the old attenuation 
 * level (0-90) is being stored in the NVRAM and CORE is making a call to HDISetAudioLevels with that 
 * value. Due to this, audio is not heard when we come out of standby/standby-reboot scenario.
 * The correct solution to this problem is that EPG should save percentage volume and not the value in 
 * NVRAM. Once those changes are done in the EPG, this can be reverted back to 40 */

#ifdef SHIM_CONFIG_MAX_VOLUME
#define EPG_MAX_VOLUME SHIM_CONFIG_MAX_VOLUME
#else 
#define EPG_MAX_VOLUME 90
#endif

#ifdef SHIM_CONFIG_MIN_VOLUME
#define EPG_MIN_VOLUME SHIM_CONFIG_MIN_VOLUME
#else 
#define EPG_MIN_VOLUME 0
#endif

extern OS_EVENT *gAudioOutSem;

#define ENTER_PROTECTED_AUDIO_OUT() \
{ \
	UBYTE err; \
	OSSemPend(gAudioOutSem, OS_NO_TIMEOUT, &err); \
	if (err != OS_NO_ERR)  \
	{    \
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to acquire the audioout semaphore");  \
	       return NOT_OK;  \
	}  \
}

#define LEAVE_PROTECTED_AUDIO_OUT() \
{ \
	OSSemPost(gAudioOutSem); \
}

char *audiodevice_state_to_string(SHIM_DEVICE_STATE state);
#endif
