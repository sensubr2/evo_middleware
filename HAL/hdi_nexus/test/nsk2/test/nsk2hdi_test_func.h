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
#ifndef NSK2HDI_TEST_FUNC_H__
#define NSK2HDI_TEST_FUNC_H__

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
#include "bsp_secure.h"
	
#include "nsk2hdi_usrlib.h"
#include "nsk2hdi_test_mw.h"
/*#include "nexus_pid_channel.h"*/
#include "highhdi282.h"


#ifdef __cplusplus
extern "C"
{
#endif

#if 0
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
/*
#define NSK2HDI_TEST_EMM_eMax 1
#define NSK2HDI_TEST_ECM_eMax 5
#define NSK2HDI_TEST_PCR_eMax 1
*/
#define NSK2HDI_TEST_PID_ENTRY_MAX 16
#endif

#define ACPUWARNING 0xFC04
#define ACPUINTR    0xFC08
#define KTESWITCH0_ADDRESS 0xFC40
#define KTESWITCH1_ADDRESS 0xFC44
#define KTESWITCH2_ADDRESS 0xFC48
#define GENOUT_0_ADDRESS   0xFC50
#define GENOUT_1_ADDRESS   0xFDFC


typedef enum NSK2_KteDestination_e
{
    NSK2_KteDestination_eXpt                = 0,
    NSK2_KteDestination_eSCPU               = 1,
    NSK2_KteDestination_eM2M                = 2,
    NSK2_KteDestination_eJTAGPsw            = 3,
    NSK2_KteDestination_eReserved4          = 4,
    NSK2_KteDestination_eReserved5          = 5,
    NSK2_KteDestination_eReserved6          = 6,
    NSK2_KteDestination_eReserved7          = 7
}NSK2_KteDestination_e;

typedef enum NSK2_ConCur_e
{
    NSK2_ConCur_e00               = 0,
    NSK2_ConCur_e01               = 1,
    NSK2_ConCur_e10               = 2,
    NSK2_ConCur_e11               = 3
}NSK2_ConCur_e;


typedef struct NSK2_KTESwitches_s
{
    unsigned int Switch[3];
}NSK2_KTESwitches_t;

typedef struct NSK2_GenOut0_s
{
    NSK2_KteDestination_e eKteDestination;
    NSK2_ConCur_e eNSK2ConCur;
    bool CPNotRequired;
    bool OTPProgrammingPasswordAccepted;

}NSK2_GenOut0_t;

typedef struct NSK2_InjectCW_s
{
    unsigned int NSK2_InjectCW_CAKeyData[4];
    unsigned int NSK2_InjectCW_CPDKeyData[4];
    unsigned int NSK2_InjectCW_CPSM2MKeyData[4];

}NSK2_InjectCW_t;	

typedef struct CompareMem_CmdArgs_s
{
    /* InPut parameters */
    unsigned int Address;
    unsigned int Length;
    unsigned int Data[100];

}CompareMem_CmdArgs_t;

typedef struct CompareKTvalid_CmdArgs_s
{
    /* InPut parameters */
    unsigned short EntryType;
    unsigned short KTvalid;

}CompareKTvalid_CmdArgs_t;

typedef struct CompareKTE_CmdArgs_s
{
    /* InPut parameters */
    unsigned int KTESwitch[3];

}CompareKTE_CmdArgs_t;

typedef struct CompareGenOut_CmdArgs_s
{
    /* InPut parameters */
    unsigned int GenOut[2];

}CompareGenOut_CmdArgs_t;

#if 0
typedef enum NSK2HDI_TEST_CmChnlIndex
{
	NSK2HDI_TEST_CmChnlIndex_eVideoPrim = 1,
	NSK2HDI_TEST_CmChnlIndex_eDataPrim = 1,
	NSK2HDI_TEST_CmChnlIndex_eVideoSecond = 2 ,	
	NSK2HDI_TEST_CmChnlIndex_eDataSecond = 2,
	NSK2HDI_TEST_CmChnlIndex_eAudioPrim = 3 ,	
	NSK2HDI_TEST_CmChnlIndex_eAudioSecond = 4 ,
	NSK2HDI_TEST_CmChnlIndex_eMax = 5,
}NSK2HDI_TEST_CmChnlIndex;

typedef enum NSK2HDI_TEST_PidUsage
{
	NSK2HDI_TEST_PidUsage_eUnused = 0,
	NSK2HDI_TEST_PidUsage_eVideo = 1,
	NSK2HDI_TEST_PidUsage_eAudio = 2 ,	
	NSK2HDI_TEST_PidUsage_eData  = 3,
	NSK2HDI_TEST_PidUsage_ePcr = 4 ,	
	NSK2HDI_TEST_PidUsage_eVideoPcr = 5 ,	
	NSK2HDI_TEST_PidUsage_eUnknown = 6,
	NSK2HDI_TEST_PidUsage_eMax = 7,
}NSK2HDI_TEST_PidUsage;



typedef enum NSK2HDI_TEST_IoType
{
	NSK2HDI_TEST_IoType_eLivePlay,
	NSK2HDI_TEST_IoType_ePbRec,
	NSK2HDI_TEST_IoType_eRecord	
}NSK2HDI_TEST_IoType;
#endif

typedef struct NSK2HDI_TEST_FuncTable                                                                                 
{                                                                                                                     
    NDS_ULONG   version;                                                                                              
    /* SoC device functions*/                                                                                         
    NSK2HDI_CaSoCGroupDevice_Open                                   *SoC_Open; /*!< @brief TBD*/                      
    NSK2HDI_CaSoCGroupDevice_Close                                  *SoC_Close;/*!< @brief TBD*/                      
    NSK2HDI_CaSoCGroupDevice_EnumerateChildren                      *SoC_EnumerateChildren;/*!< @brief TBD*/          
    NSK2HDI_CaSoCGroupDevice_RegisterEnumerationChangeCB            *SoC_RegisterEnumerationChangeCB;/*!< @brief TBD*/
    /* end of SoC device functions*/                                                                                 
                                                                                                                     
    /* CMChannel device functions*/                                                                                  
    NSK2HDI_CmChannelDevice_Open                                   *CmC_Open;/*!< @brief TBD*/                       
    NSK2HDI_CmChannelDevice_Close                                  *CmC_Close;/*!< @brief TBD*/                      
    NSK2HDI_CmChannelDevice_Configure                              *CmC_Configure;/*!< @brief TBD*/                  
    NSK2HDI_CmChannelDevice_WriteTransportKey                      *CmC_WriteTransportKey;/*!< @brief TBD*/          
    NSK2HDI_CmChannelDevice_InvalidateKeys                         *CmC_InvalidateKeys;/*!< @brief TBD*/             
	NSK2HDI_CmChannelDevice_GetCookie								*CmC_GetCookie;
    /* end of CMChannel device functions*/                                                                           
                                                                                                                     
    /* CMTable device functions*/                                                                                    
    NSK2HDI_CmChannelTableDevice_Open                              *CmT_Open;/*!< @brief TBD*/                       
    NSK2HDI_CmChannelTableDevice_Close                             *CmT_Close;/*!< @brief TBD*/                      
    NSK2HDI_CmChannelTableDevice_EnumerateChildren                 *CmT_EnumerateChildren;/*!< @brief TBD*/          
                                                                                                                     
    /* end of CMTable device functions*/                                                                             

    /* CMGroup device functions*/                                                                                    
    NSK2HDI_CmChannelGroupDevice_Open                              *CmG_Open;/*!< @brief TBD*/                       
    NSK2HDI_CmChannelGroupDevice_Close                             *CmG_Close;/*!< @brief TBD*/                      
    NSK2HDI_CmChannelGroupDevice_GetProperties                     *CmG_GetProperies;/*!< @brief TBD*/               
                                                                                                                     
    /* end of CMGroup device functions*/                                                                             

	
    /* CAProxy device functions*/                                                                                    
    NSK2HDI_CaPIDProxy_Open                                        *CaPP_Open;/*!< @brief TBD*/                      
    NSK2HDI_CaPIDProxy_Close                                       *CaPP_Close;/*!< @brief TBD*/                     
    NSK2HDI_CaPIDProxy_SetPrimaryStreamPID						   *CaPP_SetPrimaryStreamPID;/*!< @brief TBD*/          
    NSK2HDI_CaPIDProxy_SetPrimaryStreamCmChannel				   *CaPP_SetPrimaryStreamCmChannel;/*!< @brief TBD*/          
    NSK2HDI_CaPIDProxy_RemovePrimaryStreamCmChannel                *CaPP_RemovePrimaryStream;/*!< @brief TBD*/       
    NSK2HDI_CaPIDProxy_SetSecondaryStream                          *CaPP_SetSecondaryStream;/*!< @brief TBD*/        
    NSK2HDI_CaPIDProxy_RemoveSecondaryStream                       *CaPP_RemoveSecondaryStream;/*!< @brief TBD*/     
                                                                                                                     
                                                                                                                     
                                                                                                                     
    /* NSK device functions*/                                                                                        
    NSK2HDI_NskDevice_Open                                          *Nsk_Open;/*!< @brief TBD*/                       
    NSK2HDI_NskDevice_Close                                         *Nsk_Close;/*!< @brief TBD*/                      
    NSK2HDI_NskDevice_Read8                                         *Nsk_Read8;/*!< @brief TBD*/                      
    NSK2HDI_NskDevice_Write8                                        *Nsk_Write8;/*!< @brief TBD*/                     
    NSK2HDI_NskDevice_Read32                                        *Nsk_Read32;/*!< @brief TBD*/                     
    NSK2HDI_NskDevice_Write32                                       *Nsk_Write32;/*!< @brief TBD*/                    
    NSK2HDI_NskDevice_ExecuteCmd                                    *Nsk_ExecuteCmd;/*!< @brief TBD*/                 
    NSK2HDI_NskDevice_RegisterEventCB                               *Nsk_RegisterEventCB;/*!< @brief TBD*/            
    NSK2HDI_NskDevice_AcknowledgeKte                                *Nsk_AcknowledgeKte;/*!< @brief TBD*/             
    NSK2HDI_NskDevice_BasicInitializationComplete                   *Nsk_BasicInitializationComplete;/*!< @brief TBD*/
    /* end of NSK device functions*/                                                                                 
                                                                                                                     
    /* M2M device functions*/                                                                                        
    /* end of M2M device functions*/                                                                                 
                                                                                                                     
    /* OTP device functions*/                                                                                        
    NSK2HDI_OtpDevice_Open                                          *Otp_Open;/*!< @brief TBD*/                       
    NSK2HDI_OtpDevice_Close                                         *Otp_Close;/*!< @brief TBD*/                      
    NSK2HDI_OtpDevice_GetProperties                                 *Otp_GetProperties;/*!< @brief TBD*/              
    /* end of OTP device functions*/                                                                                  
                                                                                                                      
}NSK2HDI_TEST_FuncTable;                                                                                              


#define NSK2HDI_TEST_MAX_KEYSLOT_TYPE 5 

typedef struct NSK2HDI_TEST_Device
{
	NEXUS_ModuleHandle Nsk2Hdi_handle;
	NSK2HDI_HANDLE	CaSoCGroup_handle;
	NSK2HDI_HANDLE	Nsk_handle;
	NSK2HDI_HANDLE	CmChannelTable_handle;
	unsigned long CmChGroupNum;
	NSK2HDI_CHILD_DEVICE CmChGroup[NSK2HDI_TEST_MAX_KEYSLOT_TYPE];
	NSK2HDI_HANDLE	CmChGroup_handle[NSK2HDI_TEST_MAX_KEYSLOT_TYPE];
	NSK2HDI_HANDLE	M2mChannelTable_handle;
	NSK2HDI_HANDLE	M2mChGroup_handle;
	NSK2HDI_FTABLE vTable;
} NSK2HDI_TEST_Device_t;

#if 0
typedef struct NSK2HDI_TEST_PidInfo
{
    unsigned int pid;
    NEXUS_PidChannelHandle hPidCh;
    NSK2HDI_TEST_PidUsage pidUsage;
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


NSK2HDI_TEST_STATUS Nsk2hdi_AddPid(NDS_ULONG xconn,NDS_ULONG pid,bool bDescrambler,NDS_ULONG *pidChannelNum);

NSK2HDI_TEST_STATUS Nsk2hdi_RemovePid(NDS_ULONG xconn,NDS_ULONG pid,bool bDescrambler );

unsigned int NSK2HDI_Test_AllocatePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidUsage pidUsage,
	bool bDescrambler
	);

NSK2HDI_TEST_STATUS NSK2HDI_Test_FreePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidUsage pidUsage,
	bool bDescrambler
	);	
#endif

NSK2HDI_TEST_STATUS NSK2HDI_Test_CreateFuncTable(NSK2HDI_VTABLE *vtable);


NSK2HDI_TEST_STATUS  NSK2HDI_Test_Nsk2_Close(NSK2HDI_TEST_Device_t *inHandle);

NSK2HDI_TEST_STATUS  NSK2HDI_Test_Nsk2_Open(NSK2HDI_TEST_Device_t *inHandle , const char *nskImageFile);

NSK2HDI_TEST_STATUS  NSK2HDI_Test_CmTable_Open(NSK2HDI_TEST_Device_t *inHandle);


NSK2HDI_TEST_STATUS	NSK2HDI_Test_CmTable_Close(NSK2HDI_TEST_Device_t *inHandle);

NSK2HDI_TEST_STATUS  NSK2HDI_Test_M2mTable_Open(NSK2HDI_TEST_Device_t *inHandle);

NSK2HDI_TEST_STATUS  NSK2HDI_Test_M2mTable_Close(NSK2HDI_TEST_Device_t *inHandle);

#if 0
NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_GetDefaultSettings(XConnSettings_t *pSettings);


NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_Open(
	NDS_ULONG *pXconnection,
	XConnSettings_t *pSettings
 );

NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_Close(NDS_ULONG xconnection );
#endif

NSK2HDI_TEST_STATUS NSK2HDI_Test_LoadCW(
	NDS_ULONG 			xconn,
	NSK2HDI_HANDLE  	Nsk_handle,
	NSK2HDI_HANDLE  	CmChannel_handle, 
    NDS_UBYTE          	scb_in, 
    NDS_UBYTE          	scb_out, 
    NDS_UBYTE			cwSize,
    const NDS_UBYTE		*pCW );

void write_reg(unsigned long reg,unsigned long data);
unsigned long read_reg(unsigned long reg);
void CompareKTE(CompareKTE_CmdArgs_t *pCompareKTE_CmdArgs);
void CompareGenOut(CompareGenOut_CmdArgs_t *pCompareGenOut_CmdArgs);
void WriteSFR  (
	unsigned long Addr, 
	unsigned long Data);
void Compare(
	unsigned int Addr, 
	unsigned int reserved0, 
	unsigned int reserved1, 
	unsigned int mask, 
	unsigned golden);
void Load_NSK2_Code(
const char *fn, 
unsigned int Address
);
void CompareIRQ(void);
void CompareKTEKey(unsigned int KTEKeyWrdIndex);
void NSK2_InjectCW (NSK2_InjectCW_t *pNSK2_InjectCW );
void NSK2_SetKTESwitches(NSK2_KTESwitches_t *pNSK2KTESwitches);
int NSK2Test_NskInit(NSK2HDI_HANDLE  Nsk_handle, const char * nskImageFile);
void NSK2_SetGenOut(NSK2_GenOut0_t *pNSK2GenOut0);
void NSK2_SetKteDest(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif


