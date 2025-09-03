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
 * $brcm_Workfile: $
 * $brcm_Revision: $
 * $brcm_Date:  $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log:  $
 * 
 *
 **************************************************************************/

#include "nsk2hdi.h" 
#include "nsk2hdi_bl.h" 
#include "nsk2hdi_usrlib.h"
#include "nsk2hdi_usrlib_priv.h"
#include "bstd.h"
#include "bdbg.h"
#include "nexus_nsk2hdi.h"
#include "nexus_nsk2hdi_init.h"
#include "nexus_security_init.h"
#include "bkni.h"
#include "nexus_platform_features.h"
#include "nexus_memory.h"
#include "nsk2mw.h"


BDBG_MODULE(nsk2hdi);

#define NSK2HDI_P_CMChannel_GroupID_InitalValue (0)

#if 0
#if 0
#define DES_ECB_CLR_CLR     0x13
#define DES_CBC_SCTE52_IV2  0x14
#define DES_CBC_SCTE52_IV1  0x15
#define DES_CBC_CLR_CLR     0x19
#define TDES_ECB_CLR_CLR    0x25
#define TDES_CBC_SCTE52_IV2 0x26
#define TDES_CBC_SCTE52_IV1 0x27
#define TDES_CBC_CLR_CLR    0x2B
#define AES_ECB_CLR_CLR     0x36
#define AES_CTR             0x40
#define AES_CBC_CTS_IV2     0x37
#define AES_CBC_CTS_CLR     0x39
#define AES_CBC_SCTE52_IV2  0x3A
#define AES_CBC_SCTE52_CLR  0x3C
#define AES_CBC_CLR_CLR     0x3F
#define RC4_64              0x50
#else
#define DES_ECB_CLR_CLR     1
#define DES_CBC_SCTE52_IV1  2
#define DES_CBC_SCTE52_IV2  3
#define DES_CBC_CLR_CLR     4
#define TDES_ECB_CLR_CLR    5
#define TDES_CBC_SCTE52_IV1 6
#define TDES_CBC_SCTE52_IV2 7
#define TDES_CBC_CLR_CLR    8
#define AES_ECB_CLR_CLR     9
#define AES_CBC_CTS_IV1     10
#define AES_CBC_CTS_CLR     11
#define AES_CBC_SCTE52_IV1  12
#define AES_CBC_SCTE52_CLR  13
#define AES_CBC_CLR_CLR     14
#define RC4_64              15
#define AES_CTR             16

#endif

const unsigned char Nsk2hdi_P_M2mSupportedAlg[]= {
	DES_ECB_CLR_CLR 	,
/*		
	DES_CBC_SCTE52_IV2	,
	DES_CBC_SCTE52_IV1	,
*/	
	DES_CBC_CLR_CLR 	,
	TDES_ECB_CLR_CLR	,
/*	
	TDES_CBC_SCTE52_IV2 ,
	TDES_CBC_SCTE52_IV1 ,
*/	
	TDES_CBC_CLR_CLR	,
	AES_ECB_CLR_CLR 	,
	AES_CTR 			,
	AES_CBC_CTS_IV1 	, 
	AES_CBC_CTS_CLR 	,
	AES_CBC_SCTE52_IV1	, 
	AES_CBC_SCTE52_CLR	,
	AES_CBC_CLR_CLR 	,
	RC4_64
	
};

/*According to Broadcom NDS NSK 2.0 Integration Security Specification V6.00 7.15 table (P57)*/
const unsigned char Nsk2hdi_P_LdaSupportedAlg[]= {
	/*	
	NSK2HDI_SPROFILE_DVB_CSA2            ,
	NSK2HDI_SPROFILE_DVB_CSA_CONFORMANCE ,
	NSK2HDI_SPROFILE_DVB_CSA3            ,
	*/	
	NSK2HDI_SPROFILE_CPCM_LSA_MDI_CBC    ,
/*	
	NSK2HDI_SPROFILE_CPCM_LSA_MDI_RCBC   ,
*/	
	NSK2HDI_SPROFILE_CPCM_LSA_MDD_CBC    ,
/*	
	NSK2HDI_SPROFILE_CPCM_LSA_MDD_RCBC   ,
*/	
	/*	
	NSK2HDI_SPROFILE_SYNAMEDIA_AES       ,
	*/	
	NSK2HDI_SPROFILE_AES_ECB_CLEARTAIL   ,
	NSK2HDI_SPROFILE_CIPLUS_AES          ,
	NSK2HDI_SPROFILE_SCTE41_DES          ,
/*	
	NSK2HDI_SPROFILE_SCTE52_DES          ,
	NSK2HDI_SPROFILE_TDES_ECB_CLEARTAIL  ,
	*/	
};

const unsigned char Nsk2hdi_P_EsaSupportedAlg[]= {
	NSK2HDI_SPROFILE_DVB_CSA2            ,
	NSK2HDI_SPROFILE_DVB_CSA_CONFORMANCE ,
	NSK2HDI_SPROFILE_DVB_CSA3			 ,
	NSK2HDI_SPROFILE_CPCM_LSA_MDI_CBC    ,
/*	
	NSK2HDI_SPROFILE_CPCM_LSA_MDI_RCBC   ,
	NSK2HDI_SPROFILE_CPCM_LSA_MDD_CBC    ,
	NSK2HDI_SPROFILE_CPCM_LSA_MDD_RCBC   ,
	*/	
	NSK2HDI_SPROFILE_SYNAMEDIA_AES		 ,
	NSK2HDI_SPROFILE_AES_ECB_CLEARTAIL   ,
	NSK2HDI_SPROFILE_CIPLUS_AES          ,
	NSK2HDI_SPROFILE_SCTE41_DES          ,
	NSK2HDI_SPROFILE_SCTE52_DES          ,
	NSK2HDI_SPROFILE_TDES_ECB_CLEARTAIL  
};



const unsigned char Nsk2hdi_P_LsaSupportedAlg[]= {
	/*	
	NSK2HDI_SPROFILE_DVB_CSA2			 ,
	NSK2HDI_SPROFILE_DVB_CSA_CONFORMANCE ,
	NSK2HDI_SPROFILE_DVB_CSA3			 ,
	*/	
	NSK2HDI_SPROFILE_CPCM_LSA_MDI_CBC	 ,
/*	
	NSK2HDI_SPROFILE_CPCM_LSA_MDI_RCBC	 ,
*/	
	NSK2HDI_SPROFILE_CPCM_LSA_MDD_CBC	 ,
/*	
	NSK2HDI_SPROFILE_CPCM_LSA_MDD_RCBC	 ,
*/	
	/*	
	NSK2HDI_SPROFILE_SYNAMEDIA_AES		 ,
	*/	
	NSK2HDI_SPROFILE_AES_ECB_CLEARTAIL	 ,
	NSK2HDI_SPROFILE_CIPLUS_AES 		 ,
	NSK2HDI_SPROFILE_SCTE41_DES 		 ,
	/*	
	NSK2HDI_SPROFILE_SCTE52_DES 		 ,
	NSK2HDI_SPROFILE_TDES_ECB_CLEARTAIL  ,
	*/	
};


#define NSK2HDI_P_M2MChannelGroupDevice_DESC_TOTAL_LENGTH (2+4+ NSK2HDI_M2MCHANNEL_USER_CONTEXT_SIZE+7*sizeof(Nsk2hdi_P_M2mSupportedAlg) )
#define NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE1_TOTAL_LENGTH  (2+36+ NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH+6*(sizeof(Nsk2hdi_P_LsaSupportedAlg)-1+sizeof(Nsk2hdi_P_LdaSupportedAlg)-1+sizeof(Nsk2hdi_P_EsaSupportedAlg)-1))
#define NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE4_TOTAL_LENGTH  (2+36+ NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH+6*(sizeof(Nsk2hdi_P_LsaSupportedAlg)+sizeof(Nsk2hdi_P_LdaSupportedAlg)+sizeof(Nsk2hdi_P_EsaSupportedAlg)))
#define NSK2HDI_P_M2M_KEYSLOT_NUMBER	(256/6)
#endif


#define NSK2HDI_P_BL_DESC_TOTAL_LENGTH ( 2 + 4 * 4 + 3 + 3 )
#define NSK2HDI_P_DMA_DESC_TOTAL_LENGTH ( 2 + 4 * 5 )


typedef struct NSK2HDI_keySlotInfo{
	bool bNsk2Support;
	unsigned int number;
	NSK2HDI_DEVICE_ID cmChannelGroupID;	
}NSK2HDI_keySlotInfo;


typedef struct NSK2HDI_dmaDeviceInfo{
	NEXUS_DmaHandle	hDma;
	NSK2HDI_DEVICE_ID dmaDeviceID;	
}NSK2HDI_dmaDeviceInfo;


struct {
	NEXUS_ModuleHandle nsk2hdiModule; 
	NSK2HDI_keySlotInfo keySlot[NEXUS_SECURITY_MAX_KEYSLOT_TYPES];	
	NSK2HDI_dmaDeviceInfo dmaDevice[NEXUS_NUM_DMA_CHANNELS];	 
	NSK2HDI_DEVICE_ID nextDeviceId;	
	NSK2HDI_HANDLE	  registration;
	Nsk2hal_NskDevice_t  *nskHandle;
	unsigned int  		blHashAlg;
	bool				bHashFirstOp;
	NEXUS_NskHashHandle hHash;
} g_nsk2hdiLib;

unsigned long NSK2HDI_P_ChangeEndian(unsigned long x)
{
	unsigned long tmp;

	tmp = (((x & 0x000000ff) << 24) |
			(((x & 0x0000ff00) >> 8)  << 16) |
			(((x & 0x00ff0000) >> 16) <<  8) | 
			(((x & 0xff000000) >> 24)));
	return tmp;
}

static void NSK2HAL_NskDevice_CbRountine(NSK2HDI_HANDLE   Nsk_handle,int data);

bool NSK2HDI_P_KeySlot_NskSupport(unsigned int keyslot){
	if ( keyslot == 1 || keyslot == 4 ) 
		return true;
	else
		return false;
}

NSK2HDI_STATUS NSK2HDI_CaMasterDevice_Init (void)
{
	unsigned int i;
	NSK2HDI_VTABLE vtable;
	NSK2HDI_VFUNCTION_ITEM vFunList[NSK2HDI_eINDEX_FUNC_MAX];
	unsigned int numKeySlots[NEXUS_SECURITY_MAX_KEYSLOT_TYPES];

	NEXUS_NskGetKeySlotInfo( numKeySlots);

	for ( i = 0 ; i < NEXUS_SECURITY_MAX_KEYSLOT_TYPES ; i++ ) {
		g_nsk2hdiLib.keySlot[i].number = numKeySlots[i];
		g_nsk2hdiLib.keySlot[i].bNsk2Support =  NSK2HDI_P_KeySlot_NskSupport(i) ;  
		g_nsk2hdiLib.keySlot[i].cmChannelGroupID =  NSK2HDI_P_CMChannel_GroupID_InitalValue;
	}

	vtable.version = NSK2HDI_DRIVER_VERSION ;
	vtable.num_vfunctions = NSK2HDI_eINDEX_FUNC_MAX;

	vtable.vfunction = vFunList;

	for ( i = 0 ; i < NSK2HDI_eINDEX_FUNC_MAX ; i++ ){
		switch (i)	{
			case NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_OPEN :
				vFunList[i].id = NSK2HDI_CASOCGROUPDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *)&Nsk2hdi_CaSoCGroupDevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_CLOSE :
				vFunList[i].id = NSK2HDI_CASOCGROUPDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaSoCGroupDevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_ENUMERATECHILDREN:	
				vFunList[i].id = NSK2HDI_CASOCGROUPDEVICE_ENUMERATECHILDREN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaSoCGroupDevice_EnumerateChildren;
				break;

			case NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_REGISTERENUMERATIONCHANGECB:		  
				vFunList[i].id = NSK2HDI_CASOCGROUPDEVICE_REGISTERENUMERATIONCHANGECB_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaSoCGroupDevice_RegisterEnumerationChangeCB;
				break;
				
			case NSK2HDI_eINDEX_FUNC_OTPDEVICE_OPEN:									  
				vFunList[i].id = NSK2HDI_OTPDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_OtpDevice_Open;
				break;
				
			case NSK2HDI_eINDEX_FUNC_OTPDEVICE_CLOSE:									  
				vFunList[i].id = NSK2HDI_OTPDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_OtpDevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_OTPDEVICE_GETPROPERTIES:							  
				vFunList[i].id = NSK2HDI_OTPDEVICE_GETPROPERTIES_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_OtpDevice_GetProperties ;
				break;

			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_OPEN:									  
				vFunList[i].id = NSK2HDI_NSKDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_Open;
				break;
				
			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_CLOSE:									
				vFunList[i].id = NSK2HDI_NSKDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_Close;
				break;
				
			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_READ8:									  
				vFunList[i].id = NSK2HDI_NSKDEVICE_READ8_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_Read8;
				break;
				
			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_WRITE8:									  
				vFunList[i].id = NSK2HDI_NSKDEVICE_WRITE8_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_Write8;
				break;

			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_READ32:									  
				vFunList[i].id = NSK2HDI_NSKDEVICE_READ32_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_Read32;
				break;
				
			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_WRITE32: 								  
				vFunList[i].id = NSK2HDI_NSKDEVICE_WRITE32_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_Write32;
				break;

			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_EXECUTECMD:								  
				vFunList[i].id = NSK2HDI_NSKDEVICE_EXECUTECMD_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_ExecuteCmd;
				break;

			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_REGISTEREVENTCB: 						  
				vFunList[i].id = NSK2HDI_NSKDEVICE_REGISTEREVENTCB_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_RegisterEventCB;
				break;

			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_ACKNOWLEDGEKTE:							  
				vFunList[i].id = NSK2HDI_NSKDEVICE_ACKNOWLEDGEKTE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_AcknowledgeKte;
				break;

			case NSK2HDI_eINDEX_FUNC_NSKDEVICE_BASICINITIALIZATIONCOMPLETE: 			  
				vFunList[i].id = NSK2HDI_NSKDEVICE_BASICINITIALIZATIONCOMPLETE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_NskDevice_BasicInitializationComplete;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_OPEN: 						  
				vFunList[i].id = NSK2HDI_CMCHANNELTABLEDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelTableDevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_CLOSE:						  
				vFunList[i].id = NSK2HDI_CMCHANNELTABLEDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelTableDevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_ENUMERATECHILDREN:   
				vFunList[i].id = NSK2HDI_CMCHANNELTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelTableDevice_EnumerateChildren;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_OPEN: 						  
				vFunList[i].id = NSK2HDI_CMCHANNELGROUPDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelGroupDevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_CLOSE:						  
				vFunList[i].id = NSK2HDI_CMCHANNELGROUPDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelGroupDevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_GETPROPERTIES:				  
				vFunList[i].id = NSK2HDI_CMCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelGroupDevice_GetProperties;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_OPEN:								  
				vFunList[i].id = NSK2HDI_CMCHANNELDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelDevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_CLOSE: 							  
	 			vFunList[i].id = NSK2HDI_CMCHANNELDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelDevice_Close; 
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_CONFIGURE: 						  
				vFunList[i].id = NSK2HDI_CMCHANNELDEVICE_CONFIGURE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelDevice_Configure;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_WRITETRANSPORTKEY: 				  
				vFunList[i].id = NSK2HDI_CMCHANNELDEVICE_WRITETRANSPORTKEY_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelDevice_WriteTransportKey;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_INVALIDATEKEYS:					  
				vFunList[i].id = NSK2HDI_CMCHANNELDEVICE_INVALIDATEKEYS_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelDevice_InvalidateKeys;
				break;

			case NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_GETCOOKIE:
				vFunList[i].id = NSK2HDI_CMCHANNELDEVICE_GETCOOKIE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CmChannelDevice_GetCookie;
				break;

			case NSK2HDI_eINDEX_FUNC_CAPIDPROXY_OPEN:									  
				vFunList[i].id = NSK2HDI_CAPIDPROXY_OPEN_FUNC_ID ;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaPIDProxy_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_CAPIDPROXY_CLOSE:									  
				vFunList[i].id = NSK2HDI_CAPIDPROXY_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaPIDProxy_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETPRIMARYSTREAMPID:					  
				vFunList[i].id = NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMPID_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaPIDProxy_SetPrimaryStreamPID ;
				break;

			case NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETPRIMARYSTREAMCMCHANNEL:				  
				vFunList[i].id = NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMCMCHANNEL_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaPIDProxy_SetPrimaryStreamCmChannel;
				break;

			case NSK2HDI_eINDEX_FUNC_CAPIDPROXY_REMOVEPRIMARYSTREAMCMCHANNEL:			  
				vFunList[i].id = NSK2HDI_CAPIDPROXY_REMOVEPRIMARYSTREAMCMCHANNEL_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaPIDProxy_RemovePrimaryStream;
				break;

			case NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETSECONDARYSTREAM: 					  
	 			vFunList[i].id = NSK2HDI_CAPIDPROXY_SETSECONDARYSTREAM_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaPIDProxy_SetSecondaryStream;
				break;

			case NSK2HDI_eINDEX_FUNC_CAPIDPROXY_REMOVESECONDARYSTREAM:					  
				vFunList[i].id = NSK2HDI_CAPIDPROXY_REMOVESECONDARYSTREAM_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_CaPIDProxy_RemoveSecondaryStream;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MTABLEDEVICE_OPEN:					  
				vFunList[i].id = NSK2HDI_M2MTABLEDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MTableDevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MTABLEDEVICE_CLOSE:					  
				vFunList[i].id = NSK2HDI_M2MTABLEDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MTableDevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MTABLEDEVICE_ENUMERATECHILDREN:					  
				vFunList[i].id = NSK2HDI_M2MTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MTableDevice_EnumerateChildren;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELGROUPDEVICE_OPEN:					  
				vFunList[i].id = NSK2HDI_M2MCHANNELGROUPDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelGroupDevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELGROUPDEVICE_CLOSE:					  
				vFunList[i].id = NSK2HDI_M2MCHANNELGROUPDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelGroupDevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELGROUPDEVICE_GETPROPERTIES:					  
				vFunList[i].id = NSK2HDI_M2MCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelGroupDevice_GetProperties;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_OPEN :					  
				vFunList[i].id = NSK2HDI_M2MCHANNELDEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelDevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_CLOSE :					  
				vFunList[i].id = NSK2HDI_M2MCHANNELDEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelDevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_CONFIGURE :					  
				vFunList[i].id = NSK2HDI_M2MCHANNELDEVICE_CONFIGURE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelDevice_Configure;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_WRITETM2MKEY :					  
				vFunList[i].id = NSK2HDI_M2MCHANNELDEVICE_WRITETM2MKEY_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelDevice_WriteM2MKey;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_NSKWRITETM2MKEY :					  
				vFunList[i].id = NSK2HDI_M2MCHANNELDEVICE_NSKWRITETM2MKEY_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelDevice_NSKWriteM2MKey;
				break;

			case NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_GETCOOKIE :					  
				vFunList[i].id = NSK2HDI_M2MCHANNELDEVICE_GETCOOKIE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_M2MChannelDevice_GetCookie;
				break;

			case NSK2HDI_eINDEX_FUNC_DMADEVICE_OPEN:					  
				vFunList[i].id = NSK2HDI_DMADEVICE_OPEN_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_DMADevice_Open;
				break;

			case NSK2HDI_eINDEX_FUNC_DMADEVICE_CLOSE:					  
				vFunList[i].id = NSK2HDI_DMADEVICE_CLOSE_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_DMADevice_Close;
				break;

			case NSK2HDI_eINDEX_FUNC_DMADEVICE_GETPROPERTIES:					  
				vFunList[i].id = NSK2HDI_DMADEVICE_GETPROPERTIES_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_DMADevice_GetProperties;
				break;

			case NSK2HDI_eINDEX_FUNC_DMADEVICE_WRITEDATA:					  
				vFunList[i].id = NSK2HDI_DMADEVICE_WRITEDATA_FUNC_ID;
				vFunList[i].func = (NSK2HDI_VFUNCTION *) &Nsk2hdi_DMADevice_WriteData;
				break;


			default:	/*Should not reach */
				BDBG_ERR(("At line %d of %s Funtion ID = %d is not defined \n",__LINE__,__FILE__,i));
				return NSK2HDI_STATUS_FAILED;

		}
	}

#if 0 /*def NSK2_STANDALONE_TEST*/
	BDBG_ERR(("At line %d of %s CFLAG ( NSK2_STANDALONE_TEST ) is turned on !\n ",__LINE__,__FILE__));
	NSK2HDI_P_CALL(NSK2HDI_Test_CreateFuncTable(&vtable));
	 g_nsk2hdiLib.nextDeviceId = 0 ;
	 g_nsk2hdiLib.registration = NULL ;
#else

	NSK2HDI_P_CALL(NSK2HDI_CaMasterDevice_RegisterRootDevice(NSK2HDI_CA_SOC_DEVICE_TYPE,
															&vtable,
															&g_nsk2hdiLib.nextDeviceId,
															&g_nsk2hdiLib.registration)); 

#endif

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_CaMasterDevice_UnInit (void)
{
	NSK2HDI_P_CALL(NSK2HDI_CaMasterDevice_UnregisterRootDevice(g_nsk2hdiLib.registration));
	
	return NSK2HDI_STATUS_OK;
}

/**
* @addtogroup NSK2HDI_CA_DEVICES CA Devices
* @{
*/


/** @addtogroup NSK2HDI_CA_SoC CA SoC Group Device
*@{
*/

/*===========================================================================*/
/** @brief Creates an instance of the CA SoC Group device and returns its handle to the caller.

@param[in] CaSoCGroup_ID - the ID of the CA SoC Group device to open as provided during the SoC device registration.
@param[out] CaSoCGroup_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaSoCGroupDevice_Open (
NSK2HDI_DEVICE_ID      CaSoCGroup_ID, 
NSK2HDI_HANDLE        *CaSoCGroup_handle)
{

	NSK2HDI_STATUS errCode = NSK2HDI_STATUS_OK;
	CaSoCGroup_Handle_t  *caSocGroupHandle ; 

	/* Alloc memory from the system heap */
	if ((caSocGroupHandle = (CaSoCGroup_Handle_t *) BKNI_Malloc( sizeof( CaSoCGroup_Handle_t))) == NULL) {
		/* wrap initially detected error code */
		errCode = BERR_TRACE(NSK2HDI_STATUS_OUT_OF_MEMORY);
		goto NSK2HDI_P_DONE_LABEL;
	}

	BKNI_Memset(caSocGroupHandle, 0, sizeof( CaSoCGroup_Handle_t ));
	caSocGroupHandle->deviceID = CaSoCGroup_ID;

	*CaSoCGroup_handle = (NSK2HDI_HANDLE)caSocGroupHandle; 

NSK2HDI_P_DONE_LABEL:
	return errCode;
}
	


/*===========================================================================*/
/** @brief Destroys the specified instance of the CA SoC Group device.
Releases all the resources used by this device instance.

@param[in] CaSoCGroup_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CaSoCGroupDevice_Close ( NSK2HDI_HANDLE CaSoCGroup_handle)
{

	CaSoCGroup_Handle_t  *inHandle = CaSoCGroup_handle;
	CaSoCGroup_handle = NULL;
	
	BKNI_Free(inHandle);

	return NSK2HDI_STATUS_OK;
}



/*===========================================================================*/
/** @brief Enumerates CA SoC Group device children. Retrieves number of children and associated info for each child.
If child_device_num is zero, the function is used to retrieve the number of children only and the child_device parameter is ignored.

@param[in] CaSoCGroup_handle - a handle to the opened CA SoC Group device.
@param[in, out] child_device_num - the number of elements in the child_device array allocated by the caller as an input,the actual number of the CA SoC Group child devices as an output
@param[out] child_device - array that receives the child info for the CA SoC Group child devices.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaSoCGroupDevice_EnumerateChildren( NSK2HDI_HANDLE     CaSoCGroup_handle, 
                                                                    NDS_ULONG              *child_device_num, 
                                                                    NSK2HDI_CHILD_DEVICE   *child_device)
{
	BSTD_UNUSED(CaSoCGroup_handle);

	if ( *child_device_num == 0 ) {
		/*Caller only need know how many child devices available */
		*child_device_num = 4;
		return NSK2HDI_STATUS_OK;
	}
	
	if ( *child_device_num < 4 || child_device == NULL )
		return NSK2HDI_STATUS_INVALID_REQUEST ; 	

	child_device->device_id = g_nsk2hdiLib.nextDeviceId ;
	child_device->device_type = NSK2HDI_OTP_DEVICE_TYPE;
	g_nsk2hdiLib.nextDeviceId++;

	(child_device + 1 )->device_id = g_nsk2hdiLib.nextDeviceId ;
	(child_device + 1 )->device_type = NSK2HDI_NSK_DEVICE_TYPE;
	g_nsk2hdiLib.nextDeviceId++;

	(child_device + 2 )->device_id = g_nsk2hdiLib.nextDeviceId ;
	(child_device + 2 )->device_type = NSK2HDI_CMCHANNEL_TABLE_DEVICE_TYPE;
	g_nsk2hdiLib.nextDeviceId++;

	(child_device + 3 )->device_id = g_nsk2hdiLib.nextDeviceId ;
	(child_device + 3 )->device_type = NSK2HDI_M2MTABLE_DEVICE_TYPE;
	g_nsk2hdiLib.nextDeviceId++;

	*child_device_num = 4;	
			
	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Registers the callback function for CA SoC Group device configuration changes.
This method can be called once during the device instance life cycle.

@param[in] CaSoCGroup_handle - a handle to the opened CA SoC Group device.
@param[out] cb_routine - pointer to the #HDINSK2_ENUMERATION_CHANGE_CB_FN function.
@param[out] cookie -  a pointer that will be returned to the caller when the cb_routine is called.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaSoCGroupDevice_RegisterEnumerationChangeCB ( NSK2HDI_HANDLE             CaSoCGroup_handle, 
                                                                            HDINSK2_ENUMERATION_CHANGE_CB_FN 	cb_routine, 
                                                                            void	                            *cookie)
{
	CaSoCGroup_Handle_t  *inHandle = CaSoCGroup_handle;

	inHandle->cbRoutine = cb_routine;
	inHandle->cbParam = cookie;

	return NSK2HDI_STATUS_OK;
}

/** @}
* End of NSK2HDI_CA_SoC group belonging
*/


/** @addtogroup NSK2HDI_OTP OTP Device
*@{
*/


/*===========================================================================*/
/** @brief Creates an instance of the OTP device and returns its handle to the caller.

@param[in] Otp_ID - the ID of the OTP device to open as returned by #NSK2HDI_CaSoCGroupDevice_EnumerateChildren function.
@param[out] Otp_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_OtpDevice_Open (NSK2HDI_DEVICE_ID     Otp_ID, 
                                                NSK2HDI_HANDLE	    *Otp_handle)
{
	BSTD_UNUSED(Otp_ID);

#if 1
	BSTD_UNUSED(Otp_handle);
#else
	*Otp_handle = FAKE_HANDLE ;
#endif
	
	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Destroys the specified instance of the OTP device.
Releases all the resources used by this device instance.

@param[in] Otp_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_OtpDevice_Close (NSK2HDI_HANDLE Otp_handle)
{
	Otp_handle = NULL ;

	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Retrieves the Properties of the OTP device.
If desc_size is zero, the function is used to retrieve the size of the buffer to be allocated for the properties, only and the desc parameter is ignored.

@param[in] Otp_handle - a handle to the opened OTP device.
@param[in] request_id - the ID of the properties retrieval request.See \ref NSK2HDI_OTP_GET_PROPERTIES_REQUEST for possible values.
@param[in, out] desc_size - size of the buffer allocated by the caller for the device properties.
@param[out] desc - pointer to the buffer receiving the descriptors with device properties. See \ref NSK2HDI_OTP_DESCRIPTOR_TAGS

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_OtpDevice_GetProperties( NSK2HDI_HANDLE  Otp_handle, 
                                                        NDS_ULONG        request_id, 
                                                        NDS_ULONG        *desc_size, 
                                                        NDS_UBYTE	     *desc)
{
	BSTD_UNUSED(Otp_handle);	/*Ignore Otp_handle since there is one OTP device for each chip */

	if ( request_id != NSK2HDI_OTP_READ_ALL_DESCRIPTORS_REQUEST )
		return NSK2HDI_STATUS_INVALID_REQUEST ;

	NSK2HDI_ERROR_CODE(NEXUS_NskOtpDevice_GetProperties(g_nsk2hdiLib.nskHandle->hNexusNskDevice, 
														request_id,
														*desc_size,
														desc_size,
														desc));
}

/** @}
* End of NSK2HDI_OTP group belonging
*/


/** @addtogroup NSK2HDI_MEM2MEM MEM2MEM Device
*@{
*/

/** @}
* End of NSK2HDI_MEM2MEM group belonging
*/

/** @addtogroup NSK2HDI_CM Content Module Devices
*@{
*/

/** @addtogroup NSK2HDI_CMCHANNELTABLE CmChannel Table Device
*@{
*/

/*===========================================================================*/
/** @brief Creates an instance of the CmChannel Table device and returns its handle to the caller.

@param[in] CmChannelTable_ID - the ID of theCmChannel Table device to open as returned by #NSK2HDI_CaSoCGroupDevice_EnumerateChildren function.
@param[out] CmChannelTable_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelTableDevice_Open (  NSK2HDI_DEVICE_ID        CmChannelTable_ID, 
                                                            NSK2HDI_HANDLE	        *CmChannelTable_handle)
{
	CmChannelTable_Handle_t  *cmChannelTableHandle; 

	/* Alloc memory from the system heap */
	if ((cmChannelTableHandle = (CmChannelTable_Handle_t *) BKNI_Malloc( sizeof( CmChannelTable_Handle_t)))	== NULL) {
		/* wrap initially detected error code */
		return BERR_TRACE(NSK2HDI_STATUS_FAILED);
	}

	BKNI_Memset(cmChannelTableHandle, 0, sizeof( CmChannelTable_Handle_t ));
	cmChannelTableHandle->deviceID = CmChannelTable_ID;

	*CmChannelTable_handle = (NSK2HDI_HANDLE)cmChannelTableHandle; 

	return NSK2HDI_STATUS_OK;
}

/*===========================================================================*/
/** @brief Destroys the specified instance of the CmChannel Table device.
Releases all the resources used by this device instance.

@param[in] CmChannelTable_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelTableDevice_Close ( NSK2HDI_HANDLE CmChannelTable_handle)
{
	BKNI_Free(CmChannelTable_handle);

	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Enumerates CmChannel Table device children. Retrieves number of children and associated info for each child.
If child_device_num is zero, the function is used to retrieve the number of children only and the child_device parameter is ignored.

@param[in] CmChannelTable_handle - a handle to the opened CmChannel Table device.
@param[in, out] child_device_num - the number of elements in the child_device array allocated by the caller as an input, the actual number of the CmChannel Table child devices as an output.
@param[out] child_device - array that receives the child info for the CmChannel Table child devices.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/

NSK2HDI_STATUS Nsk2hdi_CmChannelTableDevice_EnumerateChildren( NSK2HDI_HANDLE     CmChannelTable_handle, 
                                                                        NDS_ULONG              *child_device_num, 
                                                                        NSK2HDI_CHILD_DEVICE   *child_device)
{
	NSK2HDI_CHILD_DEVICE *pDevice;
	static NDS_ULONG deviceNum;
	unsigned int i;

	
	BSTD_UNUSED(CmChannelTable_handle);

	BDBG_MSG(("child_device_num = %d\n",*child_device_num));


	if ( *child_device_num == 0 )
	{
		deviceNum = 0 ;
		for ( i = 0 ; i < NEXUS_SECURITY_MAX_KEYSLOT_TYPES ; i++ ) {
			if ( g_nsk2hdiLib.keySlot[i].bNsk2Support ) 
				deviceNum++;
		}	

		BDBG_MSG(("deviceNum = %d\n",deviceNum));
		*child_device_num = deviceNum;
		return NSK2HDI_STATUS_OK;
	}

	if ( *child_device_num < deviceNum || child_device == NULL )
		return NSK2HDI_STATUS_INVALID_REQUEST;


	pDevice = child_device ;
	deviceNum = 0 ;
	for ( i = 0 ; i < NEXUS_SECURITY_MAX_KEYSLOT_TYPES ; i++ ) {
		if ( g_nsk2hdiLib.keySlot[i].bNsk2Support ) {
			if ( deviceNum >= *child_device_num ) 
				break;
			
			(pDevice + deviceNum )->device_id = g_nsk2hdiLib.nextDeviceId ;
			(pDevice + deviceNum )->device_type = NSK2HDI_CMCHANNEL_GROUP_DEVICE_TYPE;
			g_nsk2hdiLib.keySlot[i].cmChannelGroupID = g_nsk2hdiLib.nextDeviceId ;
			g_nsk2hdiLib.nextDeviceId++;
			deviceNum++;
		}		
	}	
				
	*child_device_num = deviceNum;
		
	return NSK2HDI_STATUS_OK;
}



/** @}
* End of NSK2HDI_NSK2HDI_CMCHANNELTABLE group belonging
*/
/** @addtogroup NSK2HDI_CMCHANNELGROUP CmChannel Group Device
*@{

*/



/*===========================================================================*/
/** @brief Creates an instance of the CmChannel Group device and returns its handle to the caller.

@param[in] CmChannelGroup_ID - the ID of the CmChannel Group device to open as returned by #NSK2HDI_CmChannelTableDevice_EnumerateChildren function.
@param[out] CmChannelGroup_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelGroupDevice_Open (  NSK2HDI_DEVICE_ID        CmChannelGroup_ID, 
                                                            NSK2HDI_HANDLE	         *CmChannelGroup_handle)
{
	CmChannelGroup_Handle_t  *CmChannelGroupHandle ; 

	/* Alloc memory from the system heap */
	if ((CmChannelGroupHandle = (CmChannelGroup_Handle_t *) BKNI_Malloc( sizeof( CmChannelGroup_Handle_t)))	== NULL) {
		/* wrap initially detected error code */
		return BERR_TRACE(NSK2HDI_STATUS_FAILED);
	}

	BKNI_Memset(CmChannelGroupHandle, 0, sizeof( CmChannelGroup_Handle_t ));
	CmChannelGroupHandle->deviceID = CmChannelGroup_ID;

	*CmChannelGroup_handle = (NSK2HDI_HANDLE)CmChannelGroupHandle; 

	return NSK2HDI_STATUS_OK;
}

/*===========================================================================*/
/** @brief Destroys the specified instance of the CmChannel Group device.
Releases all the resources used by this device instance.

@param[in] CmChannelGroup_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelGroupDevice_Close ( NSK2HDI_HANDLE CmChannelGroup_handle)
{
	BKNI_Free(CmChannelGroup_handle);

	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Retrieves the Properties of the CmChannel Group device.
If desc_size is zero, the function is used to retrieve the size of the buffer to be allocated for the properties, only and the desc parameter is ignored.

@param[in] CmChannelGroup_handle - a handle to the opened CmChannel Group device.
@param[in] request_id - the ID of the properties retrieval request.See \ref NSK2HDI_CMCHANNELGROUP_REQUEST_IDS for possible values.
@param[in, out] desc_size - size of the buffer allocated by the caller for the device properties as an input, actual size of the device properties returned by the device as an output.
@param[out] desc - pointer to the buffer receiving the device properties.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/

unsigned int Nsk2hdi_P_CmChannelGroupDevice_GetKeySlotType(CmChannelGroup_Handle_t  *CmChannelGroupHandle )
{
	unsigned int i;

	for ( i = 0 ; i < NEXUS_SECURITY_MAX_KEYSLOT_TYPES ; i++)
		if( g_nsk2hdiLib.keySlot[i].bNsk2Support && 
			(g_nsk2hdiLib.keySlot[i].cmChannelGroupID == CmChannelGroupHandle->deviceID) )
			break;

	return i ;
	}	

#if 0
NSK2HDI_STATUS Nsk2hdi_P_KeySlotType1_GetProperties(NDS_ULONG *desc_size,NDS_UBYTE *desc)
{
	unsigned int i,length ;

	if ( *desc_size == 0 ) {
		*desc_size = NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE1_TOTAL_LENGTH ; 	
		return NSK2HDI_STATUS_OK;
	}	

	if ( *desc_size < NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE1_TOTAL_LENGTH )
		return NSK2HDI_STATUS_INVALID_REQUEST;

	length = 0;

	*(desc + length)  = NSK2HDI_CMCHANNELGROUP_CAPABILITY_DESC_TAG ; /*tag*/
	*(desc + length + 1) =  36 + NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH ; /* length */
	/*NDS need report the key slot number in big-Endian*/
	*((unsigned int *)(desc + length + 2 )) =  NSK2HDI_P_ChangeEndian(g_nsk2hdiLib.keySlot[1].number) ; /*M2M keyslot number */
	/*Todo : how to fill switch map */
	*((unsigned int *)(desc + length + 6 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 10 )) = 0xFFFFFFFF ;
	*((unsigned int *)(desc + length + 14 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 18 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 22 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 26 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 30 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 34 )) = 0xFFFFFFFF ; 
	length += 2 + 36 ;
		
	/*USER_CONTEXT */
	/*	
	for ( i = 0 ; i < NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH ; i++)
			*(desc + length + i ) =  0 ;
	*/
	memset( desc + length , 0, NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH);
	memcpy( desc + length ,"CM_1KEY",sizeof("CM_1KEY"));
	length += NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH ;

	for ( i = 0 ; i < sizeof(Nsk2hdi_P_LsaSupportedAlg); i++ ) {
		/*Keyslot type 1 does not support CI+ */
		if ( Nsk2hdi_P_LsaSupportedAlg[i] == NSK2HDI_SPROFILE_CIPLUS_AES )
			continue;
		
		*(desc + length)  = NSK2HDI_CMCHANNELGROUP_ALGORITHM_RECORD_DESC_TAG ; /*tag*/
		*(desc + length + 1) =	4 ; /* length */
		*(desc + length + 2 )=	NSK2HDI_CMCHANNEL_LSA_ALGORITHM_TYPE;
		*(desc + length + 3 )=	Nsk2hdi_P_LsaSupportedAlg[i]; /*Algorithm */
		*(desc + length + 4 )=  NSK2HDI_CMCHANNEL_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_EVEN_PARITY |     
								NSK2HDI_CMCHANNEL_EVEN_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_PARITY |      
								NSK2HDI_CMCHANNEL_ODD_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_EVEN_PARITY | 
								NSK2HDI_CMCHANNEL_ODD_EVEN_CLEAR_PARITY;
		*(desc + length + 5 )=  NSK2HDI_CMCHANNEL_NSK_CAPABILITY_FLAG ; 
		
		length += 6;
	}	

	for ( i = 0 ; i < sizeof(Nsk2hdi_P_EsaSupportedAlg); i++ ) {
		/*Keyslot type 1 does not support CI+ */
		if ( Nsk2hdi_P_EsaSupportedAlg[i] == NSK2HDI_SPROFILE_CIPLUS_AES )
			continue;

		*(desc + length)  = NSK2HDI_CMCHANNELGROUP_ALGORITHM_RECORD_DESC_TAG ; /*tag*/
		*(desc + length + 1) =	4 ; /* length */
		*(desc + length + 2 )=	NSK2HDI_CMCHANNEL_ESA_ALGORITHM_TYPE;
		*(desc + length + 3 )=	Nsk2hdi_P_EsaSupportedAlg[i]; /*Algorithm */
		*(desc + length + 4 )=  NSK2HDI_CMCHANNEL_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_EVEN_PARITY |     
								NSK2HDI_CMCHANNEL_EVEN_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_PARITY |      
								NSK2HDI_CMCHANNEL_ODD_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_EVEN_PARITY | 
								NSK2HDI_CMCHANNEL_ODD_EVEN_CLEAR_PARITY;
		*(desc + length + 5 )= 	NSK2HDI_CMCHANNEL_NSK_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV1_CONFIGURE_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV2_CONFIGURE_CAPABILITY_FLAG ; 
		
		length += 6;
	}

	for ( i = 0 ; i < sizeof(Nsk2hdi_P_LdaSupportedAlg); i++ ) {
		/*Keyslot type 1 does not support CI+ */
		if ( Nsk2hdi_P_LdaSupportedAlg[i] == NSK2HDI_SPROFILE_CIPLUS_AES )
			continue;
		
		*(desc + length)  = NSK2HDI_CMCHANNELGROUP_ALGORITHM_RECORD_DESC_TAG ; /*tag*/
		*(desc + length + 1) =	4 ; /* length */
		*(desc + length + 2 )=	NSK2HDI_CMCHANNEL_LDA_ALGORITHM_TYPE;
		*(desc + length + 3 )=	Nsk2hdi_P_LdaSupportedAlg[i]; /*Algorithm */
		*(desc + length + 4 )=  NSK2HDI_CMCHANNEL_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_EVEN_PARITY |     
								NSK2HDI_CMCHANNEL_EVEN_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_PARITY |      
								NSK2HDI_CMCHANNEL_ODD_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_EVEN_PARITY | 
								NSK2HDI_CMCHANNEL_ODD_EVEN_CLEAR_PARITY;
		*(desc + length + 5 )=  NSK2HDI_CMCHANNEL_NSK_CAPABILITY_FLAG  ; 
		
		length += 6;
	}


	*desc_size = NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE1_TOTAL_LENGTH ;

	return NSK2HDI_STATUS_OK;
	
}


NSK2HDI_STATUS Nsk2hdi_P_KeySlotType4_GetProperties(NDS_ULONG *desc_size,NDS_UBYTE *desc)
{
	unsigned int i,length;

	if ( *desc_size == 0 ) {
		*desc_size = NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE4_TOTAL_LENGTH ; 	
		return NSK2HDI_STATUS_OK;
	}	

	if ( *desc_size < NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE4_TOTAL_LENGTH )
		return NSK2HDI_STATUS_INVALID_REQUEST;

	length = 0;

	*(desc + length)  = NSK2HDI_CMCHANNELGROUP_CAPABILITY_DESC_TAG ; /*tag*/
	*(desc + length + 1) =  36 + NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH ; /* length */
	/*NDS need report the key slot number in big-Endian*/
	*((unsigned int *)(desc + length + 2 )) =  NSK2HDI_P_ChangeEndian(g_nsk2hdiLib.keySlot[4].number) ; /*M2M keyslot number */
	/*Todo : how to fill switch map */
	*((unsigned int *)(desc + length + 6 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 10 )) = 0xFFFFFFFF ;
	*((unsigned int *)(desc + length + 14 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 18 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 22 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 26 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 30 )) = 0xFFFFFFFF ; 
	*((unsigned int *)(desc + length + 34 )) = 0xFFFFFFFF ; 
	length += 2 + 36  ;
		
	/*USER_CONTEXT */
	/*	
	for ( i = 0 ; i < NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH ; i++)
		*(desc + length + 38 + i ) =  0 ;
	*/
	memset( desc + length , 0, NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH);
	memcpy( desc + length ,"CM_3KEY",sizeof("CM_3KEY"));
	length += NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH ;

	for ( i = 0 ; i < sizeof(Nsk2hdi_P_LsaSupportedAlg); i++ ) {
		*(desc + length)  = NSK2HDI_CMCHANNELGROUP_ALGORITHM_RECORD_DESC_TAG ; /*tag*/
		*(desc + length + 1) =	4 ; /* length */
		*(desc + length + 2 )=	NSK2HDI_CMCHANNEL_LSA_ALGORITHM_TYPE;
		*(desc + length + 3 )=	Nsk2hdi_P_LsaSupportedAlg[i]; /*Algorithm */
		*(desc + length + 4 )=  NSK2HDI_CMCHANNEL_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_EVEN_PARITY |     
								NSK2HDI_CMCHANNEL_EVEN_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_PARITY |      
								NSK2HDI_CMCHANNEL_ODD_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_EVEN_PARITY | 
								NSK2HDI_CMCHANNEL_ODD_EVEN_CLEAR_PARITY;
		*(desc + length + 5 )=  NSK2HDI_CMCHANNEL_NSK_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV1_CONFIGURE_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV2_CONFIGURE_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV_WRITEKEY_CAPABILITY_FLAG ; 
		
		length += 6;
	}

	for ( i = 0 ; i < sizeof(Nsk2hdi_P_EsaSupportedAlg); i++ ) {
		*(desc + length)  = NSK2HDI_CMCHANNELGROUP_ALGORITHM_RECORD_DESC_TAG ; /*tag*/
		*(desc + length + 1) =	4 ; /* length */
		*(desc + length + 2 )=	NSK2HDI_CMCHANNEL_ESA_ALGORITHM_TYPE;
		*(desc + length + 3 )=	Nsk2hdi_P_EsaSupportedAlg[i]; /*Algorithm */
		*(desc + length + 4 )=  NSK2HDI_CMCHANNEL_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_EVEN_PARITY |     
								NSK2HDI_CMCHANNEL_EVEN_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_PARITY |      
								NSK2HDI_CMCHANNEL_ODD_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_EVEN_PARITY | 
								NSK2HDI_CMCHANNEL_ODD_EVEN_CLEAR_PARITY;
		*(desc + length + 5 )=  NSK2HDI_CMCHANNEL_NSK_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV1_CONFIGURE_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV2_CONFIGURE_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV_WRITEKEY_CAPABILITY_FLAG ; 
		
		length += 6;
	}

	for ( i = 0 ; i < sizeof(Nsk2hdi_P_LdaSupportedAlg); i++ ) {
		*(desc + length)  = NSK2HDI_CMCHANNELGROUP_ALGORITHM_RECORD_DESC_TAG ; /*tag*/
		*(desc + length + 1) =	4 ; /* length */
		*(desc + length + 2 )=	NSK2HDI_CMCHANNEL_LDA_ALGORITHM_TYPE;
		*(desc + length + 3 )=	Nsk2hdi_P_LdaSupportedAlg[i]; /*Algorithm */
		*(desc + length + 4 )=  NSK2HDI_CMCHANNEL_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_EVEN_PARITY |     
								NSK2HDI_CMCHANNEL_EVEN_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_PARITY |      
								NSK2HDI_CMCHANNEL_ODD_CLEAR_PARITY |
								NSK2HDI_CMCHANNEL_ODD_EVEN_PARITY | 
								NSK2HDI_CMCHANNEL_ODD_EVEN_CLEAR_PARITY;
		*(desc + length + 5 )=  NSK2HDI_CMCHANNEL_NSK_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV1_CONFIGURE_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV2_CONFIGURE_CAPABILITY_FLAG |
								NSK2HDI_CMCHANNEL_IV_WRITEKEY_CAPABILITY_FLAG ; 
		
		length += 6;
	}


	*desc_size = NSK2HDI_P_CmChannelGroupDevice_DESC_KEYSLOT_TYPE4_TOTAL_LENGTH ;

	return NSK2HDI_STATUS_OK;
	
}

NSK2HDI_STATUS Nsk2hdi_CmChannelGroupDevice_GetProperties(   NSK2HDI_HANDLE CmChannelGroup_handle, 
                                                                    NDS_ULONG        request_id, 
                                                                    NDS_ULONG        *desc_size, 
                                                                    NDS_UBYTE	     *desc)
{
	unsigned int keySlotType ;

	if ( request_id != NSK2HDI_CMCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST ) 
		return NSK2HDI_STATUS_INVALID_REQUEST;

	keySlotType = Nsk2hdi_P_CmChannelGroupDevice_GetKeySlotType((CmChannelGroup_Handle_t *)CmChannelGroup_handle);

	switch (keySlotType ){
		case 1:
			return  Nsk2hdi_P_KeySlotType1_GetProperties(desc_size,desc); 
			
		case 4:
			return  Nsk2hdi_P_KeySlotType4_GetProperties(desc_size,desc); 

		default :
			BDBG_ERR(("The CmChannel Group Property of keySlotType = %d is not defined by NSK !\n ",keySlotType));
			return NSK2HDI_STATUS_INVALID_REQUEST;			
	}		
}
#else
NSK2HDI_STATUS Nsk2hdi_CmChannelGroupDevice_GetProperties(   NSK2HDI_HANDLE CmChannelGroup_handle, 
                                                                    NDS_ULONG        request_id, 
                                                                    NDS_ULONG        *desc_size, 
                                                                    NDS_UBYTE	     *desc)
{
	unsigned int keySlotType ;
	NEXUS_Error ret;
	unsigned long temp=0;

	if ( request_id != NSK2HDI_CMCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST ) 
		return NSK2HDI_STATUS_INVALID_REQUEST;

	keySlotType = Nsk2hdi_P_CmChannelGroupDevice_GetKeySlotType((CmChannelGroup_Handle_t *)CmChannelGroup_handle);

	ret = NEXUS_CmChannelGroupDevice_GetProperties(keySlotType,request_id, *desc_size,desc_size,desc);
	if (ret != NEXUS_SUCCESS)
		NSK2HDI_ERROR_CODE(ret);
	
	if ( *desc_size == 0 || desc== NULL )
		return NSK2HDI_STATUS_OK;
	
	switch (keySlotType ){
		case 1:
#if 0
			*((unsigned int *)(desc + 2 )) =  NSK2HDI_P_ChangeEndian(g_nsk2hdiLib.keySlot[1].number) ; 
#else
			temp = 	NSK2HDI_P_ChangeEndian(g_nsk2hdiLib.keySlot[1].number);
			BKNI_Memcpy( (desc + 2 ), &temp, 4);
#endif    
			break;
			
		case 4:
#if 0

			*((unsigned int *)(desc + 2 )) =  NSK2HDI_P_ChangeEndian(g_nsk2hdiLib.keySlot[4].number) ; 
#else
			temp = NSK2HDI_P_ChangeEndian(g_nsk2hdiLib.keySlot[4].number);			
            BKNI_Memcpy( (desc + 2 ), &temp, 4);
#endif
			break;

		default :
			BDBG_ERR(("The CmChannel Group Property of keySlotType = %d is not defined by NSK !\n ",keySlotType));
			return NSK2HDI_STATUS_INVALID_REQUEST;			
	}		

	return NSK2HDI_STATUS_OK;
}
#endif

/** @}
* End of NSK2HDI_CMCHANNELGROUP group belonging
*/

/** @addtogroup NSK2HDI_CMCHANNEL CmChannel Device
*@{
*/

/*===========================================================================*/
/** @brief Creates an instance of the CmChannel device and returns its handle to the caller.

@param[in] CmChannelGroup_ID - the ID of the CmChannelGroup device where the requested channel belongs to
@param[out] CmChannel_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/

NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_P_GetKeySlotType(NSK2HDI_DEVICE_ID	CmChannelGroup_ID , unsigned int *keySlotType )
{
	unsigned int i;
	
	for ( i = 0 ; i < NEXUS_SECURITY_MAX_KEYSLOT_TYPES ; i++ ) 
		if ( g_nsk2hdiLib.keySlot[i].bNsk2Support && 
			CmChannelGroup_ID == g_nsk2hdiLib.keySlot[i].cmChannelGroupID ) 
				break;

	if ( i == NEXUS_SECURITY_MAX_KEYSLOT_TYPES ) 
		return NSK2HDI_STATUS_INVALID_REQUEST;

	*keySlotType = i ;

	return NSK2HDI_STATUS_OK;
}


NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_Open ( NSK2HDI_DEVICE_ID	CmChannelGroup_ID, 
                                                    NSK2HDI_HANDLE	*CmChannel_handle)
{
	unsigned int keySlotType;
	NSK2HDI_STATUS ret;
	NEXUS_NskCmChannelHandle cmChannelHandle;

	ret = Nsk2hdi_CmChannelDevice_P_GetKeySlotType(CmChannelGroup_ID, &keySlotType);
	if(ret != NSK2HDI_STATUS_OK)
		return ret ; 
	
	if((cmChannelHandle = NEXUS_NskCmChannelDevice_Open( g_nsk2hdiLib.nskHandle->hNexusNskDevice ,keySlotType)) == NULL)
		return NSK2HDI_STATUS_FAILED;

	*CmChannel_handle = (NSK2HDI_HANDLE)cmChannelHandle;

	return NSK2HDI_STATUS_OK;
}



/*===========================================================================*/
/** @brief Destroys the specified instance of the CmChannel device.
Releases all the resources used by this device instance.

@param[in] CmChannel_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_Close( NSK2HDI_HANDLE CmChannel_handle)
{
	NEXUS_NskCmChannelDevice_Close((NEXUS_NskCmChannelHandle)CmChannel_handle);

	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Configures the CmChannel device.

@param[in] CmChannel_handle - a handle to the opened CmChannel device.
@param[in] lda_desc_size - size of the lda descriptors buffer.
@param[in] lda_desc - buffer containing the descriptors configuring the local descrambler. See \ref NSK2HDI_CMCHANNEL_DESC for possible descriptors
@param[in] esa_desc_size - size of the esa descriptors buffer.
@param[in] esa_desc - buffer containing the descriptors configuring the esa descrambler. See \ref NSK2HDI_CMCHANNEL_DESC for possible descriptors
@param[in] lsa_desc_size - size of the lsa descriptors buffer.
@param[in] lsa_desc - buffer containing the descriptors configuring the local scrambler descriptors. See \ref NSK2HDI_CMCHANNEL_DESC for possible descriptors

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_Configure(NSK2HDI_HANDLE   CmChannel_handle, 
                                                        NDS_ULONG         lda_desc_size, 
                                                        const NDS_UBYTE   *lda_desc,
                                                        NDS_ULONG         esa_desc_size, 
                                                        const NDS_UBYTE   *esa_desc,
                                                        NDS_ULONG         lsa_desc_size, 
                                                        const NDS_UBYTE   *lsa_desc)
{
	NSK2HDI_ERROR_CODE(NEXUS_NskCmChannelDevice_Configure((NEXUS_NskCmChannelHandle)CmChannel_handle,
											lda_desc_size,
											lda_desc,
											esa_desc_size,
											esa_desc,
											lsa_desc_size,
											lsa_desc));
}



/*===========================================================================*/
/** @brief Request the NSK device to copy the keys and the control switches from the NSK KTE to the NSK chip key table.

@param[in] CmChannel_handle - a handle to the opened CmChannel device.
@param[in] scb_in_out_size - the number of the entries in the scb_in and scb_out arrays. Each pair of the entries (scb_in[i], scb_out[i]) specifies the parity conversion between the incoming and outgoing packets.
@param[in] scb_in - array where each NDS_UBYTE entry signals input packet parity for which the key shall be written. 
                    Each entry in array can be set to #NSK2HDI_CMCHANNEL_CLEAR_PARITY, #NSK2HDI_CMCHANNEL_ODD_PARITY or NSK2HDI_CMCHANNEL_EVEN_PARITY.
@param[in] scb_out - array where each NDS_UBYTE entry signals the output packet parity for the corresponding input parity signaled by scb_in array.
                    Each entry in array can be set to #NSK2HDI_CMCHANNEL_CLEAR_PARITY, #NSK2HDI_CMCHANNEL_ODD_PARITY or NSK2HDI_CMCHANNEL_EVEN_PARITY.
@param[in] lda_desc_size - size of the lda descriptors buffer.
@param[in] lda_desc - buffer containing the descriptors configuring the IVs for local descrambler. See \ref NSK2HDI_CMCHANNEL_DESC for possible descriptors
@param[in] esa_desc_size - size of the esa descriptors buffer.
@param[in] esa_desc - buffer containing the descriptors configuring the IVs for the esa descrambler. See \ref NSK2HDI_CMCHANNEL_DESC for possible descriptors
@param[in] lsa_desc_size - size of the lsa descriptors buffer.
@param[in] lsa_desc - buffer containing the descriptors configuring the the IVs for local scrambler descriptors. See \ref NSK2HDI_CMCHANNEL_DESC for possible descriptors

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_WriteTransportKey(
																NSK2HDI_HANDLE		   CmChannel_handle,
																NDS_ULONG			   scb_in_out_size,
																NDS_UBYTE			   *scb_in,
																NDS_UBYTE			   *scb_out,																
																NDS_ULONG			   lda_desc_size,
																const NDS_UBYTE 	   *lda_desc,
																NDS_ULONG			   esa_desc_size,
																const NDS_UBYTE 	   *esa_desc,
																NDS_ULONG			   lsa_desc_size,
																const NDS_UBYTE 	   *lsa_desc)

{
	NSK2HDI_ERROR_CODE(NEXUS_NskCmChannelDevice_WriteTransportKey((NEXUS_NskCmChannelHandle)CmChannel_handle,	
															scb_in_out_size,
															(const NDS_UBYTE *)scb_in,
															(const NDS_UBYTE *)scb_out,																
															lda_desc_size,
															lda_desc,
															esa_desc_size,
															esa_desc,
															lsa_desc_size,
															lsa_desc));
}	


/*===========================================================================*/
/** @brief Disables scrambling and descrambling for the selected CmChannel

@param[in] CmChannel_handle - a handle to the opened CmChannel device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_InvalidateKeys(NSK2HDI_HANDLE CmChannel_handle)
{
	NSK2HDI_ERROR_CODE(NEXUS_NskCmChannelDevice_InvalidateKeys((NEXUS_NskCmChannelHandle)CmChannel_handle));	
}

/*===========================================================================*/
/** @brief Retrieves the cookie associated with CmChannel device.

@param[in] CmChannel_handle - a handle to the opened CmChannel device.
@param[out] cookie - pointer to the variable receiving the device cookie.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_GetCookie(NSK2HDI_HANDLE	        CmChannel_handle,
                                                        void 		            **cookie)
{
	*cookie = (void *)CmChannel_handle;

	return NSK2HDI_STATUS_OK; 
}


/** @}
* End of NSK2HDI_CMCHANNEL group belonging
*/
/** @addtogroup NSK2HDI_CAPIDPROXY CaPIDProxy Device
*@{

*===========================================================================*
** @brief Creates an instance of the CaPIDProxy device and returns its handle to the caller.

@param[in] xconn - the associated x_connection.
@param[out] CaPIDProxy_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/


NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_Open (NDS_ULONG	xconn, NSK2HDI_HANDLE  *CaPIDProxy_handle)
{
	CaPIDProxy_XConn_t *caPIDProxyXConnHandle ; 
	
	BDBG_MSG(("@@@@@ Xconnection is %x\n", xconn));
	/* Alloc memory from the system heap */
	if ((caPIDProxyXConnHandle = (CaPIDProxy_XConn_t *) BKNI_Malloc( sizeof( CaPIDProxy_XConn_t)))== NULL) {
		/* wrap initially detected error code */
		return BERR_TRACE(NSK2HDI_STATUS_FAILED);
	}

	BKNI_Memset(caPIDProxyXConnHandle, 0, sizeof( CaPIDProxy_XConn_t ));
	caPIDProxyXConnHandle->xconnection = xconn;

	if ((caPIDProxyXConnHandle->hCaPIDProxy = NEXUS_NskCaPIDProxy_Open()) == NULL ){
		BKNI_Free(caPIDProxyXConnHandle);
		return BERR_TRACE(NSK2HDI_STATUS_FAILED);
	}

	*CaPIDProxy_handle = (NSK2HDI_HANDLE)caPIDProxyXConnHandle; 
	
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_Close (NSK2HDI_HANDLE CaPIDProxy_handle)
{
	CaPIDProxy_XConn_t  *inHandle = (CaPIDProxy_XConn_t *)CaPIDProxy_handle;

	NEXUS_NskCaPIDProxy_Close( inHandle->hCaPIDProxy);

	BKNI_Free(CaPIDProxy_handle);

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_SetPrimaryStreamPID(  NSK2HDI_HANDLE  CaPIDProxy_handle, 
                                                                NDS_ULONG       es_pid)
{
	CaPIDProxy_XConn_t  *inHandle = (CaPIDProxy_XConn_t *)CaPIDProxy_handle;

	inHandle->primaryPid = es_pid;
	
	Nsk2mw_AddPid(inHandle->xconnection,es_pid,NSK2MW_PidType_eDescramble,&(inHandle->pidChannelNum));

	NSK2HDI_ERROR_CODE(NEXUS_NskCaPIDProxy_SetPrimaryStreamPID(inHandle->hCaPIDProxy, es_pid,inHandle->pidChannelNum ));
}

/*===========================================================================*/
/** @brief Sets the CmChannel associated with primary elementary stream for the CaPIDProxy device.

@param[in] CaPIDProxy_handle - a handle to the opened CaPIDProxy device.
@param[in] CmChannel_cookie - a cookie associated with theCmChannel device to be used with the primary stream.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_SetPrimaryStreamCmChannel(NSK2HDI_HANDLE  CaPIDProxy_handle, 
                                                                    void            *CmChannel_cookie) 
{
	CaPIDProxy_XConn_t  *inHandle = (CaPIDProxy_XConn_t *)CaPIDProxy_handle;

	NSK2HDI_ERROR_CODE(NEXUS_NskCaPIDProxy_SetPrimaryStreamCmChannel(inHandle->hCaPIDProxy,
																	(NEXUS_NskCmChannelHandle)CmChannel_cookie));
}

NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_RemovePrimaryStream(NSK2HDI_HANDLE  CaPIDProxy_handle)
{
	CaPIDProxy_XConn_t  *inHandle = (CaPIDProxy_XConn_t *)CaPIDProxy_handle;


	Nsk2mw_RemovePid(inHandle->xconnection,inHandle->primaryPid,NSK2MW_PidType_eDescramble);
	inHandle->primaryPid = 0;

	NSK2HDI_ERROR_CODE(NEXUS_NskCaPIDProxy_RemovePrimaryStream(inHandle->hCaPIDProxy));	
}

/*===========================================================================*/
/** @brief Configures secondary elementary stream from the CaPIDProxy device.

@param[in] CaPIDProxy_handle - a handle to the opened CaPIDProxy device.
@param[in] CmChannel_cookie - a cookie associated with the CmChannel device to be used with the secondary stream.
@param[in] es_pid - secondary elementary stream PID.
@param[in] merge_mode - set of flags controlling the merged stream requirements. See \ref NSK2HDI_CAPIDPROXY_FLAGS for possible values.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_SetSecondaryStream(NSK2HDI_HANDLE  CaPIDProxy_handle, 
                                                            void             *CmChannel_cookie, 
                                                            NDS_USHORT       es_pid,
                                                            NDS_ULONG        merge_mode)
{
	CaPIDProxy_XConn_t  *inHandle = (CaPIDProxy_XConn_t *)CaPIDProxy_handle;

	inHandle->secondaryPid = es_pid;
	NSK2HDI_ERROR_CODE(NEXUS_NskCaPIDProxy_SetSecondaryStream(inHandle->hCaPIDProxy, 
															(NEXUS_NskCmChannelHandle)CmChannel_cookie,
															es_pid,
															merge_mode));
}

NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_RemoveSecondaryStream(NSK2HDI_HANDLE  CaPIDProxy_handle)
{
	CaPIDProxy_XConn_t  *inHandle = (CaPIDProxy_XConn_t *)CaPIDProxy_handle;

	NSK2HDI_ERROR_CODE(NEXUS_NskCaPIDProxy_RemoveSecondaryStream(inHandle->hCaPIDProxy));	
	inHandle->secondaryPid = 0 ;
}



/** @}
* End of NSK2HDI_CAPIDPROXY group belonging
*/

/** @}
* End of NSK2HDI_CM group belonging
*/

/** 
** @addtogroup NSK2HDI_M2M M2M Devices
** @{
*/
/** 
** @addtogroup NSK2HDI_M2MTABLE M2MChannel Table Device
** @{
*/

/*===========================================================================*/
/** @brief Creates an instance of the M2MChannel Table device and returns its handle to the caller.

@param[in] M2MTable_ID - the ID of theM2MChannel Table device to open as returned by #NSK2HDI_CaSoCGroupDevice_EnumerateChildren function.
@param[out] M2MTable_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MTableDevice_Open (  NSK2HDI_DEVICE_ID        M2MTable_ID, 
                                                      NSK2HDI_HANDLE	   *M2MTable_handle)
{
	NSK2HDI_STATUS errCode = NSK2HDI_STATUS_OK;
	M2mChannelTable_Handle_t  *m2mChannelTableHandle ; 

	/* Alloc memory from the system heap */
	if ((m2mChannelTableHandle = (M2mChannelTable_Handle_t *) BKNI_Malloc( sizeof( M2mChannelTable_Handle_t)))	== NULL) {
		/* wrap initially detected error code */
		errCode = BERR_TRACE(NSK2HDI_STATUS_FAILED);
		return errCode;
	}

	BKNI_Memset(m2mChannelTableHandle, 0, sizeof( M2mChannelTable_Handle_t ));
	m2mChannelTableHandle->deviceID = M2MTable_ID;

	*M2MTable_handle = (NSK2HDI_HANDLE)m2mChannelTableHandle; 

	return NSK2HDI_STATUS_OK;
}

/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel Table device.
Releases all the resources used by this device instance.

@param[in] M2MTable_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MTableDevice_Close ( NSK2HDI_HANDLE M2MTable_handle)
{
	BKNI_Free(M2MTable_handle);
	return NSK2HDI_STATUS_OK;
}



/*===========================================================================*/
/** @brief Enumerates M2MChannel Table device children. Retrieves number of children and associated info for each child.
If child_device_num is zero, the function is used to retrieve the number of children only and the child_device parameter is ignored.

@param[in] M2MTable_handle - a handle to the opened M2MChannel Table device.
@param[in, out] child_device_num - the number of elements in the child_device array allocated by the caller as an input, the actual number of the M2MChannel Table child devices as an output.
@param[out] child_device - array that receives the child info for the M2MChannel Table child devices.  

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/

NSK2HDI_STATUS Nsk2hdi_M2MTableDevice_EnumerateChildren( NSK2HDI_HANDLE     M2MTable_handle, 
                                                                     NDS_ULONG              *child_device_num, 
                                                                     NSK2HDI_CHILD_DEVICE   *child_device)
{
	NSK2HDI_CHILD_DEVICE *pDevice;
	
	BSTD_UNUSED(M2MTable_handle);

	BDBG_MSG(("child_device_num = %d\n",*child_device_num));


	if ( *child_device_num == 0 )
	{
		*child_device_num = 2;
		return NSK2HDI_STATUS_OK;
	}
	
	if ( *child_device_num < 2 || child_device == NULL )
		return NSK2HDI_STATUS_INVALID_REQUEST;

	pDevice = child_device ;
	
	pDevice ->device_id = g_nsk2hdiLib.nextDeviceId ;
	pDevice ->device_type = NSK2HDI_M2MCHANNEL_GROUP_DEVICE_TYPE;
	g_nsk2hdiLib.nextDeviceId++;
	pDevice ++ ;

	pDevice ->device_id = g_nsk2hdiLib.nextDeviceId ;
	g_nsk2hdiLib.dmaDevice[0].dmaDeviceID = g_nsk2hdiLib.nextDeviceId ;
	BDBG_MSG(("**************************************DMA device ID =%d \n", g_nsk2hdiLib.dmaDevice[0].dmaDeviceID));
	pDevice ->device_type = NSK2HDI_DMA_DEVICE_TYPE;
	g_nsk2hdiLib.nextDeviceId++;
	pDevice ++ ;

	*child_device_num = 2 ;

	return NSK2HDI_STATUS_OK;
}
                                                                     


/** @}
* End of NSK2HDI_M2MTABLE group belonging
*/
/** 
** @addtogroup NSK2HDI_M2MCHANNELGROUP M2MChannel Group Device
** @{
*/

/*===========================================================================*/
/** @brief Creates an instance of the M2MChannel Group device and returns its handle to the caller.

@param[in] M2MChannelGroup_ID - the ID of the M2MChannel Group device to open as returned by #NSK2HDI_M2MTableDevice_EnumerateChildren function.
@param[out] M2MChannelGroup_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelGroupDevice_Open (  NSK2HDI_DEVICE_ID        M2MChannelGroup_ID, 
                                                            NSK2HDI_HANDLE	       *M2MChannelGroup_handle)
{
	M2mChannelGroup_Handle_t  *m2mChannelGroupHandle ; 

	/* Alloc memory from the system heap */
	if ((m2mChannelGroupHandle = (M2mChannelGroup_Handle_t *) BKNI_Malloc( sizeof( M2mChannelGroup_Handle_t)))	== NULL) {
		/* wrap initially detected error code */
		return BERR_TRACE(NSK2HDI_STATUS_FAILED);
	}

	BKNI_Memset(m2mChannelGroupHandle, 0, sizeof( M2mChannelGroup_Handle_t ));
	m2mChannelGroupHandle->deviceID = M2MChannelGroup_ID;

	*M2MChannelGroup_handle = (NSK2HDI_HANDLE)m2mChannelGroupHandle; 
	
	return NSK2HDI_STATUS_OK;
}
                                                            

/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel Group device.
Releases all the resources used by this device instance.

@param[in] M2MChannelGroup_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelGroupDevice_Close ( NSK2HDI_HANDLE M2MChannelGroup_handle)
{
	BKNI_Free(M2MChannelGroup_handle);

	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Retrieves the Properties of the M2MChannel Group device.
If desc_size is zero, the function is used to retrieve the size of the buffer to be allocated for the properties, only and the desc parameter is ignored.

@param[in] M2MChannelGroup_handle - a handle to the opened M2MChannel Group device.
@param[in] request_id - the ID of the properties retrieval request.See \ref NSK2HDI_M2MCHANNELGROUP_REQUEST_IDS for possible values.
@param[in, out] desc_size - size of the buffer allocated by the caller for the device properties as an input, actual size of the device properties returned by the device as an output.
@param[out] desc - pointer to the buffer receiving the device properties.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
#if 0
NSK2HDI_STATUS Nsk2hdi_M2MChannelGroupDevice_GetProperties(  NSK2HDI_HANDLE M2MChannelGroup_handle, 
                                                                    NDS_ULONG        request_id, 
                                                                    NDS_ULONG        *desc_size, 
                                                                    NDS_UBYTE	     *desc)
{
	unsigned int 			i, length;
	
	BSTD_UNUSED(M2MChannelGroup_handle);
	
	if ( request_id != NSK2HDI_M2MCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST ) 
		return NSK2HDI_STATUS_INVALID_REQUEST;

	if ( *desc_size == 0 ) {
		*desc_size = NSK2HDI_P_M2MChannelGroupDevice_DESC_TOTAL_LENGTH ; 
		return NSK2HDI_STATUS_OK;
	}	

	if ( *desc_size < NSK2HDI_P_M2MChannelGroupDevice_DESC_TOTAL_LENGTH )
		return NSK2HDI_STATUS_INVALID_REQUEST;

	length = 0;
	
	*(desc + length)  = NSK2HDI_M2MCHANNELGROUP_CAPABILITY_DESC_TAG ; /*tag*/
	*(desc + length + 1) =  4 + NSK2HDI_CMCHANNELGROUP_MAX_USER_CONTEXT_LENGTH ; /* length */
	*((unsigned int *)(desc + length + 2 )) = NSK2HDI_P_ChangeEndian(NSK2HDI_P_M2M_KEYSLOT_NUMBER)  ;		/*M2M keyslot number */
	length += 2 + 4 ;
	/*USER_CONTEXT */
/*	
	for ( i = 0 ; i < NSK2HDI_M2MCHANNEL_USER_CONTEXT_SIZE ; i++)
		*(desc + length + i ) =  0 ;
*/
	memset(desc + length, 0, NSK2HDI_M2MCHANNEL_USER_CONTEXT_SIZE);	
	memcpy(desc + length,"M2M1KEY",sizeof("M2M1KEY")) ;

	length += NSK2HDI_M2MCHANNEL_USER_CONTEXT_SIZE  ;

	/*Todo: Do I need descript the algorithms one by one */
	for ( i = 0 ;i < sizeof(Nsk2hdi_P_M2mSupportedAlg); i++ ) {
	*(desc + length)  = NSK2HDI_M2MCHANNELGROUP_ALGORITHM_RECORD_DESC_TAG ; /*tag*/
	*(desc + length + 1) =  4 + 1  ; /* length */
		*(desc + length + 2 )=  Nsk2hdi_P_M2mSupportedAlg[i];	/*Algorithm */
		*((unsigned int *)(desc + length + 3) )=  NSK2HDI_P_ChangeEndian(	NSK2HDI_M2MCHANNELGROUP_NSK_CAPABILITY_FLAG | 
																			NSK2HDI_M2MCHANNELGROUP_NON_NSK_CAPABILITY_FLAG );
		length += 7;
	}

	*desc_size = NSK2HDI_P_M2MChannelGroupDevice_DESC_TOTAL_LENGTH ;

	
		return NSK2HDI_STATUS_OK;
}
#else
NSK2HDI_STATUS Nsk2hdi_M2MChannelGroupDevice_GetProperties(  NSK2HDI_HANDLE M2MChannelGroup_handle, 
                                                                    NDS_ULONG        request_id, 
                                                                    NDS_ULONG        *desc_size, 
                                                                    NDS_UBYTE	     *desc)
{
	BSTD_UNUSED(M2MChannelGroup_handle);
                                                                    
	if ( request_id != NSK2HDI_M2MCHANNELGROUP_READ_ALL_DESCRIPTORS_REQUEST ) 
		return NSK2HDI_STATUS_INVALID_REQUEST;

	NSK2HDI_ERROR_CODE(NEXUS_M2MChannelGroupDevice_GetProperties(request_id, *desc_size, desc_size, desc ));
}
#endif

/** @}
* End of NSK2HDI_M2MCHANNELGROUP group belonging
*/


/*===========================================================================*/
/** @brief Creates an instance of the M2MChannel device and returns its handle to the caller.

@param[in] M2MChannelGroup_ID - the ID of the M2MChannelGroup device where the requested channel belongs to
@param[out] M2MChannel_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_Open (  NSK2HDI_DEVICE_ID	M2MChannelGroup_ID, 
                                                        NSK2HDI_HANDLE	    *M2MChannel_handle)
{
	NEXUS_NskM2mChannelHandle m2mChannelHandle;

	BSTD_UNUSED(M2MChannelGroup_ID);

	if((m2mChannelHandle = NEXUS_NskM2mChannelDevice_Open( g_nsk2hdiLib.nskHandle->hNexusNskDevice )) == NULL)
		return NSK2HDI_STATUS_FAILED;

	*M2MChannel_handle = (NSK2HDI_HANDLE)m2mChannelHandle;
	
	return NSK2HDI_STATUS_OK;
}
                                                        


/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel device.
Releases all the resources used by this device instance.

@param[in] M2MChannel_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_Close( NSK2HDI_HANDLE M2MChannel_handle)
{
	NEXUS_NskM2mChannelDevice_Close((NEXUS_NskM2mChannelHandle)M2MChannel_handle);

	return NSK2HDI_STATUS_OK;
}



/*===========================================================================*/
/** @brief Configures the M2MChannel device.

@param[in] M2MChannel_handle - a handle to the opened M2MChannel device.
@param[in] desc_size - size of the "desc" buffer.
@param[in] desc - buffer containing the descriptors configuring the local descrambler. See \ref NSK2HDI_M2MCHANNEL_DESC_TAGS for possible descriptors

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_Configure(NSK2HDI_HANDLE   M2MChannel_handle, 
                                                          NDS_ULONG         desc_size,
                                                          const NDS_UBYTE	*desc)
{
	NSK2HDI_ERROR_CODE(NEXUS_NskM2mChannelDevice_Configure((NEXUS_NskM2mChannelHandle)M2MChannel_handle,
															desc_size,
															desc));
}
                                                          

/*===========================================================================*/
/** @brief Request the NSK device to copy the keys and the control switches from the NSK KTE to the NSK chip key table.
Can be applied only to M2MChannels having the NSK capability.

@param[in] M2MChannel_handle - a handle to the opened M2MChannel device.
@param[in] desc_size - size of the descriptors buffer.
@param[in] desc - buffer containing the descriptors. See \ref NSK2HDI_M2MCHANNEL_DESC_TAGS for possible descriptors

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/


NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_NSKWriteM2MKey(NSK2HDI_HANDLE	M2MChannel_handle,
                                                         NDS_ULONG		 		desc_size,
                                                         const NDS_UBYTE		*desc)
{
	NSK2HDI_ERROR_CODE(NEXUS_NskM2mChannelDevice_NskWriteM2mKey((NEXUS_NskM2mChannelHandle)M2MChannel_handle,	
															desc_size,
															desc));
}
                                                         
/*===========================================================================*/
/** @brief Sets the clear SW key to M2MChannel.
Can be applied only to M2MChannels having the non-NSK capability

@param[in] M2MChannel_handle - a handle to the opened M2MChannel device.
@param[in] desc_size - size of the descriptors buffer.
@param[in] desc - buffer containing the descriptors. See \ref NSK2HDI_M2MCHANNEL_DESC_TAGS for possible descriptors

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_WriteM2MKey(NSK2HDI_HANDLE		 	M2MChannel_handle,
                                                         NDS_ULONG		 		desc_size,
                                                         const NDS_UBYTE		*desc)
{
	NSK2HDI_ERROR_CODE(NEXUS_NskM2mChannelDevice_WriteM2mKey((NEXUS_NskM2mChannelHandle)M2MChannel_handle,	
															desc_size,
															desc));
}
                                                         
/*===========================================================================*/
/** @brief Retrieves the cookie associated with M2MChannel device.

@param[in] M2MChannel_handle - a handle to the opened M2MChannel device.
@param[out] cookie - pointer to the variable receiving the device cookie.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_GetCookie(NSK2HDI_HANDLE		 	M2MChannel_handle,
                                                           void 		            **cookie)
{
	*cookie = (void *)(M2MChannel_handle);

	return NSK2HDI_STATUS_OK;
}
                                                           
/** @}
* End of NSK2HDI_M2MCHANNEL group belonging
*/



/*===========================================================================*/
/** @brief Creates an instance of the DMA device and returns its handle to the caller.

@param[in]  DMA_ID - the ID of the DMA device as returned by #NSK2HDI_M2MTableDevice_EnumerateChildren.
@param[out] DMA_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/

unsigned int Nsk2hdi_P_GetDmaIndex(NSK2HDI_DEVICE_ID	dmaID)
{
	unsigned int i ;
	
	for ( i = 0 ; i < NEXUS_NUM_DMA_CHANNELS ; i++ )
		if (  g_nsk2hdiLib.dmaDevice[i].dmaDeviceID == dmaID )
			break;

	return i ;	
}


NSK2HDI_STATUS Nsk2hdi_DMADevice_Open ( NSK2HDI_DEVICE_ID		DMA_ID, 
                                                  NSK2HDI_HANDLE	*DMA_handle)
{
	unsigned int index;
	DmaDevice_Handle_t *dmaDeviceHandle;
	NEXUS_Error errCode;

	/* Alloc memory from the system heap */
	if ((dmaDeviceHandle = (DmaDevice_Handle_t *) BKNI_Malloc( sizeof( DmaDevice_Handle_t)))	== NULL) {
		/* wrap initially detected error code */
		errCode = BERR_TRACE(NSK2HDI_STATUS_FAILED);
		return errCode;
	}

	index = Nsk2hdi_P_GetDmaIndex(DMA_ID);
	if ( index >= NEXUS_NUM_DMA_CHANNELS ){
		BDBG_ERR(("DMA device ( DMA_ID = %d ) can not be found ! \n" , DMA_ID));
		return NSK2HDI_STATUS_INVALID_REQUEST ;
	}	
	
	g_nsk2hdiLib.dmaDevice[index].hDma = NEXUS_Dma_Open(index, NULL);

	if ( g_nsk2hdiLib.dmaDevice[index].hDma == NULL )
		return NSK2HDI_STATUS_FAILED ;

	BKNI_Memset(dmaDeviceHandle, 0, sizeof(DmaDevice_Handle_t));
	dmaDeviceHandle->deviceID = DMA_ID;
	dmaDeviceHandle->hDma = g_nsk2hdiLib.dmaDevice[index].hDma ;
	dmaDeviceHandle->index = index;

	*DMA_handle = (NSK2HDI_HANDLE)dmaDeviceHandle; 

	return NSK2HDI_STATUS_OK ;
 
}
                                                  


/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel device.
Releases all the resources used by this device instance.

@param[in] DMA_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_DMADevice_Close( NSK2HDI_HANDLE DMA_handle)
{
	NEXUS_Dma_Close(((DmaDevice_Handle_t *)DMA_handle)->hDma);

	BKNI_Free(DMA_handle);

	return NSK2HDI_STATUS_OK;
}



/*===========================================================================*/
/** @brief Retrieves the Properties of the DMA device.
If desc_size is zero, the function is used to retrieve the size of the buffer to be allocated for the properties, only and the desc parameter is ignored.

@param[in] DMA_handle - a handle to the opened DMA device.
@param[in] request_id - the ID of the properties retrieval request.See \ref NSK2HDI_DMA_GET_PROPERTIES_REQUEST for possible values.
@param[in, out] desc_size - size of the buffer allocated by the caller for the device properties.
@param[out] desc - pointer to the buffer receiving the descriptors with device properties. See \ref NSK2HDI_DMA_DESCRIPTOR_TAGS

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_DMADevice_GetProperties( NSK2HDI_HANDLE  DMA_handle, 
                                                   NDS_ULONG        request_id, 
                                                   NDS_ULONG        *desc_size, 
                                                   NDS_UBYTE	     *desc)
{
	unsigned int temp=0;

	BSTD_UNUSED(DMA_handle);
	
	if (request_id != NSK2HDI_DMA_READ_ALL_DESCRIPTORS_REQUEST)
		return NSK2HDI_STATUS_INVALID_REQUEST ;

	if ( *desc_size == 0 ) {
		*desc_size = NSK2HDI_P_DMA_DESC_TOTAL_LENGTH ; 
		return NSK2HDI_STATUS_OK;
	}	

	if ( *desc_size < NSK2HDI_P_DMA_DESC_TOTAL_LENGTH )
		return NSK2HDI_STATUS_INVALID_REQUEST ;

	*(desc)  = NSK2HDI_DMA_CAPABILITY_DESC_TAG ; /*tag*/
	*(desc + 1) = 4 * 5 ; 

	
    /* BALA */
#if 0	
	*((unsigned int *)(desc + 2 )) = NSK2HDI_DMA_UNLIMITED_DATA_SIZE ;	
	*((unsigned int *)(desc + 6 )) = 1 ;	
	*((unsigned int *)(desc + 10 )) = 1 ;	
	*((unsigned int *)(desc + 14 )) = 1 ;	
	*((unsigned int *)(desc + 18 )) = NSK2HDI_DMA_NONCONTIGUOUS_MEMORY_TYPE  ;	
#else
        temp = NSK2HDI_DMA_UNLIMITED_DATA_SIZE;
           BKNI_Memcpy( (desc + 2 ), &temp, 4);
        temp = 1;
           BKNI_Memcpy( (desc + 6 ), &temp, 4); 
           BKNI_Memcpy( (desc + 10 ), &temp, 4);    
           BKNI_Memcpy( (desc + 14 ), &temp, 4);           
         temp = NSK2HDI_DMA_NONCONTIGUOUS_MEMORY_TYPE;
           BKNI_Memcpy( (desc + 18 ), &temp, 4);           
#endif


	*desc_size = NSK2HDI_P_DMA_DESC_TOTAL_LENGTH ;

	return NSK2HDI_STATUS_OK;
}
                                                   

/*===========================================================================*/
/** @brief Writes the data to the DMA device.

@param[in] DMA_handle - a handle to the opened M2MChannel device.
@param[in] M2MChannel_cookie -  a pointer that is associated with M2M channel used for this DMA operation. See \ref NSK2HDI_M2MChannelDevice_GetCookie
@param[in] desc_size - size of the "desc" buffer.
@param[in] desc - buffer containing the descriptors configuring the local descrambler. See \ref NSK2HDI_M2MCHANNEL_DESC_TAGS for possible descriptors
@param[in] data_size - size of the  written data.
@param[in] in_data_buffer -     buffer containing the data to be processed
@param[in] out_data_buffer -    buffer intended for processed data

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/

NSK2HDI_STATUS Nsk2hdi_DMADevice_P_ParseDesc(
	DmaDevice_Handle_t *inHandle,
	unsigned long         desc_size, 
	const unsigned char    *desc	)
{
	unsigned int 	i;
	unsigned char		tag;
	unsigned char 		length;

	i = 0 ;
	while ( i + 2 <= desc_size )	/*At least 2 bytes for tag and length */
	{	
		tag = *( desc + i++ );
		length = *( desc + i++ );
		
		if ( i + length > desc_size ) {
			BDBG_ERR(("desc_size = %d is not equal to sum of each tag's length \n !", desc_size )); 
			return NSK2HDI_STATUS_INVALID_REQUEST;
		}	
		
			
		switch ( tag )
		{
			/*These 3 tags will be processed in bnsklib.c */
			case NSK2HDI_DMA_IV1_DESC_TAG :
				break;		

			case NSK2HDI_DMA_IV2_DESC_TAG :
				break;

			case NSK2HDI_DMA_OPERATION_DESC_TAG :
				break;	
				
			case NSK2HDI_DMA_SRC_MEMORY_TYPE_DESC_TAG :
				if ( length != 1 ) {
					BDBG_ERR(("tag = 0x%x length = %d is not valid	\n !", tag, length )); 
					return	NSK2HDI_STATUS_INVALID_REQUEST;
				}	
				
				if (*( desc + i ) != NSK2HDI_DMA_CONTIGUOUS_MEMORY_TYPE && 
					*( desc + i ) != NSK2HDI_DMA_NONCONTIGUOUS_MEMORY_TYPE ) {	
					BDBG_ERR(("NSK2HDI_M2MCHANNEL_OPERATION = %d\n",*( desc + i ) ));
					return NSK2HDI_STATUS_INVALID_REQUEST;
				}	
				
				inHandle->memoryType = *( desc + i );
				break;		
				
			default:
				BDBG_ERR(("tag = 0x%x is not supported in NSK2HDI !",tag));	
				return NSK2HDI_STATUS_INVALID_REQUEST;
		}
		i += length;
	}

	return NSK2HDI_STATUS_OK;
}


NSK2HDI_STATUS Nsk2hdi_DMADevice_WriteData(
	                                            NSK2HDI_HANDLE   	DMA_handle,
	                                            void        		*M2MChannel_cookie,
	                                            NDS_ULONG        	desc_size,
	                                            const NDS_UBYTE 	*desc,
                                                NDS_ULONG         data_size,
                                                NDS_UBYTE         *in_data,
                                                NDS_UBYTE         *out_data)
{
    	NEXUS_Error errCode;
		NEXUS_DmaJobSettings jobSettings;
		NEXUS_DmaJobHandle dmaJob;
		NEXUS_DmaJobBlockSettings blockSettings;
		NEXUS_DmaJobStatus jobStatus;
		uint8_t *pSrc, *pDest;
    	NEXUS_KeySlotHandle	keyHandle ;

#if 0		
		unsigned char myInData[]= {
		0x6B, 0xC1, 0xBE, 0xE2, 0x2E, 0x40, 0x9F, 0x96, 0xE9, 0x3D, 0x7E, 0x11,
		0x73, 0x93, 0x17, 0x2A, 0xAE, 0x2D, 0x8A, 0x57, 0x1E, 0x03, 0xAC, 0x9C,
		0x9E, 0xB7, 0x6F, 0xAC, 0x45, 0xAF, 0x8E, 0x51, 0x30, 0xC8, 0x1C, 0x46,
		0xA3, 0x5C, 0xE4, 0x11, 0xE5, 0xFB, 0xC1, 0x19, 0x1A, 0x0A, 0x52, 0xEF,
		0xF6, 0x9F, 0x24, 0x45, 0xDF, 0x4F, 0x9B, 0x17, 0xAD, 0x2B, 0x41, 0x7B,
		0xE6, 0x6C, 0x37
		};	

		unsigned int myDataSize = 16 ; /*sizeof (myInData);*/
#endif
		NEXUS_NskDmaDevice_Configure((NSK2HDI_HANDLE)M2MChannel_cookie,desc_size,desc);

		keyHandle = NEXUS_NskM2mChannelDevice_GetKeyHandle((NSK2HDI_HANDLE)M2MChannel_cookie);

		BDBG_MSG(("At line %d of %s keyHandle= %p data_size = %d\n", __LINE__,__FILE__,keyHandle,data_size ));

		NEXUS_Memory_Allocate( /* DMA_BLOCK */data_size , NULL, (void *)&pSrc);
		NEXUS_Memory_Allocate( /* DMA_BLOCK*/ data_size, NULL, (void *)&pDest);
		
		BDBG_MSG(("At line %d of %s pSrc= %p pDest = %p\n", __LINE__,__FILE__,pSrc,pDest ));


/*
		BKNI_Memset(pSrc, 0xaa , data_size);
*/		
		BKNI_Memcpy(pSrc, in_data, data_size);

#if 0
{
unsigned int i;
	
printf("Input Data:(size = %d) \n", data_size);		
for ( i= 0 ;i < data_size;i++ )
	printf (" 0x%02x",*(pSrc+i));
printf("\n");
}		
#endif
		NEXUS_DmaJob_GetDefaultSettings(&jobSettings);
		jobSettings.numBlocks					= 1;
		jobSettings.keySlot 					= keyHandle ;
		jobSettings.dataFormat					= NEXUS_DmaDataFormat_eBlock;
		jobSettings.completionCallback.callback = NULL;
		
		dmaJob = NEXUS_DmaJob_Create( ((DmaDevice_Handle_t *)DMA_handle)->hDma , &jobSettings);
		
		NEXUS_DmaJob_GetDefaultBlockSettings(&blockSettings);
		blockSettings.pSrcAddr					= pSrc;  
		blockSettings.pDestAddr 				= pDest; 
		blockSettings.blockSize 				=  data_size ;  /*DMA_BLOCK*/;
		blockSettings.resetCrypto				= true;
		blockSettings.scatterGatherCryptoStart	= true;
		blockSettings.scatterGatherCryptoEnd	= true;
		blockSettings.cached					= true;
		
#if 0		
		NEXUS_DmaJob_SetBlockSettings(dmaJob, 0, &blockSettings);
		
		errCode = NEXUS_DmaJob_Start(dmaJob);
#else
		errCode = NEXUS_DmaJob_ProcessBlocks(dmaJob,&blockSettings,jobSettings.numBlocks);
#endif
		

		for(;;)
		{
			NEXUS_DmaJob_GetStatus(dmaJob, &jobStatus);
		
			if(jobStatus.currentState == NEXUS_DmaJobState_eComplete )
			{
			   break;
			}
			BKNI_Delay(1);
		}
		
		BKNI_Memcpy( out_data, pDest, data_size);
#if 0	
{
unsigned int i;
	
printf("Output Data:(size = %d) \n", data_size); 	
for ( i= 0 ;i < data_size;i++ )
	printf (" 0x%02x",*(pDest+i));
printf("\n");
}		
#endif

		NEXUS_DmaJob_Destroy(dmaJob);

		NEXUS_Memory_Free(pSrc);
		NEXUS_Memory_Free(pDest);

		return NSK2HDI_STATUS_OK;
		
}
                                                



/** @addtogroup NSK2HDI_CA_MASTER CA Master Device
*@{
*/
/** @addtogroup NSK2HDI_CA_MASTER_DEFINITIONS CA Master Device Definitions
*@{
*/


/** @}
* End of NSK2HDI_CA_MASTER group belonging
*/
/** @}
* End of NSK2HDI_CA_DEVICES group belonging
*/


/***********************************************************************************************************/
/***********************************************************************************************************/
/********************************           HAL             ***********************************************/
/***********************************************************************************************************/
/***********************************************************************************************************/
/** @addtogroup NSK2HDI_NSK_HAL NSK HAL API
*@{
*/

/*===========================================================================*/
/** @brief Creates an instance of the HAL NSK device and returns its handle to the caller.

@param[in] Nsk_ID - HAL device instance identifier of the NSK device to be opened .
@param[out] Nsk_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS NSK2HAL_NskDevice_Open (NSK2HDI_DEVICE_ID	 Nsk_ID, 
									NSK2HDI_HANDLE		 *Nsk_handle)
{
	Nsk2hal_NskDevice_t  *nskHandle ; 
 	NEXUS_NskDeviceSettings settings ;
	BSTD_UNUSED(Nsk_ID);	/*Ignore Nsk_ID since there is only one NSK in 40nm chip*/

	/* Alloc memory from the system heap */
	if ((nskHandle = (Nsk2hal_NskDevice_t *) BKNI_Malloc( sizeof( Nsk2hal_NskDevice_t)))	== NULL) {
		/* wrap initially detected error code */
		return BERR_TRACE(NSK2HDI_STATUS_FAILED);
	}

	BKNI_Memset(nskHandle, 0, sizeof( Nsk2hal_NskDevice_t ));
	nskHandle->cbRountine = NULL;
	nskHandle->cbCookie = NULL; 

	settings.index = 0; /*There is only ONE NSK Device(Channel) in current 40nm Chip */
	settings.callback.callback = NSK2HAL_NskDevice_CbRountine;
	settings.callback.context = nskHandle;
	settings.callback.param = 0 ;

	if((nskHandle->hNexusNskDevice = NEXUS_NskDevice_Open (&settings)) == NULL ){
		BKNI_Free(nskHandle);
		return BERR_TRACE(NSK2HDI_STATUS_FAILED);
	}

	*Nsk_handle = (NSK2HDI_HANDLE) nskHandle;
	g_nsk2hdiLib.nskHandle = nskHandle;

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HAL_NskDevice_Close (NSK2HDI_HANDLE Nsk_handle)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;
	
	NEXUS_NskDevice_Close( inHandle->hNexusNskDevice);

	BKNI_Free(Nsk_handle);

	return NSK2HDI_STATUS_OK;
}



static void NSK2HAL_NskDevice_CbRountine(NSK2HDI_HANDLE   Nsk_handle,int data)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;
	BSTD_UNUSED(data);
	
	if(inHandle->cbRountine)
		inHandle->cbRountine( Nsk_handle , inHandle->cbCookie );
}


/*===========================================================================*/
/** @brief Reads data from registers

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[in] register_offset - the offset within the device memory map at which to start the read.
@param[in] data_size - number of bytes to read, must be a positive multiple of 4.
@param[out] data - pointer to the buffer receiving the read data.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS NSK2HAL_NskDevice_Read8 (NSK2HDI_HANDLE     Nsk_handle, 
                                        NDS_ULONG           register_offset,
                                        NDS_ULONG           data_size,
                                        NDS_UBYTE            *data)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;
	
	NSK2HDI_ERROR_CODE(NEXUS_NskDevice_Read8(inHandle->hNexusNskDevice, 
											register_offset,
											data_size,
											data));
}

/*===========================================================================*/
/** @brief Writes data to the registers

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[in] register_offset - the offset within the device memory map at which to start the read.
@param[in] data_size - number of bytes to write, must be a positive multiple of 4.
@param[out] data - pointer to the buffer containing the data to be written.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/

NSK2HDI_STATUS NSK2HAL_NskDevice_Write8 (NSK2HDI_HANDLE     Nsk_handle, 
                                        NDS_ULONG           register_offset,
                                        NDS_ULONG           data_size,
                                        const NDS_UBYTE	    *data)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;

	NSK2HDI_ERROR_CODE(NEXUS_NskDevice_Write8(inHandle->hNexusNskDevice, 
												register_offset,
												data_size,
												data));
}


/*===========================================================================*/
/** @brief Reads data from registers

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[in] register_offset - the offset within the device memory map at which to start the read, must be a multiple of 4.
@param[in] data_size - number of 32-bits words to read.
@param[out] data - pointer to the buffer receiving the read data.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS NSK2HAL_NskDevice_Read32 (NSK2HDI_HANDLE    Nsk_handle, 
                                        NDS_ULONG           register_offset,
                                        NDS_ULONG           data_size,
                                        NDS_ULONG            *data)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;

	NSK2HDI_ERROR_CODE(NEXUS_NskDevice_Read32(inHandle->hNexusNskDevice, 
												register_offset,
												data_size,
												data));
}

/*===========================================================================*/
/** @brief Writes data to the registers

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[in] register_offset - the offset within the device memory map at which to start writing,must be a multiple of 4.
@param[in] data_size - number of bytes to write.
@param[out] data - pointer to the buffer containing the data to be written.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS NSK2HAL_NskDevice_Write32 (NSK2HDI_HANDLE        Nsk_handle, 
                                        NDS_ULONG                register_offset,
                                        NDS_ULONG                data_size,
                                        const NDS_ULONG	        *data)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;

	NSK2HDI_ERROR_CODE(NEXUS_NskDevice_Write32(inHandle->hNexusNskDevice, 
												register_offset,
												data_size,
												data));
}


/*===========================================================================*/
/** @brief Registers the callback function for NSK events.
This method can be called once during the device instance life cycle.

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[out] cb_routine - pointer to the #HALNSK2_NSKEVENT_CB_FN function.
@param[out] cookie -  a pointer that will be returned to the caller when the cb_routine is called.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS NSK2HAL_NskDevice_RegisterEventCB (NSK2HDI_HANDLE        Nsk_handle, 
                                                    HALNSK2_NSKEVENT_CB_FN   cb_routine,
                                                    void                     *cookie)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;

	inHandle->cbRountine = cb_routine;
	inHandle->cbCookie	= cookie;
	
	return NSK2HDI_STATUS_OK;
}


/*===========================================================================*/
/** @brief Sends an acknowledgment signal to the NSK that the NSK chip has finished using the KTE contents.

@param[in] Nsk_handle - a handle to the opened NSK device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS NSK2HAL_NskDevice_AcknowledgeKte(NSK2HDI_HANDLE Nsk_handle)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;

	NSK2HDI_ERROR_CODE(NEXUS_NskDevice_AcknowledgeKte(inHandle->hNexusNskDevice));
}

/*===========================================================================*/
/** @brief Called to indicate that NSK basic initialization is complete.

@param[in] Nsk_handle - a handle to the opened NSK device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS NSK2HAL_NskDevice_BasicInitializationComplete(NSK2HDI_HANDLE Nsk_handle, NDS_ULONG stage)
{
	Nsk2hal_NskDevice_t  *inHandle = Nsk_handle;
	BSTD_UNUSED(stage);

	NSK2HDI_ERROR_CODE(NEXUS_NskDevice_BasicInitializationComplete(inHandle->hNexusNskDevice));
}


/** @}
* End of NSK2HDI_NSK_HAL group belonging
*/


NSK2HDI_STATUS NSK2HDI_BL_GetHashCapabilities(
                                        NDS_ULONG   request_id,
                                        NDS_ULONG  *desc_size,
                                        NDS_UBYTE  *desc
                                        )
{
	unsigned int length;
	unsigned int temp=0;
	
	if (request_id != NSK2HDI_BL_ALL_DESCRIPTORS_REQUEST)
		return NSK2HDI_STATUS_INVALID_REQUEST ;

	if ( *desc_size == 0 ) {
		*desc_size = NSK2HDI_P_BL_DESC_TOTAL_LENGTH ; 
		return NSK2HDI_STATUS_OK;
	}	

	if ( *desc_size < NSK2HDI_P_BL_DESC_TOTAL_LENGTH  )
		return NSK2HDI_STATUS_INVALID_REQUEST ;

	length = 0;

	*(desc + length ) = NSK2HDI_BL_CAPABILITY_DESC_TAG ; /*tag*/
	*(desc + length + 1) = 4 * 4 ; /*Length*/

    /* BALA */
#if 0
	*((unsigned long *)(desc + length + 2 )) = NSK2HDI_P_BL_MAX_DATA_SIZE  ;	
	*((unsigned long *)(desc + length + 6 )) = 1 ;	
	*((unsigned long *)(desc + length + 10 )) = 1 ;	
	*((unsigned long *)(desc + length + 14 )) = 1 ;	
#else
        temp = NSK2HDI_P_BL_MAX_DATA_SIZE;
        BKNI_Memcpy( (desc + length + 2 ), &temp, 4);          
        temp = 1;
        BKNI_Memcpy( (desc + length + 6 ), &temp, 4);          
        BKNI_Memcpy( (desc + length + 10 ), &temp, 4);         
        BKNI_Memcpy( (desc + length + 14 ), &temp, 4);         
#endif

	length = length + 2 + (4*4) ;

	*(desc + length ) = NSK2HDI_BL_ALGORITHM_DESC_TAG ;
	*(desc + length + 1 ) = 1 ;
	*(desc + length + 2 ) = NSK2HDI_BL_SHA1_HASH_ALG_TYPE ;	

	length += 3 ;
	
	*(desc + length ) = NSK2HDI_BL_ALGORITHM_DESC_TAG ;
	*(desc + length + 1 ) = 1 ;
	*(desc + length + 2 ) = NSK2HDI_BL_SHA256_HASH_ALG_TYPE ;	

	length += 3 ;

	*desc_size = length ;
	
	if ( *desc_size != NSK2HDI_P_BL_DESC_TOTAL_LENGTH )
		BDBG_ERR(("*desc_size ( %d ) != NSK2HDI_P_BL_DESC_TOTAL_LENGTH (%d) \n",*desc_size,NSK2HDI_P_BL_DESC_TOTAL_LENGTH ));

    return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_BL_InitializeHashOperation(
                                                  NDS_ULONG	desc_size,
                                                  NDS_UBYTE	*desc
                                                  )
{
	unsigned int	i;
	unsigned char		tag;
	unsigned char		length;

	i = 0 ;
	while ( i + 2 <= desc_size )	/*At least 2 bytes for tag and length */
	{	
		tag = *( desc + i++ );
		length = *( desc + i++ );
		
		if ( i + length > desc_size ) {
			BDBG_ERR(("desc_size = %d is not equal to sum of each tag's length \n !", desc_size )); 
			return BERR_INVALID_PARAMETER;
		}	
				
BDBG_ERR(("tag = 0x%x length= 0x%x *( desc + i ) = 0x%x \n",tag,length,*( desc + i )));
				
		switch ( tag )
		{			
			case NSK2HDI_BL_ALGORITHM_DESC_TAG :
				if ( length != 1 ) {
					BDBG_ERR(("tag = 0x%x length = %d is not valid	\n !", tag, length )); 
					return	NSK2HDI_STATUS_INVALID_REQUEST;
				}	

				switch (*( desc + i ))	{
					case NSK2HDI_BL_SHA1_HASH_ALG_TYPE:
						g_nsk2hdiLib.blHashAlg = *( desc + i );
						break;
						
					case NSK2HDI_BL_SHA256_HASH_ALG_TYPE:
						g_nsk2hdiLib.blHashAlg = *( desc + i );
						break;
						
					default:				
						BDBG_ERR(("tag = 0x%x algorithm = %d is not supported in current release\n !", tag, *( desc + i ) )); 
						return	NSK2HDI_STATUS_INVALID_REQUEST;						
				}	
				
				break;		
				
			default:
				BDBG_ERR(("tag = 0x%x is not supported in NSK2HDI !",tag)); 
				return NSK2HDI_STATUS_INVALID_REQUEST;
		}
		i += length;
	}

	g_nsk2hdiLib.bHashFirstOp = true ;

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_BL_PerformHashOperation(
                                        NDS_ULONG           data_size,
                                        const NDS_UBYTE     *data
                                        )
{
	if (data_size > NSK2HDI_P_BL_MAX_DATA_SIZE )
		return NSK2HDI_STATUS_INVALID_REQUEST;

	NSK2HDI_ERROR_CODE(NEXUS_NskBL_PerformHashOperation(g_nsk2hdiLib.blHashAlg,data_size,data));

	g_nsk2hdiLib.bHashFirstOp = false ;

    return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_BL_CompleteHashOperation(
                                        NDS_ULONG           data_size,
                                        const NDS_UBYTE     *data,
                                        NDS_ULONG           *digest_size,
                                        NDS_UBYTE           *digest
                                        )
{
	if (data_size > NSK2HDI_P_BL_MAX_DATA_SIZE )
		return NSK2HDI_STATUS_INVALID_REQUEST;

	NSK2HDI_ERROR_CODE(NEXUS_NskBL_CompleteHashOperation(g_nsk2hdiLib.blHashAlg,
													  g_nsk2hdiLib.bHashFirstOp,
													  data_size,
													  data,
													  *digest_size,
													  digest_size,
													  digest));

	g_nsk2hdiLib.bHashFirstOp = true ;
    return NSK2HDI_STATUS_OK;
}


