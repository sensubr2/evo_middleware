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
#ifndef NSK2HDI_TEST_RECORD_H__
#define NSK2HDI_TEST_RECORD_H__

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

typedef enum XConnection_Record_eIO
{
	XConnection_Record_eFile,
	XConnection_Record_eBuffer
}XConnection_Record_eIO;


typedef struct RecordSettings{
	XConnection_Record_eIO	ioFormat;		
	NDS_USHORT		esaSelection; 
	char *playFileName;
	char *recFileName;
	unsigned long recPid;
}RecordSettings;

typedef struct NSK2HDI_TEST_Record
{
	RecordSettings  settings;
#if 0
	NEXUS_PlaypumpHandle playpump;
	BKNI_EventHandle playback_event; 
	NEXUS_RecpumpHandle recordPump;
	BKNI_EventHandle recordEvent; 
#else
#if NEXUS_HAS_PLAYBACK
	NEXUS_FilePlayHandle hPlayFile;
	NEXUS_PlaypumpHandle hPlaypump;
	NEXUS_PlaybackHandle hPlayback;
	NEXUS_FileRecordHandle hRecFile;
	NEXUS_RecpumpHandle hRecpump;
	NEXUS_RecordHandle hRecord;
#endif    
#endif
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
} NSK2HDI_TEST_Record_t;




NSK2HDI_STATUS NSK2HDI_Test_Record_GetDefaultSettings(RecordSettings *pSettings);

NSK2HDI_STATUS NSK2HDI_Test_Record_Open(NDS_ULONG xconn,RecordSettings *pSettings);

NSK2HDI_STATUS NSK2HDI_Test_Record_Init(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_Record_Close(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_Record_UnInit(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_Record_StartPb(NDS_ULONG xconn,const NDS_UBYTE *inPacket,NDS_ULONG inSize);

NSK2HDI_STATUS NSK2HDI_Test_Record_StopPb(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_Record_StartRec(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_Record_StopRec(NDS_ULONG xconn,NDS_UBYTE *outPacket,NDS_ULONG *outSize);

NSK2HDI_STATUS NSK2HDI_Test_Record_AddRecPid(NDS_ULONG xconn,NDS_ULONG pid);

NSK2HDI_STATUS NSK2HDI_Test_Record_RmoveRecPid(NDS_ULONG xconn,NDS_ULONG pid);

NSK2HDI_STATUS NSK2HDI_Test_Record_ConfigCA(NDS_ULONG xconn);

NSK2HDI_STATUS NSK2HDI_Test_Record_RemoveCA(NDS_ULONG xconn);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif



