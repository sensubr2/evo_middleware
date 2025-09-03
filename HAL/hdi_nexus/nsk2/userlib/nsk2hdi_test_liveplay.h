/***************************************************************************
 *     (c)2007-2010 Broadcom Corporation
 *
 *  This program is the proprietary software of Broadcom Corporation and/or its licensors,
 *  and may only be used, duplicated, modified or distributed pursuant to the terms and
 *  conditions of a separate, written license agreement executed between you and Broadcom
 *  (an "Authorized License").  Except as set forth in an Authorized License, Broadcom grants
 *  no license (express or implied), right to use, or waiver of any kind with respect to the
 *  Software, and Broadcom expressly reserves all rights in and to the Software and all
 *  intellectual property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU
 *  HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY
 *  NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1.     This program, including its structure, sequence and organization, constitutes the valuable trade
 *  secrets of Broadcom, and you shall use all reasonable efforts to protect the confidentiality thereof,
 *  and to use this information only in connection with your use of Broadcom integrated circuit products.
 *
 *  2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *  AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *  WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH RESPECT TO
 *  THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL IMPLIED WARRANTIES
 *  OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE,
 *  LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION
 *  OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF
 *  USE OR PERFORMANCE OF THE SOFTWARE.
 *
 *  3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR ITS
 *  LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL, INDIRECT, OR
 *  EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY RELATING TO YOUR
 *  USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM HAS BEEN ADVISED OF
 *  THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT
 *  ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE
 *  LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF
 *  ANY LIMITED REMEDY.
 *
 * $brcm_Workfile:  $
 * $brcm_Revision: $
 * $brcm_Date: $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log:  $
 * 
 *
 **************************************************************************/
#ifndef NSK2HDI_TEST_LIVEPLAY_H__
#define NSK2HDI_TEST_LIVEPLAY_H__

/*=***********************************
*************************************/
#include "nexus_platform.h"
#include "nexus_pid_channel.h"
#include "nexus_parser_band.h"
#include "nexus_video_decoder.h"
#include "nexus_stc_channel.h"
#include "nexus_display.h"
#include "nexus_video_window.h"
#include "nexus_video_input.h"
#include "nexus_audio_dac.h"
#include "nexus_audio_decoder.h"
#include "nexus_audio_output.h"
#include "nexus_audio_input.h"
#include "nexus_spdif_output.h"
#include "nexus_composite_output.h"
#include "nexus_component_output.h"
#include "bstd.h"
#include "bkni.h"
#include <stdio.h>
#include <stdlib.h>
#if NEXUS_DTV_PLATFORM
#include "nexus_platform_boardcfg.h"
#endif
/*
#include "bsp_secure.h"
*/
	
#include "nsk2hdi.h"
/*#include "nexus_pid_channel.h"*/


#ifdef __cplusplus
extern "C"
{
#endif

typedef struct LivePlaySettings{
	unsigned int parserBand;
	NEXUS_AudioCodec audioCodec;
	NEXUS_VideoCodec videoCodec;
#if 0
	unsigned int videoPid;
	unsigned int audioPid;	
	unsigned int pcrPid;
	
	unsigned int ecm_conn;
#endif	
}LivePlaySettings;

typedef struct NSK2HDI_TEST_LivePlay
{
/*Below members are for live play*/
	LivePlaySettings  settings;
	unsigned int inputBand;
/*	
    NEXUS_PidChannelHandle videoPidChannel;
    NEXUS_PidChannelHandle audioPidChannel;	
    NEXUS_PidChannelHandle pcrPidChannel;	
*/    
    NEXUS_StcChannelHandle stcChannel;
    NEXUS_VideoDecoderStartSettings videoProgram;
    NEXUS_AudioDecoderStartSettings audioProgram;
	NEXUS_VideoDecoderHandle vdecode;
    NEXUS_AudioDecoderHandle pcmDecoder;
    NEXUS_AudioDecoderHandle compressedDecoder;
    NEXUS_DisplayHandle display;
    NEXUS_VideoWindowHandle window;
    NEXUS_PlatformConfiguration platformConfig;
} NSK2HDI_TEST_LivePlay_t;

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_GetDefaultSettings(LivePlaySettings *pSettings);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_Open(XConnection_t *xconn,LivePlaySettings *pSettings);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_Close(XConnection_t *xconn);

/*
NSK2HDI_STATUS NSK2HDI_Test_LivePlay_Init(unsigned long xconn);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_UnInit(unsigned long xconn);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_Start(unsigned long xconn);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_Stop(unsigned long xconn);
*/

int NSK2HDI_Test_LivePlay_ConfigCA(NDS_ULONG xconn);

int NSK2HDI_Test_LivePlay_RemoveCA(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_SetStreamerInput(XConnection_t *xconn, unsigned int parserBand);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_OpenStcChannel(XConnection_t *xconn,unsigned short pid);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_CloseStcChannel(XConnection_t *xconn,unsigned short pid);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_AddVideoOutput(XConnection_t *xconn,unsigned short pid);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_RemoveVideoOutput(XConnection_t *xconn,unsigned short pid);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_AddAudioOutput(XConnection_t *xconn,unsigned short pid);

NSK2HDI_STATUS NSK2HDI_Test_LivePlay_RemoveAudioOutput(XConnection_t *xconn,unsigned short pid);


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif


