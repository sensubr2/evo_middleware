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
#ifndef NSK2HDI_TEST_RECPB_H__
#define NSK2HDI_TEST_RECPB_H__

/*=***********************************
*************************************/
#include "nexus_platform.h"
#include "nexus_pid_channel.h"
#include "nexus_parser_band.h"
#include "nexus_recpump.h"
#if NEXUS_HAS_RECORD
#include "nexus_record.h"
#endif
#if NEXUS_HAS_PLAYBACK
#include "nexus_playback.h"
#include "nexus_file.h"
#endif
	
#include <stdio.h>
#include "bstd.h"
#include "bkni.h"
#include "bkni_multi.h"
#include <assert.h>
	
#include "nsk2hdi.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum XConnection_RecPb_eIO
{
	XConnection_RecPb_eFile,
	XConnection_RecPb_eBuffer
}XConnection_RecPb_eIO;


typedef struct RecPbSettings{
	XConnection_RecPb_eIO	ioFormat;		
	NDS_USHORT		esaSelection; 
	
}RecPbSettings;

typedef struct NSK2HDI_TEST_RecPb
{
	RecPbSettings  settings;
	NEXUS_PlaypumpHandle playpump;
	BKNI_EventHandle playback_event; 
	NEXUS_RecpumpHandle upRecPump;
	BKNI_EventHandle upRecEvent; 
	NEXUS_RecpumpHandle lowRecPump;
	BKNI_EventHandle lowRecEvent; 
/*	
    NEXUS_PidChannelHandle pidCh0;
	unsigned int pid;
*/	
/*Below members are for NSK2HDI module*/
/*
	NEXUS_ModuleHandle Nsk2Hdi_handle;
	NSK2HDI_HANDLE	CaSoCGroup_handle;
	NSK2HDI_HANDLE  Nsk_handle;
	NSK2HDI_HANDLE	CmChannelTable_handle;
	NSK2HDI_HANDLE  CaPIDProxy_Handle;
	NSK2HDI_HANDLE CmChannel_handle;
*/	
} NSK2HDI_TEST_RecPb_t;



#if 0

typedef struct NSK2HDI_TEST_LivePlay_Handle
{
/*Below members are for live play*/
	LivePlaySettings  settings;
	unsigned int inputBand;
    NEXUS_PidChannelHandle videoPidChannel;
    NEXUS_PidChannelHandle audioPidChannel;	
    NEXUS_PidChannelHandle pcrPidChannel;	
    NEXUS_StcChannelHandle stcChannel;
    NEXUS_VideoDecoderStartSettings videoProgram;
    NEXUS_AudioDecoderStartSettings audioProgram;
	NEXUS_VideoDecoderHandle vdecode;
    NEXUS_AudioDecoderHandle pcmDecoder;
    NEXUS_AudioDecoderHandle compressedDecoder;
    NEXUS_DisplayHandle display;
    NEXUS_VideoWindowHandle window;
    NEXUS_PlatformConfiguration platformConfig;
/*Below members are for NSK2HDI module*/
	NEXUS_ModuleHandle Nsk2Hdi_handle;
	NSK2HDI_HANDLE	CaSoCGroup_handle;
	NSK2HDI_HANDLE  Nsk_handle;
	NSK2HDI_HANDLE	CmChannelTable_handle;
	NSK2HDI_HANDLE  CaPIDProxy_videoHandle;
	NSK2HDI_HANDLE  CaPIDProxy_audioHandle;
	NSK2HDI_HANDLE CmChannel_handle;
	NSK2HDI_HANDLE CmChannel_handle2;
} XConnection_LivePlay_t;
#endif

#if 1
NSK2HDI_STATUS Nsk2hdi_Test_AllocateSinglePacketProcessingXConnection(
NSK2HDI_HANDLE CmChannelTable_handle,
unsigned long *xconn);

NSK2HDI_STATUS Nsk2hdi_Test_DeallocateSinglePacketProcessingXConnection(
unsigned long xconn);

NSK2HDI_STATUS Nsk2hdi_Test_ProcessSinglePacket(
unsigned long xconn,
const NDS_UBYTE *inpkt,
NDS_UBYTE *lowerdestpkt,
NDS_UBYTE *upperdestpkt,
NDS_ULONG *outputsvalid);

typedef struct _NSK2HDI_CM_CHANNEL_GROUP{
    NDS_ULONG   group_id;   /*!< @brief The ID of the CM Channel group */
    NDS_ULONG   count;      /*!< @brief Number of channels in the group supporting the functionality as specified by flags*/
    NDS_ULONG   flags;      /*!< @brief Bitmask of functionality that the channel is required to support. See \ref NSK2HDI_CM_FLAGS*/
} NSK2HDI_CM_CHANNEL_GROUP;

NSK2HDI_STATUS Nsk2hdi_Test_CmChannelTable_SetProfile(
NSK2HDI_HANDLE CmChannelTable_handle,
NDS_ULONG group_num,
NSK2HDI_CM_CHANNEL_GROUP *group);
#endif

#if 1
NSK2HDI_STATUS NSK2HDI_Test_RecPb_GetDefaultSettings(RecPbSettings *pSettings);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_Open(NDS_ULONG xconn,RecPbSettings *pSettings);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_Init(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_Close(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_UnInit(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_StartPb(NDS_ULONG xconn,const NDS_UBYTE *inPacket,NDS_ULONG inSize);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_StopPb(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_StartRec(NDS_ULONG xconn);

#if 0
NSK2HDI_STATUS NSK2HDI_Test_RecPb_StopRec(NDS_ULONG xconn,NDS_UBYTE *outPacket,NDS_ULONG *outSize);
#else
NSK2HDI_STATUS NSK2HDI_Test_RecPb_StopRec(NDS_ULONG xconn,NDS_UBYTE *upPacket,NDS_ULONG *upSize,NDS_UBYTE *lowPacket,NDS_ULONG *lowSize);
#endif

NSK2HDI_STATUS NSK2HDI_Test_RecPb_AddRecPid(NDS_ULONG xconn,NDS_ULONG pid);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_RmoveRecPid(NDS_ULONG xconn,NDS_ULONG pid);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_ConfigCA(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_RecPb_RemoveCA(NDS_ULONG xconn);
#endif

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif


