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

#include "nsk2hdi_test_func.h"

#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include "nexus_parser_band.h"
#include "nexus_nsk2hdx.h"

#define print_log printf
#define fatal_log printf 

NSK2HDI_TEST_Device_t gDevice;

NSK2HDI_HANDLE	gNskhandle ;


BDBG_MODULE(nsk2hdi);
#define BDBG_MSG(x) printf x

#if 0
NSK2HDI_TEST_STATUS Nsk2hdi_AddPid(NDS_ULONG xconn,NDS_ULONG pid,bool bDescrambler,NDS_ULONG *pidChannelNum)
{
	NEXUS_PidChannelStatus pidStatus;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	unsigned int i;

	/*NSK2HDI_Test_AllocatePidChannel() will check if PID hase been allocated before. 
		If allocated before, the used Pid entry index will return ;
		Otherwise, a new Pid Channel will be allocated and return its Pid entry index */
	i = NSK2HDI_Test_AllocatePidChannel(hXConn,pid,NSK2HDI_TEST_PidUsage_eUnknown,bDescrambler);
	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
		return NSK2HDI_TEST_STATUS_FAILED;
	}	

	NEXUS_PidChannel_GetStatus ( hXConn->pidInfo[i].hPidCh , &pidStatus);
	*pidChannelNum = pidStatus.pidChannelIndex;
	
	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS Nsk2hdi_RemovePid(NDS_ULONG xconn,NDS_ULONG pid,bool bDescrambler  )
{
	return NSK2HDI_Test_FreePidChannel(xconn,pid,NSK2HDI_TEST_PidUsage_eUnknown,bDescrambler);
}
#endif

NSK2HDI_TEST_STATUS NSK2HDI_Test_CreateFuncTable(NSK2HDI_VTABLE *vtable)
{
    int i;

	printf("CreateVtable::start");

    for(i = 0; i < (int)vtable->num_vfunctions; i++)
    {
        switch(vtable->vfunction[i].id)
        {
        case NSK2HDI_CASOCGROUPDEVICE_OPEN_FUNC_ID:
            gDevice.vTable.SoC_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CASOCGROUPDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.SoC_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CASOCGROUPDEVICE_ENUMERATECHILDREN_FUNC_ID:
            gDevice.vTable.SoC_EnumerateChildren = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CASOCGROUPDEVICE_REGISTERENUMERATIONCHANGECB_FUNC_ID:
            gDevice.vTable.SoC_RegisterEnumerationChangeCB = vtable->vfunction[i].func;
            break;

        case NSK2HDI_OTPDEVICE_OPEN_FUNC_ID:
            gDevice.vTable.Otp_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_OTPDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.Otp_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_OTPDEVICE_GETPROPERTIES_FUNC_ID:
            gDevice.vTable.Otp_GetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_OPEN_FUNC_ID:
            gDevice.vTable.Nsk_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.Nsk_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_READ8_FUNC_ID:
            gDevice.vTable.Nsk_Read8 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_WRITE8_FUNC_ID:
            gDevice.vTable.Nsk_Write8 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_READ32_FUNC_ID:
            gDevice.vTable.Nsk_Read32 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_WRITE32_FUNC_ID:
            gDevice.vTable.Nsk_Write32 = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_EXECUTECMD_FUNC_ID:
            gDevice.vTable.Nsk_ExecuteCmd = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_REGISTEREVENTCB_FUNC_ID:
            gDevice.vTable.Nsk_RegisterEventCB = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_ACKNOWLEDGEKTE_FUNC_ID:
            gDevice.vTable.Nsk_AcknowledgeKte = vtable->vfunction[i].func;
            break;

        case NSK2HDI_NSKDEVICE_BASICINITIALIZATIONCOMPLETE_FUNC_ID:
            gDevice.vTable.Nsk_BasicInitializationComplete = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELTABLEDEVICE_OPEN_FUNC_ID:
            gDevice.vTable.CmT_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELTABLEDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.CmT_Close = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CMCHANNELGROUPDEVICE_OPEN_FUNC_ID:
			gDevice.vTable.CmT_GroupDeviceOpen = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CMCHANNELGROUPDEVICE_CLOSE_FUNC_ID:
			gDevice.vTable.CmT_GroupDeviceClose = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CMCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID:
			gDevice.vTable.CmT_GroupDeviceGetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID:
            gDevice.vTable.CmT_EnumerateChildren = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_OPEN_FUNC_ID:
            gDevice.vTable.CaPP_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_CLOSE_FUNC_ID:
            gDevice.vTable.CaPP_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMPID_FUNC_ID:
            gDevice.vTable.CaPP_SetPrimaryStreamPID = vtable->vfunction[i].func;
            break;

		case NSK2HDI_CAPIDPROXY_SETPRIMARYSTREAMCMCHANNEL_FUNC_ID:
            gDevice.vTable.CaPP_SetPrimaryStreamCmChannel = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_REMOVEPRIMARYSTREAMCMCHANNEL_FUNC_ID:
            gDevice.vTable.CaPP_RemovePrimaryStreamCmChannel = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_SETSECONDARYSTREAM_FUNC_ID:
            gDevice.vTable.CaPP_SetSecondaryStream = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CAPIDPROXY_REMOVESECONDARYSTREAM_FUNC_ID:
            gDevice.vTable.CaPP_RemoveSecondaryStream = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_OPEN_FUNC_ID:
            gDevice.vTable.CmC_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.CmC_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_CONFIGURE_FUNC_ID:
            gDevice.vTable.CmC_Configure = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_WRITETRANSPORTKEY_FUNC_ID:
            gDevice.vTable.CmC_WriteTransportKey = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_INVALIDATEKEYS_FUNC_ID:
            gDevice.vTable.CmC_InvalidateKeys = vtable->vfunction[i].func;
            break;

        case NSK2HDI_CMCHANNELDEVICE_GETCOOKIE_FUNC_ID:
            gDevice.vTable.CmC_GetCookie = vtable->vfunction[i].func;
            break;
			
        case NSK2HDI_M2MTABLEDEVICE_OPEN_FUNC_ID: 
            gDevice.vTable.M2m_TableDevice_Open = vtable->vfunction[i].func;
            break;
        
        case NSK2HDI_M2MTABLEDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.M2m_TableDevice_Close = vtable->vfunction[i].func;
            break;
    
        case NSK2HDI_M2MTABLEDEVICE_ENUMERATECHILDREN_FUNC_ID:
            gDevice.vTable.M2m_TableDevice_EnumerateChildren = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELGROUPDEVICE_OPEN_FUNC_ID:
            gDevice.vTable.M2m_ChannelGroupDevice_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELGROUPDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.M2m_ChannelGroupDevice_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELGROUPDEVICE_GETPROPERTIES_FUNC_ID:
            gDevice.vTable.M2m_ChannelGroupDevice_GetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_OPEN_FUNC_ID:
            gDevice.vTable.M2m_ChannelDevice_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.M2m_ChannelDevice_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_CONFIGURE_FUNC_ID:
            gDevice.vTable.M2m_ChannelDevice_Configure = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_WRITETM2MKEY_FUNC_ID:
            gDevice.vTable.M2m_ChannelDevice_WriteM2MKey = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_NSKWRITETM2MKEY_FUNC_ID:
            gDevice.vTable.M2m_ChannelDevice_NSKWriteM2MKey = vtable->vfunction[i].func;
            break;

        case NSK2HDI_M2MCHANNELDEVICE_GETCOOKIE_FUNC_ID:
            gDevice.vTable.M2m_ChannelDevice_GetCookie = vtable->vfunction[i].func;
            break;
    
        case NSK2HDI_DMADEVICE_OPEN_FUNC_ID:
            gDevice.vTable.Dma_Device_Open = vtable->vfunction[i].func;
            break;

        case NSK2HDI_DMADEVICE_CLOSE_FUNC_ID:
            gDevice.vTable.Dma_Device_Close = vtable->vfunction[i].func;
            break;

        case NSK2HDI_DMADEVICE_GETPROPERTIES_FUNC_ID:
            gDevice.vTable.Dma_Device_GetProperties = vtable->vfunction[i].func;
            break;

        case NSK2HDI_DMADEVICE_WRITEDATA_FUNC_ID:
            gDevice.vTable.Dma_Device_WriteData = vtable->vfunction[i].func;
            break;
            
        }/*switch*/
    }/*for*/

	return NSK2HDI_TEST_STATUS_OK;

}/*CreateVtable*/

NSK2HDI_TEST_STATUS  NSK2HDI_Test_CmTable_Open(NSK2HDI_TEST_Device_t *inHandle)
{
		unsigned int i;
		
printf ("Step 5 \n");	

/*	b. Set a profile for the CmChannel Table device, enumerate the CmChannel Tables and open them.	*/
		/*Open Transport CmChannel Table Devie*/
		NSK2HDI_TEST_CALL(gDevice.vTable.CmT_Open (  0 , &inHandle->CmChannelTable_handle));

		inHandle->CmChGroupNum = NSK2HDI_TEST_MAX_KEYSLOT_TYPE;
		NSK2HDI_TEST_CALL(gDevice.vTable.CmT_EnumerateChildren( inHandle->CmChannelTable_handle , 
														&inHandle->CmChGroupNum, 
														inHandle->CmChGroup));
		
		for ( i = 0 ; i < inHandle->CmChGroupNum ; i++ ) {
			BDBG_MSG(("inHandle->CmChGroup[%d].device_id = %ld \n",i, inHandle->CmChGroup[i].device_id ));
			NSK2HDI_TEST_CALL(gDevice.vTable.CmT_GroupDeviceOpen(  inHandle->CmChGroup[i].device_id , &inHandle->CmChGroup_handle[i]));		
		}	
			
	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS	NSK2HDI_Test_CmTable_Close(NSK2HDI_TEST_Device_t *inHandle)
{
		unsigned int i;
		
		BDBG_MSG(("At line %d of %s inHandle->CmChGroupNum = %ld \n", __LINE__,__FILE__,inHandle->CmChGroupNum)); 

		for ( i = 0 ; i < inHandle->CmChGroupNum ; i++ )
			NSK2HDI_TEST_CALL(gDevice.vTable.CmT_GroupDeviceClose (inHandle->CmChGroup_handle[i]));		

		BDBG_MSG(("At line %d of %s \n", __LINE__,__FILE__)); 


		/*Close Transport CmChannel Table Devie*/
		NSK2HDI_TEST_CALL(gDevice.vTable.CmT_Close ( inHandle->CmChannelTable_handle));
		
		return NSK2HDI_TEST_STATUS_OK;
}


NSK2HDI_TEST_STATUS  NSK2HDI_Test_Nsk2_Open(NSK2HDI_TEST_Device_t *inHandle , const char *nskImageFile)
{
		unsigned int i;
		NSK2HDI_VTABLE vTable;
		NSK2HDI_DEVICE_ID rootDeviceId = 0; 

		/*Open SOC Device*/
		NSK2HDI_TEST_CALL(gDevice.vTable.SoC_Open ( 0 , &inHandle->CaSoCGroup_handle));
		
printf ("Step 2 \n");	
		/*Open NSK Device*/
		NSK2HDI_TEST_CALL(gDevice.vTable.Nsk_Open ( 0 , &inHandle->Nsk_handle));

		/* Setup R Region */
		#if 0
		inHandle->rRegionSize = 16 * 1024; /*  BXPT_MessageBufferSize_e16kB  */
		inHandle->rRegionStart = ( uint32_t ) BMEM_AllocAligned( inHandle->hMem , inHandle->rRegionSize, 10, 0 ); 
		#endif 
/*		
	 	NSK2Test_SetUp_RG_Region( inHandle->rRegionStart , inHandle->rRegionStart + inHandle->rRegionSize );	
*/	 	

#if 1
printf ("Step 3 \n");	
			
		/*NSK2 Initialization */
		NSK2Test_NskInit(inHandle->Nsk_handle,nskImageFile);

printf ("Step 4 \n");	

		/* Confirm BasicInitialization Complete */
		gDevice.vTable.Nsk_BasicInitializationComplete( inHandle->Nsk_handle,NSK2HDI_INITIALIZATION_STAGE_ONE);
#endif		

	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS  NSK2HDI_Test_M2mTable_Open(NSK2HDI_TEST_Device_t *inHandle)
{
printf ("Step 5 \n");	

/*	b. Set a profile for the CmChannel Table device, enumerate the CmChannel Tables and open them.	*/
		/*Open Transport CmChannel Table Devie*/
		NSK2HDI_TEST_CALL(gDevice.vTable.M2m_TableDevice_Open(  0 , &inHandle->M2mChannelTable_handle));

/*
		NSK2HDI_TEST_CALL(gDevice.vTable.M2m_TableDevice_EnumerateChildren( inHandle->CmChannelTable_handle , 
														&inHandle->CmChGroupNum, 
														inHandle->CmChGroup));
*/		

		NSK2HDI_TEST_CALL(gDevice.vTable.M2m_ChannelGroupDevice_Open(  0 , &inHandle->M2mChGroup_handle ));		
			
	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS  NSK2HDI_Test_M2mTable_Close(NSK2HDI_TEST_Device_t *inHandle)
{
		
		NSK2HDI_TEST_CALL(gDevice.vTable.M2m_ChannelGroupDevice_Close (inHandle->M2mChGroup_handle));		

		BDBG_MSG(("At line %d of %s \n", __LINE__,__FILE__)); 

		/*Close Transport CmChannel Table Devie*/
		NSK2HDI_TEST_CALL(gDevice.vTable.M2m_TableDevice_Close ( inHandle->M2mChannelTable_handle));

		return NSK2HDI_TEST_STATUS_OK;
}		


NSK2HDI_TEST_STATUS  NSK2HDI_Test_Nsk2_Close(NSK2HDI_TEST_Device_t *inHandle)
{
		BDBG_MSG(("At line %d of %s \n", __LINE__,__FILE__)); 

		/*Close NSK Device*/
		NSK2HDI_TEST_CALL(gDevice.vTable.Nsk_Close (inHandle->Nsk_handle));	
		
		BDBG_MSG(("At line %d of %s \n", __LINE__,__FILE__)); 

		/*Close SOC Device*/
		NSK2HDI_TEST_CALL(gDevice.vTable.SoC_Close ( inHandle->CaSoCGroup_handle));
		
		BDBG_MSG(("At line %d of %s \n", __LINE__,__FILE__)); 
		
		return NSK2HDI_TEST_STATUS_OK;
}

#if 0
NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_GetDefaultSettings(XConnSettings_t *pSettings)
{
	BKNI_Memset(pSettings, 0, sizeof(*pSettings));

	pSettings->ioChType = NSK2HDI_TEST_IoType_eLivePlay;

	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_Open(
	NDS_ULONG *pXconnection,
	XConnSettings_t *pSettings
 )
{
	NSK2HDI_TEST_STATUS errCode = NSK2HDI_TEST_STATUS_OK;
	XConnection_t *xConnHandle ; 

	/* Alloc memory from the system heap */
	if ((xConnHandle = (XConnection_t *) BKNI_Malloc( sizeof( XConnection_t))) == NULL) {
		/* wrap initially detected error code */
		errCode = NSK2HDI_TEST_STATUS_OUT_OF_MEMORY;
		goto NSK2HDI_P_DONE_LABEL;
	}

	BKNI_Memset(xConnHandle, 0, sizeof( XConnection_t ));
	
	xConnHandle->settings = *pSettings ;

	*pXconnection = (NDS_ULONG)xConnHandle;
	
NSK2HDI_P_DONE_LABEL:
	return errCode;

}


NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_Close(NDS_ULONG xconnection )
{
	XConnection_t *inHandle = xconnection;
	xconnection = NULL;

	BKNI_Free(inHandle);
	return NSK2HDI_TEST_STATUS_OK;
}
#endif

NDS_STATUS NSK2HDI_Test_DescramblerType(NDS_USHORT algorithm, NSK2HDI_EsaCode_e *esaSelect, NSK2HDI_EsaSubSelectCode_e *esaSubselect)
{

        switch(algorithm) {
            
	        case NSK2HDI_SPROFILE_DVB_CSA2:
	            *esaSelect    = NSK2HDI_EsaCode_eDvbCsa2;
	            *esaSubselect = 0;
	            break;

	        case NSK2HDI_SPROFILE_DVB_CSA_CONFORMANCE:
	            *esaSelect    = NSK2HDI_EsaCode_eDvbCsa2Conformance;
	            *esaSubselect = 0;
	            break;

	        case NSK2HDI_SPROFILE_DVB_CSA3:
	            *esaSelect    = NSK2HDI_EsaCode_eDvbCsa3;
	            *esaSubselect = 0;
	            break;

				
	        case NSK2HDI_SPROFILE_CPCM_LSA_MDI_CBC:
	            *esaSelect    = NSK2HDI_EsaCode_eAes;
	            *esaSubselect = NSK2HDI_EsaSubSelectCode_eLSACBCMDI;
	            break;
				
				
	        case NSK2HDI_SPROFILE_SYNAMEDIA_AES:
	            *esaSelect    = NSK2HDI_EsaCode_eAes;
	            *esaSubselect = NSK2HDI_EsaSubSelectCode_eSYNAMEDIAAES;
	            break;
				
	        case NSK2HDI_SPROFILE_SCTE41_DES:
	            *esaSelect    = NSK2HDI_EsaCode_eDes;
	            *esaSubselect = 0;

	            break;
/*Allen: No done yet !!! Todo: complete all the alogrithms in 3014.h */
	

			default:
				BDBG_ERR(("Algorithm = %d is not supported !\n",algorithm ));
				return NSK2HDI_TEST_STATUS_INVALID_REQUEST; 
	            
	        }        
    
	return NSK2HDI_TEST_STATUS_OK;

}/*HDX_DefineDescramblerType*/


NSK2HDI_TEST_STATUS NSK2HDI_Test_SetSwitches(NDS_ULONG xconnection )
{
		NSK2_KTESwitches_t sNSK2KTESwitches, *pNSK2KTESwitches;
		NSK2HDI_EsaCode_e esaSel;
		NSK2HDI_EsaSubSelectCode_e esaSubsel;
		XConnection_t *hXConn = xconnection;

		NSK2HDI_Test_DescramblerType(hXConn->settings.caAlg ,&esaSel , &esaSubsel );
		
		pNSK2KTESwitches = &sNSK2KTESwitches;
		pNSK2KTESwitches->Switch[0] =
				(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_INPUT_SOURCE_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_LOWER_DESTINATION_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_UPPER_DESTINATION_SHIFT) |
				(hXConn->settings.dvbCsaVar << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_DVBCSA_VAR_SHIFT) |
				(hXConn->settings.permutation << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_PERMUTATION_SHIFT);
		
		pNSK2KTESwitches->Switch[1] =
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_MODIFYXRC_SHIFT) |
				(esaSubsel << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SUB_SELECT_SHIFT) |
				(esaSel << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SELECT_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_S_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_D_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_LOWER_SHIFT) |
				(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_LOWER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_LOWER_SHIFT) |
				(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_LOWER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_UPPER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_UPPER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_UPPER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_UPPER_SHIFT);
		
		pNSK2KTESwitches->Switch[2] = 0x00000000;
		NSK2_SetKTESwitches(pNSK2KTESwitches);

	return NSK2HDI_TEST_STATUS_OK;

}


NSK2HDI_TEST_STATUS NSK2HDI_Test_LoadCW(
	NDS_ULONG 			xconn,
	NSK2HDI_HANDLE  	Nsk_handle,
	NSK2HDI_HANDLE  	CmChannel_handle, 
    NDS_UBYTE          	scb_in, 
    NDS_UBYTE          	scb_out, 
    NDS_UBYTE			cwSize,
    const NDS_UBYTE		*pCW )
{
		NSK2_InjectCW_t injectCW;
		int i;

		if ( cwSize != 8 && cwSize != 16 )
			return NSK2HDI_TEST_STATUS_INVALID_REQUEST;

		BKNI_Memset(&injectCW, 0, sizeof( NSK2_InjectCW_t ));
	
printf ("Step 12 \n");	
/*	h. Cause NSK to output transport mode KTE									*/
		/*NSK2 Load CW and Switches */
		for ( i = 0 ; i < cwSize / 4 ; i++ )
			injectCW.NSK2_InjectCW_CAKeyData[i] =   (*(pCW + 4*i )   << 24 )|
													(*(pCW + 4*i + 1) << 16)|
													(*(pCW + 4*i + 2) << 8 )|
													(*(pCW + 4*i + 3) );


		for ( i = 0 ; i < 4 ; i++ )
			printf("injectCW.NSK2_InjectCW_CAKeyData = 0x%08x \n", injectCW.NSK2_InjectCW_CAKeyData[i] );

		NSK2_InjectCW (&injectCW);
#if 0
		NSK2HDI_Test_SetSwitches(xconn);
#else
{
		NSK2_KTESwitches_t sNSK2KTESwitches, *pNSK2KTESwitches;
		
		pNSK2KTESwitches = &sNSK2KTESwitches;
		pNSK2KTESwitches->Switch[0] =
				(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_INPUT_SOURCE_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_LOWER_DESTINATION_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_UPPER_DESTINATION_SHIFT) |
				(1 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_DVBCSA_VAR_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_PERMUTATION_SHIFT);
		
		pNSK2KTESwitches->Switch[1] =
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_MODIFYXRC_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SUB_SELECT_SHIFT) |
				(NSK2HDI_EsaCode_eDvbCsa2 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SELECT_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_S_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_D_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_LOWER_SHIFT) |
				(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_LOWER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_LOWER_SHIFT) |
				(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_LOWER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_UPPER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_UPPER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_UPPER_SHIFT) |
				(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_UPPER_SHIFT);
		
		pNSK2KTESwitches->Switch[2] = 0x00000000;
		NSK2_SetKTESwitches(pNSK2KTESwitches);
}
#endif	
		/*Optional: Alloacate CmChannel Device B */
		/*Optional: Configure CmChannel Device B */
		/*Optional: Add Secondart Pid with CmChannel Device B*/

printf ("Step 13 \n");	
/*	i. Call Nsk2hdi_CmChannelDevice_WriteTransportKey							*/
		/*WriteTransportKey For CmChannel Device A*/
		/*For Even Key */	
#if 1
	Nsk2hdi_CmChannelDevice_WriteTransportKey( CmChannel_handle, 
												1,
											   &scb_in,
											   &scb_out,
											   0, 
											   NULL,
												0, 
												NULL,
												0, 
											   NULL);
#else
		Nsk2hdi_CmChannelDevice_WriteTransportKey( CmChannel_handle, 
                                                   scb_in,
                                                   scb_out,
                                                   0, 
                                                   NULL);
#endif

/*	j. Call Nsk2hdi_NSKDevice_AcknowledgeKte									*/
		/*Acknowledge Kte */
		gDevice.vTable.Nsk_AcknowledgeKte(Nsk_handle);

		return NSK2HDI_TEST_STATUS_OK;

}



void write_reg(unsigned long reg,unsigned long data)
{
	
	gDevice.vTable.Nsk_Write32 (gNskhandle,reg,1,&data);	

	BDBG_MSG(("Write Register (0x%08lx) = 0x%08lx \n", reg, data)); 
	
}

unsigned long read_reg(unsigned long reg)
{
	unsigned long data;

	gDevice.vTable.Nsk_Read32(gNskhandle,reg,1,&data);
		
	BDBG_MSG(("Read Register (0x%08lx) = 0x%08lx \n", reg, data));

	return data;	
}

/*
uint32_t debug_read(uint32_t	RegAddress)
{
	BHSM_DebugReadIO_t	debugReadIO;

	debugReadIO.unRegAddress = RegAddress;

	NSK2HDI_P_CALL(BHSM_DebugRead ( tcHsmHandle, &debugReadIO));
	
	return debugReadIO.unRegValue ;
}

uint32_t debug_write(uint32_t RegAddress,uint32_t RegValue )
{
	BHSM_DebugWriteIO_t debugWriteIO;

	debugWriteIO.unRegAddress = RegAddress ;
	debugWriteIO.unRegValue = RegValue ;

	NSK2HDI_P_CALL(BHSM_DebugWrite ( tcHsmHandle, &debugWriteIO));

	return debugWriteIO.unStatus ;
}	
*/

void CompareKTE(CompareKTE_CmdArgs_t *pCompareKTE_CmdArgs)
{
    unsigned int value;

    print_log("********************************\n");
    print_log("Compare KTE output \n");
    print_log("********************************\n");

/*    Poll_NSK2_Busy( ); */
    value = read_reg( KTESWITCH0_ADDRESS );
    if (value == pCompareKTE_CmdArgs->KTESwitch[0])
    {
        print_log("********************************\n");
        print_log("KTE Switch bit 95-64 matches\n");
        print_log("********************************\n");
    }
    else
    {
        print_log("********************************\n");
        print_log("FAIL : KTE Switch bit 95-64 does not matches, expected 0x%08x, actual 0x%08x\n", pCompareKTE_CmdArgs->KTESwitch[0], value );
        print_log("********************************\n");
    }
    value = read_reg( KTESWITCH1_ADDRESS);
    if (value == pCompareKTE_CmdArgs->KTESwitch[1])
    {
        print_log("********************************\n");
        print_log("KTE Switch bit 63-32 matches\n");
        print_log("********************************\n");
    }
    else
    {
        print_log("********************************\n");
        print_log("FAIL : KTE Switch bit 63-32 does not matches, expected 0x%08x, actual 0x%08x\n", pCompareKTE_CmdArgs->KTESwitch[1], value );
        print_log("********************************\n");
    }
    value = read_reg( KTESWITCH2_ADDRESS );
    if (value == pCompareKTE_CmdArgs->KTESwitch[2])
    {
        print_log("********************************\n");
        print_log("KTE Switch bit 31-0 matches\n");
        print_log("********************************\n");
    }
    else
    {
        print_log("********************************\n");
        print_log("FAIL : KTE Switch bit 31-0 does not matches, expected 0x%08x, actual 0x%08x\n", pCompareKTE_CmdArgs->KTESwitch[2], value );
        print_log("********************************\n");
    }
    return;
}

void CompareGenOut(CompareGenOut_CmdArgs_t *pCompareGenOut_CmdArgs)
{
    unsigned int value;

/*    Poll_NSK2_Busy( ); */
    print_log("********************************\n");
    print_log("Compare GenOut\n");
    print_log("********************************\n");

    value = (read_reg( GENOUT_1_ADDRESS )& 0xFFFF0000) >> 16 ;
    if (value == pCompareGenOut_CmdArgs->GenOut[0])
    {
        print_log("********************************\n");
        print_log("GenOut 37-32 matches\n");
        print_log("********************************\n");
    }
    else
    {
        print_log("********************************\n");
        print_log("FAIL : GenOut 37-32 does not matches, expected 0x%08x, actual 0x%08x\n", pCompareGenOut_CmdArgs->GenOut[0], value );
        print_log("********************************\n");
    }
    value = read_reg( GENOUT_0_ADDRESS ) ;
    if (value == pCompareGenOut_CmdArgs->GenOut[1])
    {
        print_log("********************************\n");
        print_log("GenOut 31-0 matches\n");
        print_log("********************************\n");
    }
    else
    {
        print_log("********************************\n");
        print_log("FAIL : GenOut 31-0 does not matches, expected 0x%08x, actual 0x%08x\n", pCompareGenOut_CmdArgs->GenOut[1], value );
        print_log("********************************\n");
    }
    return;
}

void WriteSFR  (
	unsigned long Addr, 
	unsigned long Data)
{
 /*   Poll_NSK2_Busy( ); */
/*    print_log("********************************\n"); */
    print_log("Writing SFR to NSK2, address 0x%08lx, data 0x%08lx\n",  Addr, Data );
/*    print_log("********************************\n"); */
	gDevice.vTable.Nsk_Write32 (gNskhandle,Addr,1,&Data);	

/*    Poll_NSK2_Busy( ); */
    return;
}

void Compare(
	unsigned int Addr, 
	unsigned int reserved0, 
	unsigned int reserved1, 
	unsigned int mask, 
	unsigned golden)
{
    unsigned int value;

 /*   Poll_NSK2_Busy( ); */
    print_log("********************************\n");
    print_log("Compare NSK2 address 0x%08x\n", Addr);
    print_log("********************************\n");
    value = read_reg( Addr) & mask;
    if (value == golden)
    {
        print_log("PASS Compare NSK2 address 0x%08x\n", Addr);
    }
    else
    {
        print_log("FAIL Compare NSK2 address 0x%08x, golden is 0x%08x, actual 0x%08x\n", Addr, golden, value);
        print_log("ACPU Error register 0x%08x\n", read_reg( 0xFC10));
    }

    return;
}

char * strndup (const char *s, size_t n)
{
  char *result;
  size_t len = strlen (s);

  if (n < len)
    len = n;

  result = (char *) malloc (len + 1);
  if (!result)
    return 0;

  result[len] = '\0';
  return (char *) memcpy (result, s, len);
}

char* substring(const char* str, size_t begin, size_t len)
{
  if (str == 0 || strlen(str) == 0 || strlen(str) < begin || strlen(str) < (begin+len))
    return 0;

  return strndup(str + begin, len);
}


void Load_NSK2_Code(
const char *fn, 
unsigned int Address
)
{
#if 0
    FILE *infile;
    unsigned int Nsk2_Cnt=0;
    char string[1024];
    char*  substr;
    unsigned int value;

    if ( ( infile = fopen(fn, "r") ) == NULL ) { 
        fatal_log("NSK2 Code file: ascii hex file \"%s\" open FAILED!\n",fn);
    }

    print_log ("**********************\n");
    print_log ("Load_NSK2_Code ...\n");
    print_log ("**********************\n");
 /*   Poll_NSK2_Busy(); */
    while ( fgets( string, 1024, infile) != NULL) {
        if (string[0] == ':') { /* this line is NSK2 code */
            substr = substring(string, 9, 8);
            sscanf(substr, "%x", &value);
	        write_reg( Address + 4*(Nsk2_Cnt++), value);
            substr = substring(string, 17, 8);
            sscanf(substr, "%x", &value);
	        write_reg(Address + 4*(Nsk2_Cnt++), value);
            substr = substring(string, 25, 8);
            sscanf(substr, "%x", &value);
	        write_reg( Address + 4*(Nsk2_Cnt++), value);
            substr = substring(string, 33, 8);
            sscanf(substr, "%x", &value);
	        write_reg(Address + 4*(Nsk2_Cnt++), value);
        }
    }
    free(substr); 
/*    Poll_NSK2_Busy(); */
    fclose(infile);
    print_log ("**********************\n");
    print_log ("Load_NSK2_Code Complete\n");
    print_log ("**********************\n");
#else
    print_log ("##################Load_NSK2_Code NOT IMPLEMENTED************\n");
#endif
    return;
}

void CompareIRQ()
{
    if (read_reg( ACPUINTR))
    {
        print_log("CompareIRQ PASS: IRQ verified\n");
    }
    else
    {
        print_log("CompareIRQ FAIL: IRQ not verified\n");
    }

    return;
}

void CompareKTEKey(unsigned int KTEKeyWrdIndex)
{
    unsigned int value;

    value = (read_reg( GENOUT_0_ADDRESS) & 0x001c0000UL) >> 18 ;
    print_log("KTE Destination is 0x%08x\n", value);
/*	
    debug_read(BSP_NSK_STATUS_SECURITY_CPU_KEY_0 - KTEKeyWrdIndex*4);
*/    
    return;
}

void NSK2_InjectCW (NSK2_InjectCW_t *pNSK2_InjectCW )
{
    unsigned int Nsk2_Cnt=0;

    print_log("*****************************\n");
    print_log("Set KTE ESA CW\n");
    print_log("*****************************\n");
	/* ## LoadCW EsaCw  CW__2*/
    /* ## WriteMem ( Address = 0200, Len = 4, Data = CW__2 );*/
    /* WriteMem A 0200 4 CW__2*/
    
    Nsk2_Cnt = 0;
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[0]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[1]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[2]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[3]);

    /* ##CopyCW ( CWAddr = 0200, Destination = 10 );*/
    /* WriteMem A 0000 3 NcpuCommand__2*/
    /* NcpuCommand__2 is : 0x000800020000020002000000*/

    Nsk2_Cnt = 0;
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00080002);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000200);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x02000000);
    /* WriteSFR FC00 00000051*/
    WriteSFR (0x0000fc00, 0x00000051);
    /* ##PreProcessCW ( ExtendedVarID = 0x000000 );*/
    /* WriteMem A 0000 3 NcpuCommand__3*/
    /* NcpuCommand__3 is : 0x000600060000000000000000*/
    Nsk2_Cnt = 0;
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00060006);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000);
    /* WriteSFR FC00 00000051*/
    WriteSFR (0x0000fc00, 0x00000051);
#if 0
    print_log("*****************************\n");
    print_log("Set KTE CPD CW\n");
    print_log("*****************************\n");
    /* ## LoadCW LocalDecCW CW__5*/
    /* ## WriteMem ( Address = 0200, Len = 4, Data = CW__5 );*/
    /* WriteMem A 0200 4 CW__5*/
    Nsk2_Cnt = 0;
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[0]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[1]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[2]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[3]);
    /* ##CopyCW ( CWAddr = 0200, Destination = 00 );*/
    /* WriteMem A 0000 3 NcpuCommand__4*/
    /* NcpuCommand__4 is : 0x000800020000000002000000*/
    Nsk2_Cnt = 0;
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00080002);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x02000000);
    /* WriteSFR FC00 00000051*/
    WriteSFR (0x0000fc00, 0x00000051);

    print_log("*****************************\n");
    print_log("Set KTE CPS/M2M CW\n");
    print_log("*****************************\n");
    /* ## LoadCW LocalEncCW CW__6*/
    /* ## WriteMem ( Address = 0200, Len = 4, Data = CW__6 );*/
    /* WriteMem A 0200 4 CW__6*/
    Nsk2_Cnt = 0;
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[0]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[1]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[2]);
    write_reg( 0x00000200 + 4*(Nsk2_Cnt++), pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[3]);
    /* ##CopyCW ( CWAddr = 0200, Destination = 01 );*/
    /* WriteMem A 0000 3 NcpuCommand__5*/
    /* NcpuCommand__5 is : 0x000800020000010002000000*/
    Nsk2_Cnt = 0;
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00080002);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000100);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x02000000);
    /* WriteSFR FC00 00000051*/
    WriteSFR (0x0000fc00, 0x00000051);
#endif
    return;
}

void NSK2_SetKTESwitches(NSK2_KTESwitches_t *pNSK2KTESwitches)
{
    unsigned int Nsk2_Cnt = 0;

    print_log("*****************************\n");
    print_log("KTE SWITCH 0: 0x%08x\n", pNSK2KTESwitches->Switch[0]);
    print_log("KTE SWITCH 1: 0x%08x\n", pNSK2KTESwitches->Switch[1]);
    print_log("KTE SWITCH 2: 0x%08x\n", pNSK2KTESwitches->Switch[2]);
    print_log("*****************************\n");

	/* ##NWriteSFR ( SFRAddress = KteSwitches1, Len = 4, Data = SWITCHES__1 );*/
	/* WriteMem A 0000 4 NcpuCommand__9*/
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc400000 | ((pNSK2KTESwitches->Switch[2] & 0xFFFF0000) >> 16));
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000 | ((pNSK2KTESwitches->Switch[2] & 0x0000FFFF) << 16));
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);

	/* ##NWriteSFR ( SFRAddress = KteSwitches2, Len = 4, Data = SWITCHES__2 );*/
	/* WriteMem A 0000 4 NcpuCommand__10*/
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc440000 | ((pNSK2KTESwitches->Switch[1] & 0xFFFF0000) >> 16));
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000 | ((pNSK2KTESwitches->Switch[1] & 0x0000FFFF) << 16));
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);

	/* ##NWriteSFR ( SFRAddress = KteSwitches3, Len = 4, Data = SWITCHES__3 );*/
	/* WriteMem A 0000 4 NcpuCommand__11*/
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc480000 | ((pNSK2KTESwitches->Switch[0] & 0xFFFF0000) >> 16));
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000 | ((pNSK2KTESwitches->Switch[0] & 0x0000FFFF) << 16));
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
	
    print_log("*****************************\n");
    print_log("Set KTE Valid = 1\n");
    print_log("*****************************\n");
    Nsk2_Cnt = 0;
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc4c0000);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00010000);
    /* WriteSFR FC00 00000092*/
    WriteSFR (0x0000fc00, 0x00000092);

    return;
}

#if 1
int NSK2TEST_NskLoadKeySwitch()
{
	NSK2_KTESwitches_t sNSK2KTESwitches, *pNSK2KTESwitches;
    NSK2_InjectCW_t sNSK2_InjectCW, *pNSK2_InjectCW; 
	
	pNSK2KTESwitches = &sNSK2KTESwitches;
#if 1	

	pNSK2_InjectCW = &sNSK2_InjectCW;
	
#if 0
	/* ## LoadCW */
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[0] = 0x10111213;
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[1] = 0x14151617;
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[2] = 0x18191a1b;
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[3] = 0x1c1d1e1f;
#else
	/*	UBYTE	ControlWord[] = { 0xbc, 0xfb, 0xb2, 0x69, 0x13, 0xba, 0xbe, 0x8b}; */
		pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[0] = 0xbcfbb269;
		pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[1] = 0x13babe8b;
		pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[2] = 0xbcfbb269;
		pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[3] = 0x13babe8b;
#endif
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[0] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[1] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[2] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[3] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[0] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[1] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[2] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[3] = 0;
	
	NSK2_InjectCW(pNSK2_InjectCW);
#endif

	pNSK2KTESwitches->Switch[0] =
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_INPUT_SOURCE_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_LOWER_DESTINATION_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_UPPER_DESTINATION_SHIFT) |
			(1 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_DVBCSA_VAR_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_PERMUTATION_SHIFT);

	pNSK2KTESwitches->Switch[1] =
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_MODIFYXRC_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SUB_SELECT_SHIFT) |
			(NSK2HDI_EsaCode_eDvbCsa2 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SELECT_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_S_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_D_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_LOWER_SHIFT) |
			(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_LOWER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_LOWER_SHIFT) |
			(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_LOWER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_UPPER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_UPPER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_UPPER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_UPPER_SHIFT);

	pNSK2KTESwitches->Switch[2] = 0x00000000;
	NSK2_SetKTESwitches(pNSK2KTESwitches);

	return NSK2HDI_TEST_STATUS_OK;
	
}

#else

NSK2HDI_TEST_STATUS NSK2TEST_NskLoadKeySwitch(NSK2TEST_DEVICE_t *testHandle)
{
	NSK2_KTESwitches_t sNSK2KTESwitches, *pNSK2KTESwitches;
	NSK2_InjectCW_t sNSK2_InjectCW, *pNSK2_InjectCW;

	pNSK2KTESwitches = &sNSK2KTESwitches;
	pNSK2_InjectCW = &sNSK2_InjectCW;


	/* ## LoadCW */
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[0] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[1] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[2] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CAKeyData[3] = 0;
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[0] = 0x00112233;
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[1] = 0x44556677;
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[2] = 0x8899aabb;
	pNSK2_InjectCW->NSK2_InjectCW_CPDKeyData[3] = 0xccddeeff;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[0] = 0x00112233;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[1] = 0x44556677;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[2] = 0x8899aabb;
	pNSK2_InjectCW->NSK2_InjectCW_CPSM2MKeyData[3] = 0xccddeeff;
	NSK2_InjectCW(pNSK2_InjectCW);
			
	
	/* ## SET KTE Switches */
	pNSK2KTESwitches->Switch[0] =
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_INPUT_SOURCE_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_LOWER_DESTINATION_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_UPPER_DESTINATION_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_DVBCSA_VAR_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_0_TRANSPORT_PERMUTATION_SHIFT);
	pNSK2KTESwitches->Switch[1] =
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_MODIFYXRC_SHIFT) |
			(BPI_NSK_EsaSubSelectCode_eSYNAMEDIAAES << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SUB_SELECT_SHIFT) |
			(BPI_NSK_EsaCode_eAes << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_ESA_SELECT_SHIFT) |
			(BPI_NSK_InlineCode_eLSACBCMDI_MSC4 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_S_SHIFT) |
			(BPI_NSK_InlineCode_eAESECBClearTail << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_LOCALSELECT_D_SHIFT) |
			(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_LOWER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_LOWER_SHIFT) |
			(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_LOWER_SHIFT) |
			(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_LOWER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_A_UPPER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_B_UPPER_SHIFT) |
			(0 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_D_UPPER_SHIFT) |
			(1 << BSP_NSK_STATUS_NSK_SWITCH_1_TRANSPORT_E_UPPER_SHIFT);
	pNSK2KTESwitches->Switch[2] = 0;
	NSK2_SetKTESwitches(pNSK2KTESwitches);

	return NSK2HDI_TEST_STATUS_OK;
}
#endif

/* GenPurpData_Config__1 is : 0x4B4BAE3831495B2D0430B697D349B449B4A87C4A8D849DDE7C3456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef000000000*/
#if 1
unsigned char GenPurpData_Config__1[116] = {
	0x4B, 0x4B, 0xAE, 0x38, 0x31, 0x49, 0x5B, 0x2D, 0x04, 0x30, 0xB6, 0x97,
	0xD3, 0x49, 0xB4, 0x49, 0xB4, 0xA8, 0x7C, 0x4A, 0x8D, 0x84, 0x9D, 0xDE,
	0x7C, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78,
	0x9A, 0xBC, 0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0,
	0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78,
	0x9A, 0xBC, 0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0,
	0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78,
	0x9A, 0xBC, 0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0,
	0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78,
	0x9A, 0xBC, 0xDE, 0xF0, 0x00, 0x00, 0x00, 0x00
};
#else
unsigned long GenPurpData_Config__1[] = {
	0x4b4bae38,
	0x31495b2d,
	0x0430b697,
	0xd349b449,
	0xb4a87c4a,
	0x8d849dde,
	0x7c345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x12345678,
	0x9abcdef0,
	0x00000000,
	};
#endif

/* Config__1_RSAsig is : 0x32B6FFA07E10EAEAC40D7DA51EEF3260BB2BA0127DD8ED24BC95E805740F307A6F94E767113903EFB422F2109E6F11893D088BF5005F95C10097A03CC4BBEF4CE4D816BBA29233136D9DE61830E5D87A0646C6C07E476FA53846EE076EC23E031023CA2C0767CD5EDE968662A14BA4697F96B2CFC4A470C6DF6CD4E84D8A3CBB23D2957FE49A2412BB9FEAA12E60F1F3373AD9243207CFD459FA5A4F37C606B46E1B2196B8EC0F63314029992E00416F3BDA9FC087E7A390AD9A62D5DA09C0DF10C1F742DBDAFB8B9CFD68D92B57D04B1E1CD5F098FA5FA18313CB7CAAFE5153A61C62F41F42FC3351CF83A6B56D639626DED960F6F25191AAB3F8B8FFBA6A68*/
#if 1
unsigned char Config__1_RSAsig[256] = {
	0x32, 0xB6, 0xFF, 0xA0, 0x7E, 0x10, 0xEA, 0xEA, 0xC4, 0x0D, 0x7D, 0xA5,
	0x1E, 0xEF, 0x32, 0x60, 0xBB, 0x2B, 0xA0, 0x12, 0x7D, 0xD8, 0xED, 0x24,
	0xBC, 0x95, 0xE8, 0x05, 0x74, 0x0F, 0x30, 0x7A, 0x6F, 0x94, 0xE7, 0x67,
	0x11, 0x39, 0x03, 0xEF, 0xB4, 0x22, 0xF2, 0x10, 0x9E, 0x6F, 0x11, 0x89,
	0x3D, 0x08, 0x8B, 0xF5, 0x00, 0x5F, 0x95, 0xC1, 0x00, 0x97, 0xA0, 0x3C,
	0xC4, 0xBB, 0xEF, 0x4C, 0xE4, 0xD8, 0x16, 0xBB, 0xA2, 0x92, 0x33, 0x13,
	0x6D, 0x9D, 0xE6, 0x18, 0x30, 0xE5, 0xD8, 0x7A, 0x06, 0x46, 0xC6, 0xC0,
	0x7E, 0x47, 0x6F, 0xA5, 0x38, 0x46, 0xEE, 0x07, 0x6E, 0xC2, 0x3E, 0x03,
	0x10, 0x23, 0xCA, 0x2C, 0x07, 0x67, 0xCD, 0x5E, 0xDE, 0x96, 0x86, 0x62,
	0xA1, 0x4B, 0xA4, 0x69, 0x7F, 0x96, 0xB2, 0xCF, 0xC4, 0xA4, 0x70, 0xC6,
	0xDF, 0x6C, 0xD4, 0xE8, 0x4D, 0x8A, 0x3C, 0xBB, 0x23, 0xD2, 0x95, 0x7F,
	0xE4, 0x9A, 0x24, 0x12, 0xBB, 0x9F, 0xEA, 0xA1, 0x2E, 0x60, 0xF1, 0xF3,
	0x37, 0x3A, 0xD9, 0x24, 0x32, 0x07, 0xCF, 0xD4, 0x59, 0xFA, 0x5A, 0x4F,
	0x37, 0xC6, 0x06, 0xB4, 0x6E, 0x1B, 0x21, 0x96, 0xB8, 0xEC, 0x0F, 0x63,
	0x31, 0x40, 0x29, 0x99, 0x2E, 0x00, 0x41, 0x6F, 0x3B, 0xDA, 0x9F, 0xC0,
	0x87, 0xE7, 0xA3, 0x90, 0xAD, 0x9A, 0x62, 0xD5, 0xDA, 0x09, 0xC0, 0xDF,
	0x10, 0xC1, 0xF7, 0x42, 0xDB, 0xDA, 0xFB, 0x8B, 0x9C, 0xFD, 0x68, 0xD9,
	0x2B, 0x57, 0xD0, 0x4B, 0x1E, 0x1C, 0xD5, 0xF0, 0x98, 0xFA, 0x5F, 0xA1,
	0x83, 0x13, 0xCB, 0x7C, 0xAA, 0xFE, 0x51, 0x53, 0xA6, 0x1C, 0x62, 0xF4,
	0x1F, 0x42, 0xFC, 0x33, 0x51, 0xCF, 0x83, 0xA6, 0xB5, 0x6D, 0x63, 0x96,
	0x26, 0xDE, 0xD9, 0x60, 0xF6, 0xF2, 0x51, 0x91, 0xAA, 0xB3, 0xF8, 0xB8,
	0xFF, 0xBA, 0x6A, 0x68
};
#else
unsigned long Config__1_RSAsig[] = {
	0x32b6ffa0,
	0x7e10eaea,
	0xc40d7da5,
	0x1eef3260,
	0xbb2ba012,
	0x7dd8ed24,
	0xbc95e805,
	0x740f307a,
	0x6f94e767,
	0x113903ef,
	0xb422f210,
	0x9e6f1189,
	0x3d088bf5,
	0x005f95c1,
	0x0097a03c,
	0xc4bbef4c,
	0xe4d816bb,
	0xa2923313,
	0x6d9de618,
	0x30e5d87a,
	0x0646c6c0,
	0x7e476fa5,
	0x3846ee07,
	0x6ec23e03,
	0x1023ca2c,
	0x0767cd5e,
	0xde968662,
	0xa14ba469,
	0x7f96b2cf,
	0xc4a470c6,
	0xdf6cd4e8,
	0x4d8a3cbb,
	0x23d2957f,
	0xe49a2412,
	0xbb9feaa1,
	0x2e60f1f3,
	0x373ad924,
	0x3207cfd4,
	0x59fa5a4f,
	0x37c606b4,
	0x6e1b2196,
	0xb8ec0f63,
	0x31402999,
	0x2e00416f,
	0x3bda9fc0,
	0x87e7a390,
	0xad9a62d5,
	0xda09c0df,
	0x10c1f742,
	0xdbdafb8b,
	0x9cfd68d9,
	0x2b57d04b,
	0x1e1cd5f0,
	0x98fa5fa1,
	0x8313cb7c,
	0xaafe5153,
	0xa61c62f4,
	0x1f42fc33,
	0x51cf83a6,
	0xb56d6396,
	0x26ded960,
	0xf6f25191,
	0xaab3f8b8,
	0xffba6a68,
	};

#endif



/* NSK2_Init is used to send configuration to NSK2 after NSK is out of reset, to bring test to NSK2 init default configure state */
int NSK2Test_NskInit(NSK2HDI_HANDLE  Nsk_handle, const char * nskImageFile)
{
    unsigned int Nsk2_Cnt=0;

	gNskhandle = Nsk_handle;

/*
    if ((debug_read(BSP_GLB_SECURE_NSK_SW_RESET) & BSP_GLB_SECURE_NSK_SW_RESET_NSK_SW_RST_MASK) == BSP_GLB_SECURE_NSK_SW_RESET_NSK_SW_RST_MASK)
    {
        print_log("*****************************\n");
        print_log("FAIL : NSK2 is in reset, cannot send command to NSK2\n");
        print_log("*****************************\n");
        return;
    }
*/
    
    print_log("*****************************\n");
    print_log("NSK2 Init ... \n");
    print_log("*****************************\n");
	/* ## Pulse rst_n input*/
	/* ## Reset()*/
	/* ColdReset */
	/* ## Mask All interrupts to avoid IRQs*/
	/* ## WriteSFR (AcpuInt,0x80000000);*/
	/* WriteSFR FC08 80000000 */
	WriteSFR (0x0000fc08, 0x80000000);
	/* ## -----------------------------------------------------------------------------*/
	/* ## Load configuration*/
	/* ##*/
	/* ## AskmPreparation (Config__1,IsSymmetric=0,CaVendorId=0x34,OverrideOid=0,KeyIndex=0xA);*/
	/* WriteSFR FC0C 000A0034*/
	WriteSFR (0x0000fc0c, 0x000a0034);
	/* WriteSFR FC00 00000080*/
	WriteSFR (0x0000fc00, 0x00000080);
	/* ## AuthConfig (Config__1,AuthConfig__1 , Config__1_RSAsig , BlockIndex = 0x5);*/
	/* WriteSFR FC0C 14000000 */
	WriteSFR (0x0000fc0c, 0x14000000);
	/* WriteSFR FDF4 46463020 */
	WriteSFR (0x0000fdf4, 0x46463020);
	/* WriteSFR FDF8 891A5000 */
	WriteSFR (0x0000fdf8, 0x891a5000);
	/* WriteSFR FDFC 000000FF */
	WriteSFR (0x0000fdfc, 0x000000ff);
	/* WriteMem A FD80 29 GenPurpData_Config__1 */
	/* GenPurpData_Config__1 is : 0x4B4BAE3831495B2D0430B697D349B449B4A87C4A8D849DDE7C3456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef000000000*/
#if 1	
	gDevice.vTable.Nsk_Write8(Nsk_handle,0xFD80,29,GenPurpData_Config__1);
#else
	Nsk2_Cnt = 0;
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x4b4bae38);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x31495b2d);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x0430b697);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0xd349b449);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0xb4a87c4a);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x8d849dde);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x7c345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x12345678);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x9abcdef0);
	write_reg( 0x0000fd80 + 4*(Nsk2_Cnt++), 0x00000000);
#endif
	/* WriteMem A 0000 64 Config__1_RSAsig */
	/* Config__1_RSAsig is : 0x32B6FFA07E10EAEAC40D7DA51EEF3260BB2BA0127DD8ED24BC95E805740F307A6F94E767113903EFB422F2109E6F11893D088BF5005F95C10097A03CC4BBEF4CE4D816BBA29233136D9DE61830E5D87A0646C6C07E476FA53846EE076EC23E031023CA2C0767CD5EDE968662A14BA4697F96B2CFC4A470C6DF6CD4E84D8A3CBB23D2957FE49A2412BB9FEAA12E60F1F3373AD9243207CFD459FA5A4F37C606B46E1B2196B8EC0F63314029992E00416F3BDA9FC087E7A390AD9A62D5DA09C0DF10C1F742DBDAFB8B9CFD68D92B57D04B1E1CD5F098FA5FA18313CB7CAAFE5153A61C62F41F42FC3351CF83A6B56D639626DED960F6F25191AAB3F8B8FFBA6A68*/
#if 1
	gDevice.vTable.Nsk_Write8(Nsk_handle,0x0000,64,Config__1_RSAsig);
#else
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x32b6ffa0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7e10eaea);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xc40d7da5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1eef3260);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xbb2ba012);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7dd8ed24);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xbc95e805);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x740f307a);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6f94e767);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x113903ef);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xb422f210);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x9e6f1189);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3d088bf5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x005f95c1);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x0097a03c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xc4bbef4c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xe4d816bb);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xa2923313);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6d9de618);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x30e5d87a);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x0646c6c0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7e476fa5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3846ee07);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6ec23e03);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1023ca2c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x0767cd5e);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xde968662);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xa14ba469);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7f96b2cf);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xc4a470c6);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xdf6cd4e8);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x4d8a3cbb);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x23d2957f);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xe49a2412);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xbb9feaa1);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x2e60f1f3);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x373ad924);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3207cfd4);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x59fa5a4f);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x37c606b4);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6e1b2196);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xb8ec0f63);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x31402999);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x2e00416f);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3bda9fc0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x87e7a390);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xad9a62d5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xda09c0df);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x10c1f742);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xdbdafb8b);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x9cfd68d9);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x2b57d04b);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1e1cd5f0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x98fa5fa1);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x8313cb7c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xaafe5153);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xa61c62f4);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1f42fc33);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x51cf83a6);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xb56d6396);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x26ded960);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xf6f25191);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xaab3f8b8);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xffba6a68);
#endif	
	/* WriteSFR FC00 00000081 */
	WriteSFR (0x0000fc00, 0x00000081);
	/* ## Verify NSK2 state has advanced from 0 to 1:*/
	/* ## IF Fails: (Fatal - initial configuration failed) Check ROM values. Otp values. Read AcpuError register*/
	/* ## Load resident code*/
	/* ## AuthResident (Config__1,Code_Resident__1 , Config__1_RSAsig , BlockIndex = 0x6) ;*/
	/* WriteSFR FC0C 18000000 */
	WriteSFR (0x0000fc0c, 0x18000000);
	/* WriteMem A 1000 512 Code_Resident__1 */
#if 0
	Load_NSK2_Code("TS.hex", 0x1000);
#else
	Load_NSK2_Code(nskImageFile, 0x1000);
#endif
	/* WriteMem A 0000 64 Config__1_RSAsig */
	/* Config__1_RSAsig is : 0x32B6FFA07E10EAEAC40D7DA51EEF3260BB2BA0127DD8ED24BC95E805740F307A6F94E767113903EFB422F2109E6F11893D088BF5005F95C10097A03CC4BBEF4CE4D816BBA29233136D9DE61830E5D87A0646C6C07E476FA53846EE076EC23E031023CA2C0767CD5EDE968662A14BA4697F96B2CFC4A470C6DF6CD4E84D8A3CBB23D2957FE49A2412BB9FEAA12E60F1F3373AD9243207CFD459FA5A4F37C606B46E1B2196B8EC0F63314029992E00416F3BDA9FC087E7A390AD9A62D5DA09C0DF10C1F742DBDAFB8B9CFD68D92B57D04B1E1CD5F098FA5FA18313CB7CAAFE5153A61C62F41F42FC3351CF83A6B56D639626DED960F6F25191AAB3F8B8FFBA6A68*/
#if 1
	gDevice.vTable.Nsk_Write8(Nsk_handle,0x0000,64,Config__1_RSAsig);
#else
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x32b6ffa0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7e10eaea);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xc40d7da5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1eef3260);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xbb2ba012);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7dd8ed24);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xbc95e805);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x740f307a);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6f94e767);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x113903ef);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xb422f210);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x9e6f1189);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3d088bf5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x005f95c1);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x0097a03c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xc4bbef4c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xe4d816bb);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xa2923313);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6d9de618);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x30e5d87a);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x0646c6c0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7e476fa5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3846ee07);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6ec23e03);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1023ca2c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x0767cd5e);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xde968662);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xa14ba469);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x7f96b2cf);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xc4a470c6);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xdf6cd4e8);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x4d8a3cbb);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x23d2957f);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xe49a2412);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xbb9feaa1);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x2e60f1f3);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x373ad924);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3207cfd4);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x59fa5a4f);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x37c606b4);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x6e1b2196);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xb8ec0f63);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x31402999);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x2e00416f);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x3bda9fc0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x87e7a390);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xad9a62d5);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xda09c0df);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x10c1f742);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xdbdafb8b);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x9cfd68d9);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x2b57d04b);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1e1cd5f0);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x98fa5fa1);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x8313cb7c);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xaafe5153);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xa61c62f4);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x1f42fc33);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x51cf83a6);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xb56d6396);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x26ded960);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xf6f25191);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xaab3f8b8);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xffba6a68);
#endif	
	/* WriteSFR FC00 00000082 */
	WriteSFR (0x0000fc00, 0x00000082);
	/* ## IF Fails: (Fatal - Hex file load failed) Check ROM values. Otp values, SRAM values (hex file), Read AcpuError register */
	/* ## Verify NSK2 state has advanced to 2:*/
	/* ## Compare #1*/
	/* ## Compare       ( SFRAddress= AuthState ,  CompareSim = 1, Mask= 0xFFFFFFFF, Expected_result=0x00000002 );*/
	/* Compare FC34 1 1 FFFFFFFF 00000002 */
	Compare (0x0000fc34, 0x00000001, 0x00000001, 0xffffffff, 0x00000002);
	/* ## SetKteDest 0*/
	/* ##NWriteSFR ( SFRAddress = GeneralOutput, Len = 4, Data = 0x00000000 );*/
	/* WriteMem A 0000 4 NcpuCommand__1*/
	/* NcpuCommand__1 is : 0x000C009200000004FC50000000000000*/
#if 1 
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc500000);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000); /* Bit 17 = 1 : CPNotRequired */ 
	/* WriteSFR FC00 00000092 */
	WriteSFR (0x0000fc00, 0x00000092);
	/* ## Set VARIANT=5 AU=0 BU=0 DU=1 EU=1 AL=0 BL=1 DL=0 EL=1 RESERVED=A987654321*/
	/* ## LoadCW LocalEncCW CW__1*/
	/* ## WriteMem ( Address = 0200, Len = 4, Data = CW__1 );*/
	/* WriteMem A 0200 4 CW__1*/
	/* CW__1 is : 0x2b7e151628aed2a6abf7158809cf4f3c*/
	
	Nsk2_Cnt = 0;
	write_reg( 0x00000200 + 4*(Nsk2_Cnt++), 0x2b7e1516);
	write_reg( 0x00000200 + 4*(Nsk2_Cnt++), 0x28aed2a6);
	write_reg( 0x00000200 + 4*(Nsk2_Cnt++), 0xabf71588);
	write_reg( 0x00000200 + 4*(Nsk2_Cnt++), 0x09cf4f3c);
	/* ##CopyCW ( CWAddr = 0200, Destination = 01 );*/
	/* WriteMem A 0000 3 NcpuCommand__2*/
	/* NcpuCommand__2 is : 0x000800020000010002000000*/
	
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00080002);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000100);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x02000000);
	/* WriteSFR FC00 00000051*/
	WriteSFR (0x0000fc00, 0x00000051);
	/* ## SetKteDest 2*/
	/* ##NWriteSFR ( SFRAddress = GeneralOutput, Len = 4, Data = 0x00080000 );*/
	/* WriteMem A 0000 4 NcpuCommand__3*/
	/* NcpuCommand__3 is : 0x000C009200000004FC50000800000000*/
	
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc500008);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000| (1 << 17)); /* Bit 17 = 1 : CPNotRequired */ 
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
	/* ## SET AllowDec=0 AllowEnc=1*/
	/* ## This setting is not supported for transport!!!*/
	/* ## SET SELECT=0 SUBSELECT=7*/
	/* ## This setting is not supported for transport!!!*/
	/* ## WriteM2MKey IV__1 0*/
	/* ##NWriteSFR ( SFRAddress = KteSwitches1, Len = 4, Data = SWITCHES__1 );*/
	/* WriteMem A 0000 4 NcpuCommand__4*/
	/* NcpuCommand__4 is : 0x000C009200000004FC40a98765430000*/
	
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc40a987);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x65430000);
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
	/* ##NWriteSFR ( SFRAddress = KteSwitches2, Len = 4, Data = SWITCHES__2 );*/
	/* WriteMem A 0000 4 NcpuCommand__5*/
	/* NcpuCommand__5 is : 0x000C009200000004FC442136000e0000*/
	
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc442136);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000e0000);
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
	/* ##NWriteSFR ( SFRAddress = KteSwitches3, Len = 4, Data = SWITCHES__3 );*/
	/* WriteMem A 0000 4 NcpuCommand__6*/
	/* NcpuCommand__6 is : 0x000C009200000004FC48050000000000*/
	
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc480500);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000);
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
	/* ##NWriteSFR ( SFRAddress = KTEValid, Len = 4, Data = 0x00000001 );*/
	/* WriteMem A 0000 4 NcpuCommand__7*/
	/* NcpuCommand__7 is : 0x000C009200000004FC4C000000010000*/
	
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc4c0000);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00010000);
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
#else
#if 1 
	NSK2_SetKteDest();
#else
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc500000);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000);
	
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
#endif	
	/* ## SetConcurrency 00*/
	/* ##NWriteSFR ( SFRAddress = GeneralOutput, Len = 4, Data = 0x00000000 );*/
	/* WriteMem A 0000 4 NcpuCommand__2*/
	/* NcpuCommand__2 is : 0x000C009200000004FC50000000000000*/

#if 1
	/* ********************
		 Set up NSK2 GenOut0...
	 *********************/
{
	NSK2_GenOut0_t sNSK2GenOut0, *pNSK2GenOut0;

	pNSK2GenOut0 = &sNSK2GenOut0;
	
	pNSK2GenOut0->eKteDestination = NSK2_KteDestination_eXpt;
	pNSK2GenOut0->eNSK2ConCur = NSK2_ConCur_e00;
	pNSK2GenOut0->CPNotRequired = 1;
	pNSK2GenOut0->OTPProgrammingPasswordAccepted = 0;
	NSK2_SetGenOut(pNSK2GenOut0);
}

#else
	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc500000);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000);
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
#endif	
#endif

	return 0;

}

void NSK2_SetGenOut(NSK2_GenOut0_t *pNSK2GenOut0)
{
    unsigned int Nsk2_Cnt = 0;

    print_log("*****************************\n");
    print_log("GenOut0 : eKteDestination = 0x%08x\n", pNSK2GenOut0->eKteDestination);
    print_log("GenOut0 : eNSK2ConCur = 0x%08x\n", pNSK2GenOut0->eNSK2ConCur);
    print_log("GenOut0 : OTPProgrammingPasswordAccepted = 0x%08x\n", pNSK2GenOut0->OTPProgrammingPasswordAccepted);
    print_log("GenOut0 : CPNotRequired = 0x%08x\n", pNSK2GenOut0->CPNotRequired);
    print_log("*****************************\n");

    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc500000 | (pNSK2GenOut0->eKteDestination <<2) | (pNSK2GenOut0->eNSK2ConCur));
    write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000 | (pNSK2GenOut0->OTPProgrammingPasswordAccepted << 16) | (pNSK2GenOut0->CPNotRequired<< 17));
    /* WriteSFR FC00 00000092*/
    WriteSFR (0x0000fc00, 0x00000092);
    return;
}

void NSK2_SetKteDest()
{
    unsigned int Nsk2_Cnt = 0;

    print_log("*****************************\n");
    print_log("*****************************\n");

	Nsk2_Cnt = 0;
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x000c0092);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000004);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0xfc500000);
	write_reg( 0x00000000 + 4*(Nsk2_Cnt++), 0x00000000);
	
	/* WriteSFR FC00 00000092*/
	WriteSFR (0x0000fc00, 0x00000092);
    return;
}


