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
#ifndef NSK2HDI_TEST_MW_H__
#define NSK2HDI_TEST_MW_H__

/*=***********************************
*************************************/
#if 1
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
#endif
#include "bstd.h"
/* #include "bsp_secure.h" */
	
#include "nsk2hdi_usrlib.h"
/*#include "nexus_pid_channel.h"*/
/* #include "highhdi282.h" */


#ifdef __cplusplus
extern "C"
{
#endif

typedef unsigned long  NSK2HDI_TEST_STATUS; 			
#define NSK2HDI_TEST_STATUS_OK					  0x00000000U 
#define NSK2HDI_TEST_STATUS_INVALID_REQUEST  	  0x00000001U 
#define NSK2HDI_TEST_STATUS_FAILED				  0x000000FFU
#define NSK2HDI_TEST_STATUS_OUT_OF_MEMORY			NSK2HDI_TEST_STATUS_FAILED



#define NSK2HDI_TEST_CALL(f) {	 \
	BERR_Code e=(f);                             \
	if (e!=BERR_SUCCESS) {                        \
		BDBG_ERR(("Error 0x%08X in line %d of %s\n", e,__LINE__,__FILE__));	\
		return e;	\
	}	\
}


#define NSK2HDI_TEST_CALL_CHK(f,e) {	 \
	e=(f);                             \
	if (e!=BERR_SUCCESS) {                        \
		BDBG_ERR(("Error 0x%08X in line %d of %s\n", e,__LINE__,__FILE__));	\
		goto NSK2HDI_TEST_DONE_LABEL; \
	}	\
}

#define NSK2HDI_TEST_LOG_RETURN(e) {	\
	BDBG_ERR(("Error 0x%08X in line %d of %s\n", (e),__LINE__,__FILE__));	 \
	return (e);	 \
}

/*#define BDBG_MSG(x) printf x */
#define print_log printf
#define fatal_log printf 

#define NEXUS_TEST_INITAL_PID_VALUE  (0)
#define NSK2HDI_TEST_PID_ENTRY_MAX 16

typedef enum NSK2HDI_TEST_CmChnlIndex
{
	NSK2HDI_TEST_CmChnlIndex_eVideoPrim = 1,
	NSK2HDI_TEST_CmChnlIndex_eDataPrim = 1,
	NSK2HDI_TEST_CmChnlIndex_eVideoSecond = 2 ,	
	NSK2HDI_TEST_CmChnlIndex_eDataSecond = 2,
	NSK2HDI_TEST_CmChnlIndex_eAudioPrim = 3 ,	
	NSK2HDI_TEST_CmChnlIndex_eAudioSecond = 4 ,
	NSK2HDI_TEST_CmChnlIndex_eMax = 5
}NSK2HDI_TEST_CmChnlIndex;

typedef enum NSK2HDI_TEST_PidOwner
{
	NSK2HDI_TEST_PidOwner_eUnused = 0,
	NSK2HDI_TEST_PidOwner_eVideo = 1,
	NSK2HDI_TEST_PidOwner_eAudio = 2 ,	
	NSK2HDI_TEST_PidOwner_eRecord  = 3,
	NSK2HDI_TEST_PidOwner_ePcr = 4 ,	
	NSK2HDI_TEST_PidOwner_eVideoPcr = 5 ,	
	NSK2HDI_TEST_PidOwner_eDescramble = 6,
	NSK2HDI_TEST_PidOwner_eEcm = 7,
	NSK2HDI_TEST_PidOwner_eEmm = 8,
	NSK2HDI_TEST_PidOwner_eMax = 9
}NSK2HDI_TEST_PidOwner;



typedef enum NSK2HDI_TEST_IoType
{
	NSK2HDI_TEST_IoType_eLivePlay,
	NSK2HDI_TEST_IoType_ePbRec,
	NSK2HDI_TEST_IoType_eRecord	
}NSK2HDI_TEST_IoType;


typedef struct NSK2HDI_TEST_PidInfo
{
    unsigned int pid;
    NEXUS_PidChannelHandle hPidCh;
    NSK2HDI_TEST_PidOwner owner;
	bool bDescrambling;	
    NSK2HDI_HANDLE  hCaPidProxy;	/*Just for Broadcom internal test only , not used for NSK Harmonizer test*/
}NSK2HDI_TEST_PidInfo_t;

typedef struct NSK2HDI_TEST_CmChnlInfo
{
	NSK2HDI_HANDLE hCmChnl;	
	void * cookie;
}NSK2HDI_TEST_CmChnlInfo_t;

typedef struct XConnSettings
{
	NSK2HDI_TEST_IoType 		ioChType;
#if 1	
	NDS_USHORT					caAlg;		
	NDS_BYTE					dvbCsaVar;		/*CA value ?*/
	NDS_BYTE					permutation;	
#endif	
} XConnSettings_t;

typedef struct XConnection
{
	XConnSettings_t				settings;
	NSK2HDI_HANDLE				ioChHandle;
	unsigned int 				parseBand;
	NSK2HDI_TEST_PidInfo_t		pidInfo[NSK2HDI_TEST_PID_ENTRY_MAX];
	/*Just for Broadcom internal test only , not used for NSK Harmonizer test*/
	NSK2HDI_TEST_CmChnlInfo_t 	cmChInfo[NSK2HDI_TEST_CmChnlIndex_eMax]; 
} XConnection_t;


unsigned int NSK2HDI_Test_AllocatePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidOwner owner
	);

NSK2HDI_TEST_STATUS NSK2HDI_Test_FreePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidOwner owner
	);

NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_GetDefaultSettings(XConnSettings_t *pSettings);

NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_Open(
	NDS_ULONG *pXconnection,
	XConnSettings_t *pSettings
 );

NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_Close(NDS_ULONG xconnection );

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif


