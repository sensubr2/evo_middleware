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
#ifndef NSK2HDI_USRLIB_H__
#define NSK2HDI_USRLIB_H__

/*=***********************************
*************************************/

#include "nsk2hdi.h" 

#ifdef __cplusplus
extern "C"
{
#endif       

#define NSK2HDI_DRIVER_VERSION 0x03

#define NSK2HDI_STATUS_OUT_OF_MEMORY NSK2HDI_STATUS_FAILED
#define NSK2HDI_SPROFILE_MAX (NSK2HDI_SPROFILE_TDES_ECB_CLEARTAIL+1)

/*
#define NSK2HDI_TAG_ALG_CPD 		0x01
#define NSK2HDI_TAG_ALG_ESA 		0x02
#define NSK2HDI_TAG_ALG_CPS 		0x03
*/

typedef enum NSK2HDI_eINDEX_FUNC
{
#if 0
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_OPEN	= 0 ,                         /*!< @Index of the registered function of the #NSK2HDI_CaSoCGroupDevice_Open type */                       
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_CLOSE,                               /*!< @Index of the registered function of the #NSK2HDI_CaSoCGroupDevice_Close type */                      
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_ENUMERATECHILDREN,                   /*!< @Index of the registered function of the #NSK2HDI_CaSoCGroupDevice_EnumerateChildren type */          
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_REGISTERENUMERATIONCHANGECB,         /*!< @Index of the registered function of the #NSK2HDI_CaSoCGroupDevice_RegisterEnumerationChangeCB type */
	NSK2HDI_eINDEX_FUNC_OTPDEVICE_OPEN,                                       /*!< @Index of the registered function of the #NSK2HDI_OtpDevice_Open type */                              
	NSK2HDI_eINDEX_FUNC_OTPDEVICE_CLOSE,                                      /*!< @Index of the registered function of the #NSK2HDI_OtpDevice_Close type */                             
	NSK2HDI_eINDEX_FUNC_OTPDEVICE_GETPROPERTIES,                              /*!< @Index of the registered function of the #NSK2HDI_OtpDevice_GetProperties type */                     
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_OPEN,                                       /*!< @Index of the registered function of the #NSK2HDI_NskDevice_Open type */                              
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_CLOSE,                                      /*!< @Index of the registered function of the #NSK2HDI_NskDevice_Close type */                             
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_READ8,                                      /*!< @Index of the registered function of the #NSK2HDI_NskDevice_Read8 type */                             
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_WRITE8,                                     /*!< @Index of the registered function of the #NSK2HDI_NskDevice_Write8 type */                            
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_READ32,                                     /*!< @Index of the registered function of the #NSK2HDI_NskDevice_Read32 type */                            
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_WRITE32,                                    /*!< @Index of the registered function of the #NSK2HDI_NskDevice_Write32 type */                           
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_EXECUTECMD,                                 /*!< @Index of the registered function of the #NSK2HDI_NskDevice_ExecuteCmd type */                        
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_REGISTEREVENTCB,                            /*!< @Index of the registered function of the #NSK2HDI_NskDevice_RegisterEventCB type */                   
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_ACKNOWLEDGEKTE,                             /*!< @Index of the registered function of the #NSK2HDI_NskDevice_AcknowledgeKte type */                    
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_BASICINITIALIZATIONCOMPLETE,                /*!< @Index of the registered function of the #NSK2HDI_NskDevice_BasicInitializationComplete type */       
	NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_OPEN,                            /*!< @Index of the registered function of the #NSK2HDI_CmChannelTableDevice_Open type */                   
	NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_CLOSE,                           /*!< @Index of the registered function of the #NSK2HDI_CmChannelTableDevice_Close type */                  
	NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_ENUMERATECHILDREN,               /*!< @Index of the registered function of the #NSK2HDI_CmChannelTableDevice_EnumerateChildren type */      
	NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_OPEN,                            /*!< @Index of the registered function of the #NSK2HDI_CmChannelGroupDevice_Open type */                   
	NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_CLOSE,                           /*!< @Index of the registered function of the #NSK2HDI_CmChannelGroupDevice_Close type */                  
	NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_GETPROPERTIES,                   /*!< @Index of the registered function of the #NSK2HDI_CmChannelGroupDevice_GetProperties type */          
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_OPEN,                                 /*!< @Index of the registered function of the #NSK2HDI_CmChannelDevice_Open type */                        
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_CLOSE,                                /*!< @Index of the registered function of the #NSK2HDI_CmChannelDevice_Close type */                       
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_CONFIGURE,                            /*!< @Index of the registered function of the #NSK2HDI_CmChannelDevice_Configure type */                   
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_WRITETRANSPORTKEY,                    /*!< @Index of the registered function of the #NSK2HDI_CmChannelDevice_WriteTransportKey type */           
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_INVALIDATEKEYS,                       /*!< @Index of the registered function of the #NSK2HDI_CmChannelDevice_InvalidateKeys type */              
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_OPEN,                                      /*!< @Index of the registered function of the #NSK2HDI_CaPIDProxy_Open type */                             
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_CLOSE,                                     /*!< @Index of the registered function of the #NSK2HDI_CaPIDProxy_Close type */                            
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETPRIMARYSTREAMPID,                       /*!< @Index of the registered function of the #NSK2HDI_CaPIDProxy_SetPrimaryStreamPID type */              
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETPRIMARYSTREAMCMCHANNEL,                 /*!< @Index of the registered function of the #NSK2HDI_CaPIDProxy_SetPrimaryStreamCmChannel type */        
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_REMOVEPRIMARYSTREAMCMCHANNEL,		      /*!< @Index of the registered function of the #NSK2HDI_CaPIDProxy_RemovePrimaryStream type */              
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETSECONDARYSTREAM,                        /*!< @Index of the registered function of the #NSK2HDI_CaPIDProxy_SetSecondaryStream type */               
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_REMOVESECONDARYSTREAM,                     /*!< @Index of the registered function of the #NSK2HDI_CaPIDProxy_RemoveSecondaryStream type */            
#else	
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_OPEN = 0 ,							 /*!< @brief ID of the registered function of the #NSK2HDI_CaSoCGroupDevice_Open type */
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_CLOSE,								 /*!< @brief ID of the registered function of the #NSK2HDI_CaSoCGroupDevice_Close type */
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_ENUMERATECHILDREN,					 /*!< @brief ID of the registered function of the #NSK2HDI_CaSoCGroupDevice_EnumerateChildren type */
	NSK2HDI_eINDEX_FUNC_CASOCGROUPDEVICE_REGISTERENUMERATIONCHANGECB,		 /*!< @brief ID of the registered function of the #NSK2HDI_CaSoCGroupDevice_RegisterEnumerationChangeCB type */
	NSK2HDI_eINDEX_FUNC_OTPDEVICE_OPEN,										 /*!< @brief ID of the registered function of the #NSK2HDI_OtpDevice_Open type */
	NSK2HDI_eINDEX_FUNC_OTPDEVICE_CLOSE, 									 /*!< @brief ID of the registered function of the #NSK2HDI_OtpDevice_Close type */
	NSK2HDI_eINDEX_FUNC_OTPDEVICE_GETPROPERTIES, 							 /*!< @brief ID of the registered function of the #NSK2HDI_OtpDevice_GetProperties type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_OPEN,										 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_Open type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_CLOSE, 									 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_Close type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_READ8, 									 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_Read8 type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_WRITE8,									 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_Write8 type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_READ32,									 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_Read32 type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_WRITE32,									 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_Write32 type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_EXECUTECMD,								 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_ExecuteCmd type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_REGISTEREVENTCB,							 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_RegisterEventCB type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_ACKNOWLEDGEKTE,							 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_AcknowledgeKte type */
	NSK2HDI_eINDEX_FUNC_NSKDEVICE_BASICINITIALIZATIONCOMPLETE,				 /*!< @brief ID of the registered function of the #NSK2HDI_NskDevice_BasicInitializationComplete type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_OPEN,							 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelTableDevice_Open type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_CLOSE,							 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelTableDevice_Close type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELTABLEDEVICE_ENUMERATECHILDREN,				 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelTableDevice_EnumerateChildren type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_OPEN,							 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelGroupDevice_Open type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_CLOSE,							 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelGroupDevice_Close type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELGROUPDEVICE_GETPROPERTIES,					 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelGroupDevice_GetProperties type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_OPEN,								 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelDevice_Open type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_CLOSE,								 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelDevice_Close type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_CONFIGURE,							 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelDevice_Configure type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_WRITETRANSPORTKEY,					 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelDevice_WriteTransportKey type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_INVALIDATEKEYS,						 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelDevice_InvalidateKeys type */
	NSK2HDI_eINDEX_FUNC_CMCHANNELDEVICE_GETCOOKIE,							 /*!< @brief ID of the registered function of the #NSK2HDI_CmChannelDevice_GetCookie type */
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_OPEN, 									 /*!< @brief ID of the registered function of the #NSK2HDI_CaPIDProxy_Open type */
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_CLOSE,									 /*!< @brief ID of the registered function of the #NSK2HDI_CaPIDProxy_Close type */
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETPRIMARYSTREAMPID,						 /*!< @brief ID of the registered function of the #NSK2HDI_CaPIDProxy_SetPrimaryStreamPID type */
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETPRIMARYSTREAMCMCHANNEL,				 /*!< @brief ID of the registered function of the #NSK2HDI_CaPIDProxy_SetPrimaryStreamCmChannel type */
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_REMOVEPRIMARYSTREAMCMCHANNEL, 			 /*!< @brief ID of the registered function of the #NSK2HDI_CaPIDProxy_RemovePrimaryStreamCmChannel type */
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_SETSECONDARYSTREAM,						 /*!< @brief ID of the registered function of the #NSK2HDI_CaPIDProxy_SetSecondaryStream type */
	NSK2HDI_eINDEX_FUNC_CAPIDPROXY_REMOVESECONDARYSTREAM,					 /*!< @brief ID of the registered function of the #NSK2HDI_CaPIDProxy_RemoveSecondaryStream type */
	NSK2HDI_eINDEX_FUNC_M2MTABLEDEVICE_OPEN, 								 /*!< @brief ID of the registered function of the #NSK2HDI_M2MTableDevice_Open type */
	NSK2HDI_eINDEX_FUNC_M2MTABLEDEVICE_CLOSE,								 /*!< @brief ID of the registered function of the #NSK2HDI_M2MTableDevice_Close type */
	NSK2HDI_eINDEX_FUNC_M2MTABLEDEVICE_ENUMERATECHILDREN,					 /*!< @brief ID of the registered function of the #NSK2HDI_M2MTableDevice_EnumerateChildren type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELGROUPDEVICE_OPEN,							 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelGroupDevice_Open type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELGROUPDEVICE_CLOSE, 						 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelGroupDevice_Close type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELGROUPDEVICE_GETPROPERTIES, 				 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelGroupDevice_GetProperties type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_OPEN,								 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelDevice_Open type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_CLOSE,								 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelDevice_Close type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_CONFIGURE,							 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelDevice_Configure type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_WRITETM2MKEY,						 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelDevice_WriteM2MKey type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_NSKWRITETM2MKEY,					 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelDevice_NSKWriteM2MKey type */
	NSK2HDI_eINDEX_FUNC_M2MCHANNELDEVICE_GETCOOKIE,							 /*!< @brief ID of the registered function of the #NSK2HDI_M2MChannelDevice_GetCookie type */
	NSK2HDI_eINDEX_FUNC_DMADEVICE_OPEN,										 /*!< @brief ID of the registered function of the #NSK2HDI_DMADevice_Open type */
	NSK2HDI_eINDEX_FUNC_DMADEVICE_CLOSE, 									 /*!< @brief ID of the registered function of the #NSK2HDI_DMADevice_Close type */
	NSK2HDI_eINDEX_FUNC_DMADEVICE_GETPROPERTIES, 							 /*!< @brief ID of the registered function of the #NSK2HDI_DMADevice_GetProperties type */
	NSK2HDI_eINDEX_FUNC_DMADEVICE_WRITEDATA, 								 /*!< @brief ID of the registered function of the #NSK2HDI_DMADevice_WriteData type */
#endif	
	NSK2HDI_eINDEX_FUNC_MAX
}NSK2HDI_eINDEX_FUNC;

NSK2HDI_STATUS NSK2HDI_CaMasterDevice_Init (void);
NSK2HDI_STATUS NSK2HDI_CaMasterDevice_UnInit (void);



typedef enum NSK2HDI_EsaCode_e
{
    NSK2HDI_EsaCode_eAes        			= 0,
    NSK2HDI_EsaCode_eDvbCsa2        		= 1,
    NSK2HDI_EsaCode_eDes        			= 2,
    NSK2HDI_EsaCode_e3Des       			= 3,
    NSK2HDI_EsaCode_eMulti2     			= 4,
    NSK2HDI_EsaCode_eDvbCsa2Conformance     = 5,
    NSK2HDI_EsaCode_eDvbCsa3        		= 6

}NSK2HDI_EsaCode_e;

typedef enum NSK2HDI_EsaSubSelectCode_e
{
    NSK2HDI_EsaSubSelectCode_eLSACBCMDI     	= 0,
    NSK2HDI_EsaSubSelectCode_eSYNAMEDIAAES     	= 1,
    NSK2HDI_EsaSubSelectCode_eA3     			= 2,
    NSK2HDI_EsaSubSelectCode_eAESECBClearTail   = 3,
    NSK2HDI_EsaSubSelectCode_eAESCBCCIPlus   	= 4,
    NSK2HDI_EsaSubSelectCode_eReserved5			= 5,
    NSK2HDI_EsaSubSelectCode_eOther				= 6,
    NSK2HDI_EsaSubSelectCode_eAny				= 7

}NSK2HDI_EsaSubSelectCode_e;

typedef enum NSK2HDI_InlineCode_e
{
    NSK2HDI_InlineCode_eLSACBCMDI_MSC4        		= 0,
    NSK2HDI_InlineCode_eLSACBCMDI_MSC18        		= 1,
    NSK2HDI_InlineCode_eLSACBCMDD_MSC4        		= 2,
    NSK2HDI_InlineCode_eLSACBCMDD_MSC18        		= 3,
    NSK2HDI_InlineCode_eLSARCBCMDI        			= 4,
    NSK2HDI_InlineCode_eLSARCBCMDD        			= 6,
    NSK2HDI_InlineCode_eAESECB_MSC12_18				= 8,
    NSK2HDI_InlineCode_eAESECB_MSC28_2				= 9,
    NSK2HDI_InlineCode_eAESECBClearTail				= 0xC

}NSK2HDI_InlineCode_e;

/*
typedef enum NSK2HDI_M2MCode_e
{
    NSK2HDI_M2MCode_eAes        			= 0,
    NSK2HDI_M2MCode_eDes        			= 1,
    NSK2HDI_M2MCode_e3Des       			= 2,
    NSK2HDI_M2MCode_eM6        				= 3

}NSK2HDI_M2MCode_e;

typedef enum NSK2HDI_M2MSubSelectCode_e
{
    NSK2HDI_M2MSubSelectCode_eECB        			= 0,
    NSK2HDI_M2MSubSelectCode_eCBC        			= 1,
    NSK2HDI_M2MSubSelectCode_eCTR        			= 2,
    NSK2HDI_M2MSubSelectCode_eReserved3        		= 3,
    NSK2HDI_M2MSubSelectCode_eReserved4        		= 4,
    NSK2HDI_M2MSubSelectCode_eReserved5        		= 5,
    NSK2HDI_M2MSubSelectCode_eReserved6        		= 6,
    NSK2HDI_M2MSubSelectCode_eAny        			= 7

}NSK2HDI_M2MSubSelectCode_e;



typedef enum NSK2HDI_eALGORITHM
{
	NSK2HDI_eALGORITHM_MIN = 99,
	NSK2HDI_eALGORITHM_DVB_CSA2  = 100,
	NSK2HDI_eALGORITHM_DVB_CSA2_CONFORMANCE = 101,
	NSK2HDI_eALGORITHM_DVB_CSA3 = 102,
	NSK2HDI_eALGORITHM_CPCM_LSA_MDI_CBC = 103,
	NSK2HDI_eALGORITHM_CPCM_LSA_MDI_RCBC = 104,
	NSK2HDI_eALGORITHM_CPCM_LSA_MDD_CBC = 105,
	NSK2HDI_eALGORITHM_CPCM_LSA_MDD_RCBC = 106,
	NSK2HDI_eALGORITHM_SYNAMEDIA_AES = 107,
	NSK2HDI_eALGORITHM_AES_ECB_CLEARTAIL = 108,
	NSK2HDI_eALGORITHM_CIPLUS_AES = 109,
	NSK2HDI_eALGORITHM_SCTE41_DES = 110,
	NSK2HDI_eALGORITHM_SCTE52_DES = 111,
	NSK2HDI_eALGORITHM_TDES_ECB_CLEARTAIL = 112,
	NSK2HDI_eALGORITHM_MAX 
}NSK2HDI_eALGORITHM;
*/

#if 0
/*Todo: move this to nsk2hdi_test.h after moving GetPidChannel() and  etc. function */
#define NSK2HDI_TEST_MAX_CAPID 5

typedef enum NSK2HDI_TEST_eSendDeivce
{
	NSK2HDI_TEST_eSendDeivce_LivePlay,
	NSK2HDI_TEST_eSendDeivce_PlayBack,	
}NSK2HDI_TEST_eSendDeivce;

typedef enum NSK2HDI_TEST_eReceiveDevice
{
	NSK2HDI_TEST_eReceiveDevice_Display,
	NSK2HDI_TEST_eReceiveDevice_RaveRecord,	
	NSK2HDI_TEST_eReceiveDevice_MsgFilter, 
}NSK2HDI_TEST_eReceiveDevice;


typedef struct XConnectionSettings {
	NSK2HDI_TEST_eSendDeivce	sendDevice;
	NSK2HDI_TEST_eReceiveDevice	receiveDevice;
} XConnectionSettings;

typedef struct XConn_Handle
{
	XConnectionSettings  settings;
	unsigned int inputBand;
	unsigned int parseBand;
	NSK2HDI_HANDLE  CaPIDProxyHandle[NSK2HDI_TEST_MAX_CAPID];
	unsigned int totalCaPidNum;
	NSK2HDI_HANDLE sendHandle;    /* sendHndle if playback parser band is used  */
	NSK2HDI_HANDLE receiveHandle;    /* sendHndle if playback parser band is used  */
} XConn_Handle_t;
#endif

typedef struct NSK2HDI_CaMasterDeviceSettings
{
	NSK2HDI_DEVICE_ID nextDeviceId;
	NSK2HDI_HANDLE	  registration;
} NSK2HDI_CaMasterDeviceSettings;


#define NSK2HDI_P_BL_MAX_DATA_SIZE  0x800000 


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
NSK2HDI_HANDLE        *CaSoCGroup_handle);
	


/*===========================================================================*/
/** @brief Destroys the specified instance of the CA SoC Group device.
Releases all the resources used by this device instance.

@param[in] CaSoCGroup_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CaSoCGroupDevice_Close ( NSK2HDI_HANDLE CaSoCGroup_handle);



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
                                                                    NSK2HDI_CHILD_DEVICE   *child_device);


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
                                                                            HDINSK2_ENUMERATION_CHANGE_CB_FN cb_routine, 
                                                                            void	                            *cookie);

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
                                                NSK2HDI_HANDLE	    *Otp_handle);


/*===========================================================================*/
/** @brief Destroys the specified instance of the OTP device.
Releases all the resources used by this device instance.

@param[in] Otp_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_OtpDevice_Close (NSK2HDI_HANDLE Otp_handle);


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
	NSK2HDI_STATUS Nsk2hdi_OtpDevice_GetProperties( NSK2HDI_HANDLE	Otp_handle, 
															NDS_ULONG		 request_id, 
															NDS_ULONG		 *desc_size, 
															NDS_UBYTE		 *desc);

/** @}
* End of NSK2HDI_OTP group belonging
*/

/** @addtogroup NSK2HDI_NSK NSK Device
*@{
*/

/*===========================================================================*/
/** @brief Creates an instance of the NSK device and returns its handle to the caller.

@param[in] Nsk_ID - the ID of the NSK device to open as returned by #NSK2HDI_CaSoCGroupDevice_EnumerateChildren function.
@param[out] Nsk_handle - pointer to the device instance handle to be returned to a caller.

@retval #NSK2HDI_STATUS_OK if device instance is created successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if request failed.
*/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Open (NSK2HDI_DEVICE_ID     Nsk_ID, 
                                                NSK2HDI_HANDLE       *Nsk_handle);

/*===========================================================================*/
/** @brief Destroys the specified instance of the NSK device. 
Releases all the resources used by this device instance.

@param[in] Nsk_handle- handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_NskDevice_Close (NSK2HDI_HANDLE Nsk_handle);


/*===========================================================================*/
/** @brief Reads data from registers.

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[in] register_offset - the offset within the device memory map at which to start the read.
@param[in] data_size - number of bytes to read, must be a positive multiple of 4.
@param[out] data - pointer to the buffer receiving the read data.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/

NSK2HDI_STATUS Nsk2hdi_NskDevice_Read8 (NSK2HDI_HANDLE      Nsk_handle, 
                                                NDS_ULONG           register_offset,
                                                NDS_ULONG           data_size,
                                                NDS_UBYTE            *data);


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
NSK2HDI_STATUS Nsk2hdi_NskDevice_Write8 (NSK2HDI_HANDLE     Nsk_handle, 
                                                NDS_ULONG            register_offset,
                                                NDS_ULONG            data_size,
                                                const NDS_UBYTE	    *data);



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
NSK2HDI_STATUS Nsk2hdi_NskDevice_Read32 (NSK2HDI_HANDLE     Nsk_handle, 
                                                NDS_ULONG           register_offset,
                                                NDS_ULONG           data_size,
                                                NDS_ULONG            *data);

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
NSK2HDI_STATUS Nsk2hdi_NskDevice_Write32 (NSK2HDI_HANDLE     Nsk_handle, 
                                                NDS_ULONG           register_offset,
                                                NDS_ULONG           data_size,
                                                const NDS_ULONG	    *data);

/*===========================================================================*/
/** @brief Executes a single command in the NSK.

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[in] command - data to be loaded into the NSK command register.
@param[in] control - data to be loaded into the NSK control register.
@param[in] register_offset - the offset within the device memory map at which to start data loading,must be a multiple of 4.
@param[in] data_size - size of the data to be loaded into the NSK registers. Must be a multiply of 4.
@param[in] data - buffer containing the data to be loaded into the NSK registers.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_NskDevice_ExecuteCmd (NSK2HDI_HANDLE     Nsk_handle,
                                                    NDS_ULONG           command,  
                                                    NDS_ULONG		    control,  
                                                    NDS_ULONG           register_offset,
                                                    NDS_ULONG           data_size,  
                                                    const NDS_UBYTE	    *data);


/*===========================================================================*/
/** @brief Registers the callback function for NSK events.
This method can be called once during the device instance life cycle.

@param[in] Nsk_handle - a handle to the opened NSK device.
@param[out] cb_routine - pointer to the #HDINSK2_NSKEVENT_CB_FN function.
@param[in] cookie -  a pointer that will be returned to the caller when the cb_routine is called.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_NskDevice_RegisterEventCB ( NSK2HDI_HANDLE            Nsk_handle, 
                                                            HDINSK2_NSKEVENT_CB_FN		cb_routine, 
                                                            void						*cookie);

/*===========================================================================*/
/** @brief Sends an acknowledgment signal to the NSK that the NSK chip has finished using the KTE contents.

@param[in] Nsk_handle - a handle to the opened NSK device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_NskDevice_AcknowledgeKte(NSK2HDI_HANDLE Nsk_handle);


/*===========================================================================*/
/** @brief Called to indicate that NSK basic initialization is complete.

@param[in] Nsk_handle - a handle to the opened NSK device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or 
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_NskDevice_BasicInitializationComplete( NSK2HDI_HANDLE Nsk_handle);

/** @}
* End of NSK2HDI_NSK group belonging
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
                                                            NSK2HDI_HANDLE	        *CmChannelTable_handle);

/*===========================================================================*/
/** @brief Destroys the specified instance of the CmChannel Table device.
Releases all the resources used by this device instance.

@param[in] CmChannelTable_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelTableDevice_Close ( NSK2HDI_HANDLE CmChannelTable_handle);

#if 0
/*===========================================================================*/
/** @brief Retrieves the Properties of the CmChannel Table device.
If desc_size is zero, the function is used to retrieve the size of the buffer to be allocated for the properties, only and the desc parameter is ignored.

@param[in] CmChannelTable_handle - a handle to the opened CmChannel Table device.
@param[in] request_id - the ID of the properties retrieval request.See \ref NSK2HDI_CMCHANNELTABLE_REQUEST_IDS for possible values.
@param[in] desc_size - size of the buffer allocated by the caller for the device properties.
@param[out] actual_desc_size - actual size of the device properties returned by the device.
@param[out] desc - pointer to the buffer receiving the device properties.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelTableDevice_GetProperties(   NSK2HDI_HANDLE CmChannelTable_handle, 
                                                                    NDS_ULONG        request_id, 
                                                                    NDS_ULONG        desc_size, 
                                                                    NDS_ULONG        *actual_desc_size, 
                                                                    NDS_UBYTE	      *desc);

#endif
/*===========================================================================*/
/** @brief Enumerates CmChannel Table device children. Retrieves number of children and associated info for each child.
If child_device_num is zero, the function is used to retrieve the number of children only and the child_device parameter is ignored.

@param[in] CmChannelTable_handle - a handle to the opened CmChannel Table device.
@param[in] child_device_num - the number of elements in the child_device array allocated by the caller.
@param[out] actual_child_device_num - the actual number of the CmChannel Table child devices.
@param[out] child_device - array that receives the child info for the CmChannel Table child devices.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/

NSK2HDI_STATUS Nsk2hdi_CmChannelTableDevice_EnumerateChildren( NSK2HDI_HANDLE     CmChannelTable_handle, 
                                                                        NDS_ULONG              *child_device_num, 
                                                                        NSK2HDI_CHILD_DEVICE   *child_device);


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
                                                            NSK2HDI_HANDLE	         *CmChannelGroup_handle);

/*===========================================================================*/
/** @brief Destroys the specified instance of the CmChannel Group device.
Releases all the resources used by this device instance.

@param[in] CmChannelGroup_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelGroupDevice_Close ( NSK2HDI_HANDLE CmChannelGroup_handle);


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

NSK2HDI_STATUS Nsk2hdi_CmChannelGroupDevice_GetProperties(   NSK2HDI_HANDLE CmChannelGroup_handle, 
                                                                    NDS_ULONG        request_id, 
                                                                    NDS_ULONG        *desc_size, 
                                                                    NDS_UBYTE	     *desc);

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
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_Open ( NSK2HDI_DEVICE_ID	CmChannelGroup_ID, 
                                                    NSK2HDI_HANDLE	*CmChannel_handle);


/*===========================================================================*/
/** @brief Destroys the specified instance of the CmChannel device.
Releases all the resources used by this device instance.

@param[in] CmChannel_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_Close( NSK2HDI_HANDLE CmChannel_handle);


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
                                                        const NDS_UBYTE   *lsa_desc);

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
																const NDS_UBYTE 	   *lsa_desc);

/*===========================================================================*/
/** @brief Disables scrambling and descrambling for the selected CmChannel

@param[in] CmChannel_handle - a handle to the opened CmChannel device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_InvalidateKeys(NSK2HDI_HANDLE CmChannel_handle);


/*===========================================================================*/
/** @brief Retrieves the cookie associated with CmChannel device.

@param[in] CmChannel_handle - a handle to the opened CmChannel device.
@param[out] cookie - pointer to the variable receiving the device cookie.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CmChannelDevice_GetCookie(NSK2HDI_HANDLE	        CmChannel_handle,
                                                        void 		            **cookie);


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
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_Open (NDS_ULONG	xconn, NSK2HDI_HANDLE  *CaPIDProxy_handle);

/*===========================================================================*/
/** @brief Destroys the specified instance of the CaPIDProxy device.
Releases all the resources used by this device instance.

@param[in] CaPIDProxy_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_Close (NSK2HDI_HANDLE CaPIDProxy_handle);

/*===========================================================================*/
/** @brief Sets the PID of the elementary stream for the CaPIDProxy device.

@param[in] CaPIDProxy_handle - a handle to the opened CaPIDProxy device.
@param[in] es_pid - primary elementary stream PID.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_SetPrimaryStreamPID(  NSK2HDI_HANDLE  CaPIDProxy_handle, 
                                                                NDS_ULONG       es_pid);


/*===========================================================================*/
/** @brief Sets the CmChannel associated with primary elementary stream for the CaPIDProxy device.

@param[in] CaPIDProxy_handle - a handle to the opened CaPIDProxy device.
@param[in] CmChannel_cookie - a cookie associated with theCmChannel device to be used with the primary stream.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_SetPrimaryStreamCmChannel(NSK2HDI_HANDLE  CaPIDProxy_handle, 
                                                                    void            *CmChannel_cookie) ;


/*===========================================================================*/
/** @brief Removes the CmChannel associated with primary elementary stream for the CaPIDProxy device.

@param[in] CaPIDProxy_handle - a handle to the opened CaPIDProxy device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_RemovePrimaryStream(NSK2HDI_HANDLE  CaPIDProxy_handle);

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
                                                            NDS_ULONG        merge_mode);


/*===========================================================================*/
/** @brief Removes secondary elementary stream from the CaPIDProxy device.

@param[in] CaPIDProxy_handle - a handle to the opened CaPIDProxy device.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_CaPIDProxy_RemoveSecondaryStream(NSK2HDI_HANDLE  CaPIDProxy_handle);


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
                                                      NSK2HDI_HANDLE	   *M2MTable_handle);

/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel Table device.
Releases all the resources used by this device instance.

@param[in] M2MTable_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MTableDevice_Close ( NSK2HDI_HANDLE M2MTable_handle);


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
                                                                     NSK2HDI_CHILD_DEVICE   *child_device);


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
                                                            NSK2HDI_HANDLE	       *M2MChannelGroup_handle);

/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel Group device.
Releases all the resources used by this device instance.

@param[in] M2MChannelGroup_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelGroupDevice_Close ( NSK2HDI_HANDLE M2MChannelGroup_handle);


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
NSK2HDI_STATUS Nsk2hdi_M2MChannelGroupDevice_GetProperties(  NSK2HDI_HANDLE M2MChannelGroup_handle, 
                                                                    NDS_ULONG        request_id, 
                                                                    NDS_ULONG        *desc_size, 
                                                                    NDS_UBYTE	     *desc);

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
                                                        NSK2HDI_HANDLE	    *M2MChannel_handle);


/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel device.
Releases all the resources used by this device instance.

@param[in] M2MChannel_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_Close( NSK2HDI_HANDLE M2MChannel_handle);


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
                                                          const NDS_UBYTE	*desc);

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
                                                         const NDS_UBYTE		*desc);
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
                                                         const NDS_UBYTE		*desc);
/*===========================================================================*/
/** @brief Retrieves the cookie associated with M2MChannel device.

@param[in] M2MChannel_handle - a handle to the opened M2MChannel device.
@param[out] cookie - pointer to the variable receiving the device cookie.

@retval #NSK2HDI_STATUS_OK if the operation completed successfully or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #NSK2HDI_STATUS_FAILED if the operation failed.
*/
NSK2HDI_STATUS Nsk2hdi_M2MChannelDevice_GetCookie(NSK2HDI_HANDLE		 	M2MChannel_handle,
                                                           void 		            **cookie);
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
NSK2HDI_STATUS Nsk2hdi_DMADevice_Open (  NSK2HDI_DEVICE_ID	DMA_ID, 
                                                  NSK2HDI_HANDLE	*DMA_handle);


/*===========================================================================*/
/** @brief Destroys the specified instance of the M2MChannel device.
Releases all the resources used by this device instance.

@param[in] DMA_handle - handle of the device instance to be destroyed.

@retval #NSK2HDI_STATUS_OK if the device instance was destroyed or
@retval #NSK2HDI_STATUS_INVALID_REQUEST if an invalid device handle was passed.
*/
NSK2HDI_STATUS Nsk2hdi_DMADevice_Close( NSK2HDI_HANDLE DMA_handle);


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
                                                   NDS_UBYTE	     *desc);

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
NSK2HDI_STATUS Nsk2hdi_DMADevice_WriteData(
	                                            NSK2HDI_HANDLE   	DMA_handle,
	                                            void        		*M2MChannel_cookie,
	                                            NDS_ULONG        	desc_size,
	                                            const NDS_UBYTE 	*desc,
                                                NDS_ULONG         data_size,
                                                NDS_UBYTE         *in_data,
                                                NDS_UBYTE         *out_data);

/** @}
* End of NSK2HDI_CA_DEVICES group belonging
*/



#ifdef __cplusplus
} /* extern "C" */
#endif

#endif

