/******************************************************************************
 *    (c)2008-2010 Broadcom Corporation
 *
 * This program is the proprietary software of Broadcom Corporation and/or its licensors,
 * and may only be used, duplicated, modified or distributed pursuant to the terms and
 * conditions of a separate, written license agreement executed between you and Broadcom
 * (an "Authorized License").  Except as set forth in an Authorized License, Broadcom grants
 * no license (express or implied), right to use, or waiver of any kind with respect to the
 * Software, and Broadcom expressly reserves all rights in and to the Software and all
 * intellectual property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU
 * HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY
 * NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1.     This program, including its structure, sequence and organization, constitutes the valuable trade
 * secrets of Broadcom, and you shall use all reasonable efforts to protect the confidentiality thereof,
 * and to use this information only in connection with your use of Broadcom integrated circuit products.
 *
 * 2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 * AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 * WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH RESPECT TO
 * THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL IMPLIED WARRANTIES
 * OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE,
 * LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION
 * OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF
 * USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR ITS
 * LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL, INDIRECT, OR
 * EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY RELATING TO YOUR
 * USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM HAS BEEN ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT
 * ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE
 * LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF
 * ANY LIMITED REMEDY.
 *
 * $brcm_Workfile: decode.c $
 * $brcm_Revision: 19 $
 * $brcm_Date: 3/22/10 2:27a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /nexus/examples/decode.c $
 * 
 * 19   3/22/10 2:27a randyjew
 * SW7468-143: Support for boards without component and/or composite
 * 
 * 18   12/11/09 2:56p mphillip
 * SW7550-112: Merge 7550 changes to main branch
 * 
 * Refsw_7550/1   10/7/09 10:46a nitinb
 * SW7550-29: Moved s-video related code under macro
 *  NEXUS_NUM_SVIDEO_OUTPUTS
 * 
 * 17   1/30/09 12:03p vsilyaev
 * PR 51741: Fixed shutdown sequence
 * 
 * 16   1/15/09 12:58p erickson
 * PR35457: simplify example for nexus overview presentations
 *
******************************************************************************/
/* Nexus example app: single live a/v decode from an input band */
#include "nsk2hdi_test_func.h" 
#include "nsk2hdi_test_liveplay.h" 
#include "highhdi121.h"
#include "nexus_nsk2hdx.h"
#include "harm_api.h"
#include "highhdi3.h"
#include "nsk2hdi_test.h"
#include "hdidemux_impl.h"

#include <ucos.h>       /* uC/OS interface */
#include <ucosdrv.h>    /* uC/OS interface */
#include "ucospriv.h"   /* OSTaskCreate */

#include "type.h"
#include "hditype.h"

#include "hdidrive.h"   /* HDIInit() */
#include "hdicore.h"    /* driver_sync_sem */
#include "hdifront.h"   /* frontend driver header file */
#include "hdiaudio.h"
#include "hdivideo.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "hdiusrio.h"
#include "hx_vcr.h"     /* HDIEnableDecoderXt */
#include "hdisys.h"



BDBG_MODULE(nsk2hdi);

#define BDBG_MSG(x) printf x

/* DEVICE_NO for RF Front end */
#define RF_DEV0         0
#define RF_DEV1         1
#define RF_DEV2         2
#define RF_DEV3         3
#define RF_DEV4         4

/* DEVICE_NO for DEMUX */
#define DEMUX_DEV0      0
#define DEMUX_DEV1      1
#define DEMUX_DEV2      2
#define DEMUX_DEV3      3
#define DEMUX_DEV4      4
#define DEMUX_DEV5      5

/* DEVICE_NO for AV */
#define AV_DEV0         0
#define AV_DEV1         1

#define MAX_VIDEO_SCALE		32768


extern NSK2HDI_TEST_Device_t gDevice;
extern NSK2HDI_HANDLE	gNskhandle ;
extern unsigned long gXConnection;
unsigned int ca_test_num;
extern unsigned int num_of_ecms;
unsigned char CW[] = {
 0xbc, 0xfb, 0xb2, 0x69, 0x13, 0xba, 0xbe, 0x8b,
 0xbc, 0xfb, 0xb2, 0x69, 0x13, 0xba, 0xbe, 0x8b
};

NDS_BYTE	control_data[]	= { 
	0x01,
	0x08,
	0xBC, 0xFB, 0xB2, 0x69, 0x13, 0xBA, 0xBE, 0x8B
};
NDS_BYTE	control_data_csa3[]	= { 
	0x01,
	0x10,
	0xbc, 0xfb, 0xb2, 0x69, 0x13, 0xba, 0xbe, 0x8b,
	0x1e, 0x2a, 0x29, 0x83, 0xf8, 0x22, 0x94, 0x56
};

#if 0
unsigned char parserband[NEXUS_ParserBand_eMax]={0};

unsigned int NSK2HDI_Test_LivePlay_GetParserband(){
	unsigned int i;
	for(i=0; i<NEXUS_ParserBand_eMax; i++){
		if(!parserband[i]){
			parserband[i] = 1;
			break;
		}
	}
	if(i==NEXUS_ParserBand_eMax){
		BDBG_ERR(("Parserband not available...\n"));
		return -1;
	}
	return i; 
}
#endif

int NSK2HDI_Test_LivePlay_ConfigCA(NDS_ULONG xconn)
{
		XConnection_t *hXConn = (XConnection_t *)xconn; 
		NSK2HDI_TEST_LivePlay_t * inHandle = hXConn->ioChHandle;
#if 0
printf ("Step 0 \n");	
		/*Open NSK2HDI module */
	    hXConn->Nsk2Hdi_handle = NEXUS_Nsk2hdiModule_Init(NULL);
	    if ( !hXConn->Nsk2Hdi_handle )
	    {
	        printf("Unable to init Nsk2hdi");
	        return -1;
	    }

/*	a. Get a registration of the CA SoC device, open CA SoC Group device,	NSK device, CmChannel Table device. 	*/
printf ("Step 1 \n");	
		/*Open SOC Device*/
		Nsk2hdi_CaSoCGroupDevice_Open ( 0 , &hXConn->CaSoCGroup_handle);
		
printf ("Step 2 \n");	
		/*Open NSK Device*/
		gDevice.vTable.Nsk_Open ( 0 , &hXConn->Nsk_handle);

		/* Setup R Region */
		#if 0
		hXConn->rRegionSize = 16 * 1024; /*  BXPT_MessageBufferSize_e16kB  */
		hXConn->rRegionStart = ( uint32_t ) BMEM_AllocAligned( hXConn->hMem , hXConn->rRegionSize, 10, 0 ); 
		#endif 
/*		
	 	NSK2Test_SetUp_RG_Region( hXConn->rRegionStart , hXConn->rRegionStart + hXConn->rRegionSize );	
*/	 	
#endif
#if 0
printf ("Step 3 \n");	
			
		/*NSK2 Initialization */
		NSK2Test_NskInit(gDevice.Nsk_handle);

printf ("Step 4 \n");	

		/* Confirm BasicInitialization Complete */
		gDevice.vTable.Nsk_BasicInitializationComplete( gNskhandle);
#endif
#if 0
printf ("Step 5 \n");	

/*	b. Set a profile for the CmChannel Table device, enumerate the CmChannel Tables and open them.	*/
		/*Open Transport CmChannel Table Devie*/
		Nsk2hdi_CmChannelTableDevice_Open (  0 , &hXConn->CmChannelTable_handle);
#endif

printf ("Step 6 \n");	

/*	c. Call Nsk2hdi_Test_AllocateSinglePacketProcessingXConnection				*/
		/*Open Xconnection */
/*
		Nsk2hdi_Test_AllocateSinglePacketProcessingXConnection(hXConn->CmChannelTable_handle,
																				&hXConn->xconnextion);
*/
printf ("Step 7 \n");	
/*
		hXConn->xconnextion->inputBand = hXConn->inputBand ;
		hXConn->xconnextion->parseBand = hXConn->settings.parserBand;
*/


/*	d. Call Nsk2hdi_CmChannelDevice_Open										*/
		/*Alloacate CmChannel Device A */
		gDevice.vTable.CmC_Open ( gDevice.CmChGroup[0].device_id,
										&(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl));
		gDevice.vTable.CmC_Open ( gDevice.CmChGroup[0].device_id , 
										&(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl));

printf ("Step 8 \n");	

/*	e. Call Nsk2hdi_CmChannelDevice_Configure									*/
		/*Configure CmChannel Device A */
		gDevice.vTable.CmC_Configure(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl, 
	/*		                                           hXConn->settings.caAlg,  */
									0, 
									NULL,
									0, 
									NULL,
			                                           0, 
			                                           NULL);

		gDevice.vTable.CmC_Configure(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl, 
			/*						   hXConn->settings.caAlg,	*/
									0, 
									NULL,
									0, 
									NULL,
													   0, 
													   NULL);
	
	printf ("Step 8.5 \n");	

 		gDevice.vTable.CmC_GetCookie(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl, 
									&hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].cookie);
		
		gDevice.vTable.CmC_GetCookie(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl, 
									&hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].cookie);
 
printf ("Step 9 \n");	
/*	f. Call Nsk2hdi_CaPIDProxy_Open 											*/
		/*Allocate CaPidProxy Device*/
		gDevice.vTable.CaPP_Open (xconn , &(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCaPidProxy));
		gDevice.vTable.CaPP_Open (xconn , &(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCaPidProxy));
		/*Optional: Config PidProxy Device*/

	

		
		printf ("Step 10 %p, %p\n", hXConn,hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim] );
		
		printf ("Step 10 %p\n", inHandle );
/*	g. Call Nsk2hdi_CaPIDProxy_SetPrimaryStream 								*/
		/*Add Video Pid with CmChannel Device A*/
#if 1
		gDevice.vTable.CaPP_SetPrimaryStreamPID(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCaPidProxy,
												hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].pid);
		gDevice.vTable.CaPP_SetPrimaryStreamCmChannel(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCaPidProxy,
												/*hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].hCmChnl*/
												hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl);
#else
		gDevice.vTable.CaPP_SetPrimaryStream(hXConn->CaPIDProxy_videoHandle, 
	                                                      hXConn->CmChannel_handle, 
	                                                       hXConn->videoPid);
#endif

printf ("Step 11 \n");	
		/*Add Audio Pid with CmChannel Device A*/
#if 1
		gDevice.vTable.CaPP_SetPrimaryStreamPID(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCaPidProxy,
												hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].pid);
		gDevice.vTable.CaPP_SetPrimaryStreamCmChannel(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCaPidProxy,
														/*hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eAudioPrim].hCmChnl */
														hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].cookie );
#else
		gDevice.vTable.CaPP_SetPrimaryStream(hXConn->CaPIDProxy_audioHandle, 
														  hXConn->CmChannel_handle, 
														   hXConn->audioPid);
#endif
#if 0

printf ("Step 12 \n");	
/*	h. Cause NSK to output transport mode KTE									*/
		/*NSK2 Load CW and Switches */
		NSK2TEST_NskLoadKeySwitch(testHandle);
	
		/*Optional: Alloacate CmChannel Device B */
		/*Optional: Configure CmChannel Device B */
		/*Optional: Add Secondart Pid with CmChannel Device B*/
printf ("Step 13 \n");	
/*	i. Call Nsk2hdi_CmChannelDevice_WriteTransportKey							*/
		/*WriteTransportKey For CmChannel Device A*/
		/*For Even Key */		
		Nsk2hdi_CmChannelDevice_WriteTransportKey( hXConn->CmChannel_handle, 
				                                                   2,
				                                                   0,
				                                                   0, 
				                                                   NULL);
printf ("Step 14 \n");	
		/* For Odd key*/
		Nsk2hdi_CmChannelDevice_WriteTransportKey( hXConn->CmChannel_handle, 
				                                                   3, 
				                                                   0,
				                                                   0, 
				                                                   NULL);

#if 0
printf ("Step 15 \n");	
		/* For clear key*/
		Nsk2hdi_CmChannelDevice_WriteTransportKey( hXConn->CmChannel_handle, 
				                                                   0, 
				                                                   0,
				                                                   0, 
				                                                   NULL);
#endif

		
printf ("Step 16 \n");	
/*	j. Call Nsk2hdi_NSKDevice_AcknowledgeKte									*/
		/*Acknowledge Kte */
		gDevice.vTable.Nsk_AcknowledgeKte(hXConn->Nsk_handle);
#else
printf ("Step 12 \n");	
#if 0
/*	h. Cause NSK to output transport mode KTE									*/
		/*NSK2 Load CW and Switches */
	
		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl,
							2,
							0,
							16,
							control_data_csa_V1);



		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl,
							3,
							0,
							16,
							control_data_csa_V2);


		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl,
							2,
							0,
							16,
							control_data_csa_A1);


		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl,
							3,
							0,
							16,
							control_data_csa_A2);
#else
/*	h. Cause NSK to output transport mode KTE									*/
		/*NSK2 Load CW and Switches */
		#if 1
		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl,
							2,
							0,
							16,
							CW);



		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl,
							3,
							0,
							16,
							CW);


			NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl,
							2,
							0,
							16,
							CW);



		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl,
							3,
							0,
							16,
							CW);

#endif
#endif

#endif


	
/*	k. Call Nsk2hdi_Test_ProcessSinglePacke 									*/
		/*Play streams or run Playpump*/
		/*Stop Record */
		/*Compare Result*/

	
	return NSK2HDI_TEST_STATUS_OK;

}


int NSK2HDI_Test_LivePlay_RemoveCA(NDS_ULONG xconn)
{
		XConnection_t *hXConn = (XConnection_t *)xconn; 

		/*Optional:Remove Secondary Pid*/
		/*Optional:Close CmChannel Device B*/

/*	l. Call Nsk2hdi_CaPIDProxy_RemovePrimaryStream */
		/*Remove Primary Pid*/
		gDevice.vTable.CaPP_RemovePrimaryStreamCmChannel(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCaPidProxy );
		gDevice.vTable.CaPP_RemovePrimaryStreamCmChannel(hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCaPidProxy );

/*	m. Call Nsk2hdi_CmChannelDevice_Close */
		/*Close CmChannel Device A*/
		gDevice.vTable.CmC_Close(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCmChnl);
		gDevice.vTable.CmC_Close(hXConn->cmChInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCmChnl);

/*	n. Call Nsk2hdi_Test_DeallocateSinglePacketProcessingXConnection */
		/*Close Xconnection */
/*
		Nsk2hdi_Test_DeallocateSinglePacketProcessingXConnection(hXConn->xconnextion);
*/		

		/*Close CaPidProxy Device*/
		gDevice.vTable.CaPP_Close (hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eVideoPrim].hCaPidProxy);
		gDevice.vTable.CaPP_Close (hXConn->pidInfo[NSK2HDI_TEST_CmChnlIndex_eAudioPrim].hCaPidProxy);
#if 0
		/*Close Transport CmChannel Table Devie*/
		Nsk2hdi_CmChannelTableDevice_Close ( hXConn->CmChannelTable_handle);
		
		/*Close NSK Device*/
		gDevice.vTable.Nsk_Close (hXConn->Nsk_handle);	
		
		/*Close SOC Device*/
		Nsk2hdi_CaSoCGroupDevice_Close ( hXConn->CaSoCGroup_handle);
		
		/*Close NSK2HDI module */
		NEXUS_Nsk2hdiModule_Uninit();
#endif		
	return NSK2HDI_TEST_STATUS_OK;
}


NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_GetDefaultSettings(LivePlaySettings *pSettings)
{
    BKNI_Memset(pSettings, 0, sizeof(*pSettings));
	
	pSettings->parserBand = NEXUS_ParserBand_e0;
	pSettings->videoCodec = NEXUS_VideoCodec_eMpeg2; 
	pSettings->audioCodec = NEXUS_AudioCodec_eMpeg;
/*	
	pSettings->esaSelection = NSK2HDI_SPROFILE_DVB_CSA2;
	pSettings->caValue = 1 ;
*/
	
	return NSK2HDI_TEST_STATUS_OK;
}


NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_Open(XConnection_t *xconn,LivePlaySettings *pSettings)
{

	NSK2HDI_TEST_STATUS errCode = NSK2HDI_TEST_STATUS_OK;
	NSK2HDI_TEST_LivePlay_t *livePlayHandle ; 
	XConnection_t *hXConn = (XConnection_t *)xconn; 

	/* Alloc memory from the system heap */
	if ((livePlayHandle = (NSK2HDI_TEST_LivePlay_t *) BKNI_Malloc( sizeof( NSK2HDI_TEST_LivePlay_t))) == NULL) {
		/* wrap initially detected error code */
		errCode = NSK2HDI_TEST_STATUS_OUT_OF_MEMORY;
		goto NSK2HDI_TEST_DONE_LABEL;
	}

	BKNI_Memset(livePlayHandle, 0, sizeof( NSK2HDI_TEST_LivePlay_t ));
	
	livePlayHandle->settings = *pSettings ;

	hXConn->ioChHandle = (NSK2HDI_HANDLE *)livePlayHandle;

    NEXUS_Platform_GetConfiguration(&livePlayHandle->platformConfig);

	NSK2HDI_Test_LivePlay_SetStreamerInput(hXConn,pSettings->parserBand);

	hXConn->parseBand = pSettings->parserBand ;

NSK2HDI_TEST_DONE_LABEL:
		return errCode;

}

NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_Close(XConnection_t *xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
#if 0	
	NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
/*	
	NSK2HDI_Test_LivePlay_UnInit(xconn);
*/
	inHandle = NULL;
#endif

	BKNI_Free(hXConn->ioChHandle);
	return NSK2HDI_TEST_STATUS_OK;
}

#if 0
NSK2HDI_TEST_STATUS NSK2HDI_Test_XConnection_SetSettings(
	XConnSettings_t *pSettings,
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

#if 1
			{
			unsigned int j;
			printf("\nTag = 0x%x length = %d desc_size =%ld \n",tag,length ,desc_size );
			for ( j= 0 ; j < length; j++ )
				printf(" 0x%x",*(desc+i+j));
			printf("\n");
			}
#endif

		
		if ( i + length > desc_size ) {
			BDBG_ERR(("desc_size = %d is not equal to sum of each tag's length \n !", desc_size )); 
			return NSK2HDI_TEST_STATUS_INVALID_REQUEST;
		}		
			
		switch ( tag )
		{
			case NSK2HDI_TEST_SOURCE_DESC_TAG :
				if ( length != 1 ) {
					BDBG_ERR(("tag = 0x%x length = %d is not valid	\n !", tag, length )); 
					return	NSK2HDI_TEST_STATUS_INVALID_REQUEST;
				}	

				switch( *( desc + i ) ){
					case NSK2HDI_TEST_PACKET_SOURCE:
						pSettings->ioChType = NSK2HDI_TEST_IoType_ePbRec;
						break;	
						
					case NSK2HDI_TEST_DEFAULT_SOURCE:
						pSettings->ioChType = NSK2HDI_TEST_IoType_eLivePlay;
						break;

					default :
						BDBG_ERR(("NSK2HDI_TEST_SOURCE_DESC = %d\n",*( desc + i ) ));
						return NSK2HDI_TEST_STATUS_INVALID_REQUEST;					
				}		
				
				break;

			default:
				BDBG_ERR(("tag = 0x%x is not supported in NSK2HDI !",tag));	
				return NSK2HDI_TEST_STATUS_INVALID_REQUEST;
		}
		i += length;
	}

	return NSK2HDI_TEST_STATUS_OK;
}


NSK2HDI_STATUS NSK2HDI_Test_AllocateXConnection(
                                                NSK2HDI_HANDLE   	CmChannelTable_handle,
                                                NDS_ULONG	        desc_size,
                                                NDS_UBYTE	        *desc,
                                                NDS_ULONG           *xconn
                                                )
{
		NSK2HDI_STATUS ret;
		XConnSettings_t XConnSettings;
		XConnection_t *hXConn ; 
		NSK2HDI_TEST_LivePlay_t *inHandle;/* = hXConn->ioChHandle;*/
		LivePlaySettings livePlaySettings;
		
		BDBG_MSG(("@@@NSK2HDI_Test_AllocateXConnection........\n"));

		ret = NSK2HDI_Test_XConnection_GetDefaultSettings(&XConnSettings);
		if ( ret != NSK2HDI_STATUS_OK ){
			BDBG_ERR(("Error 0x%08X in line %d of %s\n", ret,__LINE__,__FILE__));
			return ret;
		}	
		
		ret = NSK2HDI_Test_XConnection_SetSettings(&XConnSettings,desc_size,desc);
		if ( ret != NSK2HDI_STATUS_OK ){
			BDBG_ERR(("Error 0x%08X in line %d of %s\n", ret,__LINE__,__FILE__));
			return ret;
		}	

		ret = NSK2HDI_Test_XConnection_Open( (NDS_ULONG *)&hXConn , &XConnSettings);
		if ( ret != NSK2HDI_STATUS_OK ){
			BDBG_ERR(("Error 0x%08X in line %d of %s\n", ret,__LINE__,__FILE__));
			return ret;
		}	

		switch(hXConn->settings.ioChType){	  
			  case NSK2HDI_TEST_IoType_eLivePlay :		
			  	
					NSK2HDI_Test_LivePlay_GetDefaultSettings( &livePlaySettings);
					livePlaySettings.parserBand = NSK2HDI_Test_LivePlay_GetParserband();
					NSK2HDI_Test_LivePlay_Open( (NDS_ULONG )hXConn, &livePlaySettings); 
					inHandle = hXConn->ioChHandle;
					break;

			  case NSK2HDI_TEST_IoType_ePbRec : /*Todo */
			  		break;
			  
			  default:
					BDBG_ERR(("hXConn->settings.ioChType = 0x%x is not supported in NSK2HDI !",hXConn->settings.ioChType)); 
					return NSK2HDI_STATUS_INVALID_REQUEST;		  

	}

	*xconn = (NDS_ULONG)hXConn ;
		  
#ifdef NSK2_RPC
	gXConnection = (unsigned long)hXConn;
#endif

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_DeallocateXConnection( NDS_ULONG   xconn )
{
	XConnection_t *hXConn = xconn; 

	switch ( hXConn->settings.ioChType ) {
		case NSK2HDI_TEST_IoType_eLivePlay :
			NSK2HDI_Test_LivePlay_Close(xconn);
			break;

		case NSK2HDI_TEST_IoType_ePbRec : /*Todo*/
			break;

		default:
			BDBG_ERR(("hXConn->settings.ioChType = 0x%x is not supported in NSK2HDI !",hXConn->settings.ioChType)); 
			return NSK2HDI_STATUS_FAILED ;
	}		
	
	NSK2HDI_Test_XConnection_Close (xconn);
	
	return NSK2HDI_STATUS_OK;
}


unsigned int NSK2HDI_Test_AllocatePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidOwner pidUsage,
	bool bDescrambler
	)
{
	unsigned int i;

	/*Check if the Pid has been allocated before*/
	for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
		if ( hXConn->pidInfo[i].pidUsage != NSK2HDI_TEST_PidOwner_eUnused &&
			 hXConn->pidInfo[i].pid == pid )
			break;		
	}		

	/*Pid Has been allocated before , just return Pid Index */
	if ( i < NSK2HDI_TEST_PID_ENTRY_MAX ){ 
		if (hXConn->pidInfo[i].pidUsage != pidUsage )
			if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eUnknown ){
				 hXConn->pidInfo[i].pidUsage = pidUsage ;
			}else if ((hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eVideo && pidUsage == NSK2HDI_TEST_PidOwner_ePcr ) || 
				 	  (hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_ePcr && pidUsage == NSK2HDI_TEST_PidOwner_eVideo ) ) {
				 hXConn->pidInfo[i].pidUsage = NSK2HDI_TEST_PidOwner_eVideoPcr;
			}else if ( pidUsage != NSK2HDI_TEST_PidOwner_eUnknown ){	
				BDBG_ERR(("pid = %d previous pidUsage = %d cannot be shared with pidusage = %d \n",pid,hXConn->pidInfo[i].pidUsage,pidUsage));
			}	

		if ( bDescrambler )
			hXConn->pidInfo[i].bDescrambling = true;
				
		return i ;
	}
		

	/*Find a unused Pid entry to allocate Pid Channel */
	for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
		if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eUnused )
			break;		
	}		

	/* Error: can not find a unused Pid entry */
	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
		BDBG_ERR(("Can not find a unused Pid enrty in x-connection!\n"));
		return i ;
	}	

	/*Allocate a new Pid Channel in this Pid entry*/
	hXConn->pidInfo[i].hPidCh = NEXUS_PidChannel_Open( hXConn->parseBand, pid , NULL);

	hXConn->pidInfo[i].pid = pid ;
	hXConn->pidInfo[i].pidUsage = pidUsage;
	hXConn->pidInfo[i].bDescrambling = bDescrambler ;
	hXConn->pidInfo[i].hCaPidProxy = NULL ;

	return i;
		
}

NSK2HDI_TEST_STATUS NSK2HDI_Test_FreePidChannel(
	XConnection_t *hXConn ,
	unsigned int pid,
	NSK2HDI_TEST_PidOwner pidUsage,
	bool bDescrambler
	)	
{
	unsigned int i;

	for ( i = 0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) 
	{
		if ( pid == hXConn->pidInfo[i].pid )
			break;
	}

	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
		BDBG_ERR(("Can not find a Pid = %d in x-connection!\n",pid ));
		return NSK2HDI_TEST_STATUS_FAILED;
	}		

	if ( bDescrambler ) {
		hXConn->pidInfo[i].bDescrambling = false ;	
	} else {
		/*Pid Channle is still used by PCR or Video Decoder, can not close it now */
		if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eVideoPcr ) {
			if ( pidUsage == NSK2HDI_TEST_PidOwner_eVideo ) 
				hXConn->pidInfo[i].pidUsage = NSK2HDI_TEST_PidOwner_ePcr;		
			
			if ( pidUsage == NSK2HDI_TEST_PidOwner_ePcr ) 
				hXConn->pidInfo[i].pidUsage = NSK2HDI_TEST_PidOwner_eVideo;		
					
			return NSK2HDI_TEST_STATUS_OK;
		}
		
		hXConn->pidInfo[i].pidUsage =  NSK2HDI_TEST_PidOwner_eUnknown ;
	}

	/* Pid Channel still be used by eithor Descrmber or Video/Audio Decoder , can not close it now */
	if( (hXConn->pidInfo[i].bDescrambling == true) ||
		(hXConn->pidInfo[i].pidUsage !=  NSK2HDI_TEST_PidOwner_eUnknown) )  
		return NSK2HDI_TEST_STATUS_OK;

	/* Pid Channel is not used by both Descrmber and Video/Audio Decoder , close it now */
	NEXUS_PidChannel_Close(hXConn->pidInfo[i].hPidCh);

	hXConn->pidInfo[i].pidUsage = NSK2HDI_TEST_PidOwner_eUnused;
	hXConn->pidInfo[i].pid = NEXUS_TEST_INITAL_PID_VALUE;
	hXConn->pidInfo[i].bDescrambling = false;
	hXConn->pidInfo[i].hCaPidProxy = NULL ;

	return NSK2HDI_TEST_STATUS_OK;
	
}

#if 0
NSK2HDI_TEST_STATUS NSK2HDI_Test_FreePidChannel2( 
	XConnection_t *hXConn ,
	unsigned int pidUsage
)
{
	unsigned int i;

	switch ( pidUsage ) {
		case NSK2HDI_TEST_PidOwner_ePcr:
			for ( i = 0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) 
			{
				if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_ePcr )
					break;
				
				if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eVideoPcr ) {
					hXConn->pidInfo[i].pidUsage = NSK2HDI_TEST_PidOwner_eVideo;
					return NSK2HDI_TEST_STATUS_OK;
				}
					
			}	
			break;
	
		case NSK2HDI_TEST_PidOwner_eVideo:
			for ( i = 0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) 
			{
				if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eVideo )
					break;
				
				if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eVideoPcr ) {
					hXConn->pidInfo[i].pidUsage = NSK2HDI_TEST_PidOwner_ePcr;
					return NSK2HDI_TEST_STATUS_OK;
				}
					
			}	
			break;

		case NSK2HDI_TEST_PidOwner_eAudio:
			for ( i = 0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) 
			{
				if ( hXConn->pidInfo[i].pidUsage == NSK2HDI_TEST_PidOwner_eAudio )
					break;
			}	
			break;			

		default:
			BDBG_ERR(("Can not free a Pid with pidUsage = %d in function %s !\n",pidUsage,__FUNCTION__));
			return NSK2HDI_TEST_STATUS_INVALID_REQUEST;		

	}

	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
		BDBG_ERR(("Can not find a Pid ( pidUsage= %d ) in x-connection!\n",pidUsage));
		return NSK2HDI_TEST_STATUS_FAILED;
	}		

	/*Todo : do we need add some checks to close Pid channel */
	NEXUS_PidChannel_Close(hXConn->pidInfo[i].hPidCh);

	hXConn->pidInfo[i].pidUsage = NSK2HDI_TEST_PidOwner_eUnused;
	hXConn->pidInfo[i].pid = NEXUS_TEST_INITAL_PID_VALUE;
	hXConn->pidInfo[i].hCaPidProxy = NULL ;

	return NSK2HDI_TEST_STATUS_OK;

}
#endif

NSK2HDI_STATUS NSK2HDI_Test_AddStreamToXConnection(
                                                   NDS_ULONG xconn, 
                                                   NDS_USHORT es_pid,
                                                   NDS_UBYTE  es_type
                                                   )
{
	XConnection_t *hXConn = (XConnection_t *)xconn;
	NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;

	switch(hXConn->settings.ioChType){		
		case NSK2HDI_TEST_IoType_eLivePlay :
			switch(es_type){
				case NSK2HDI_TEST_PCR_STREAM_TYPE:
					NSK2HDI_Test_LivePlay_OpenStcChannel(hXConn, es_pid);
					break;

				case NSK2HDI_TEST_VIDEO_STREAM_TYPE:
					NSK2HDI_Test_LivePlay_AddVideoOutput(hXConn, es_pid);
					break;

				case NSK2HDI_TEST_AUDIO_STREAM_TYPE:
					NSK2HDI_Test_LivePlay_AddAudioOutput(hXConn, es_pid);
					break;

				default:	
					BDBG_ERR(("es_type = 0x%x es_pid = 0x%x is not supported in NSK2HDI !",es_type, es_pid)); 
					return NSK2HDI_STATUS_INVALID_REQUEST;							
			}
			break;

		case NSK2HDI_TEST_IoType_ePbRec :
			if ( es_type == NSK2HDI_TEST_DATA_STREAM_TYPE ) {
				
			}	
			else {
				BDBG_ERR(("es_type = 0x%x is not supported in NSK2HDI !",es_type)); 
				return NSK2HDI_STATUS_INVALID_REQUEST;							
			}	
			break;

		default:
			BDBG_ERR(("hXConn->settings.ioChType = 0x%x is not supported in NSK2HDI !",hXConn->settings.ioChType)); 
			return NSK2HDI_STATUS_INVALID_REQUEST;			
	}
		
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RemoveStreamFromXConnection(
                                                        NDS_ULONG xconn, 
                                                        NDS_USHORT es_pid
                                                        )

{
	XConnection_t *hXConn = xconn; 
	unsigned int i;
	
	for ( i = 0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) 
	{
		if ( es_pid == hXConn->pidInfo[i].pid )
			break;
	}

	if ( i == NSK2HDI_TEST_PID_ENTRY_MAX ) {
		BDBG_ERR(("Can not find a Pid = %d in x-connection!\n",es_pid ));
		return NSK2HDI_STATUS_FAILED;
	}		
	
	if ( hXConn->settings.ioChType == NSK2HDI_TEST_IoType_eLivePlay ) {
		switch ( hXConn->pidInfo[i].pidUsage ) {
			case NSK2HDI_TEST_PidOwner_eVideo :
				NSK2HDI_Test_LivePlay_RemoveVideoOutput(hXConn,es_pid);
				break;

			case NSK2HDI_TEST_PidOwner_eAudio :
				NSK2HDI_Test_LivePlay_RemoveAudioOutput(hXConn,es_pid);
				break;

			case NSK2HDI_TEST_PidOwner_ePcr:
				NSK2HDI_Test_LivePlay_CloseStcChannel(hXConn,es_pid);
				break;

			case NSK2HDI_TEST_PidOwner_eVideoPcr:
				NSK2HDI_Test_LivePlay_RemoveVideoOutput(hXConn,es_pid);
				NSK2HDI_Test_LivePlay_CloseStcChannel(hXConn,es_pid);
				break;

			default :
				BDBG_ERR(("pid = %d (usage = %d ) can not be removed !\n",hXConn->pidInfo[i].pid ,hXConn->pidInfo[i].pidUsage)); 
				return NSK2HDI_STATUS_FAILED ;
			
		}
	} else if ( hXConn->settings.ioChType == NSK2HDI_TEST_IoType_eLivePlay ) {
		if ( i != NSK2HDI_TEST_PidOwner_eData )
			return NSK2HDI_STATUS_FAILED ;
	
		/*Todo : Remove Data Pid from X-Connection ( Remove everything except x-connection ) */
	}

	return NSK2HDI_STATUS_OK;
}
#endif

NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_SetStreamerInput(XConnection_t *xconn, unsigned int parserBand)
{
		NEXUS_ParserBandSettings parserBandSettings;
		NEXUS_StcChannelSettings stcSettings;
			
		XConnection_t *hXConn = (XConnection_t *)xconn; 
		NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
		printf("before init hXconn io ch is %p, %p, %p\n", hXConn, hXConn->ioChHandle, inHandle);

		BDBG_ERR((" line %d of %s\n", __LINE__,__FILE__));

		/* Get the streamer input band from Platform. Platform has already configured the FPGA with a default streamer routing */
		NEXUS_Platform_GetStreamerInputBand(0, &inHandle->inputBand);
        
        inHandle->inputBand = NEXUS_InputBand_e3;

		/* Map a parser band to the streamer input band. */
		/*   parserBand = NEXUS_ParserBand_e0; */
		NEXUS_ParserBand_GetSettings( parserBand, &parserBandSettings);
		parserBandSettings.sourceType = NEXUS_ParserBandSourceType_eInputBand;
		parserBandSettings.sourceTypeSettings.inputBand = inHandle->inputBand;
		parserBandSettings.transportType = NEXUS_TransportType_eTs;
		NEXUS_ParserBand_SetSettings(parserBand, &parserBandSettings);

		return NSK2HDI_TEST_STATUS_OK;
	
}


NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_OpenStcChannel(XConnection_t *xconn,unsigned short pid)
{
    	NEXUS_PidChannelHandle pcrPidChannel;	
		NEXUS_StcChannelSettings stcSettings;
		unsigned int pidIndex;
        ESDESC es_pid;
		
		XConnection_t *hXConn = (XConnection_t *)xconn; 
		NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
		printf("before init hXconn io ch is %p, %p, %p\n", hXConn, hXConn->ioChHandle, inHandle);

#ifdef NSK2_RPC
		es_pid.type   = ESD_PCR;
		es_pid.es_pid = pid;
		HDISetConsumerPidsXt(DEMUX_DEV0, 1, &es_pid);
#endif

#if 1	
		pidIndex = NSK2HDI_Test_AllocatePidChannel(hXConn,pid,NSK2HDI_TEST_PidOwner_ePcr);
		if ( pidIndex >= NSK2HDI_TEST_PID_ENTRY_MAX )
				return NSK2HDI_TEST_STATUS_FAILED ;
		
		pcrPidChannel = hXConn->pidInfo[pidIndex].hPidCh ;
#else
		pcrPidChannel = NEXUS_PidChannel_Open(inHandle->settings.parserBand, pid , NULL);
		hXConn->pidInfo[NSK2HDI_TEST_PidIndex_ePcr].pid = pid;
		hXConn->pidInfo[NSK2HDI_TEST_PidIndex_ePcr].hPidCh = pcrPidChannel;
#endif

		BDBG_ERR((" line %d of %s\n", __LINE__,__FILE__));

#ifdef NSK2_RPC    
#else
		/* Open the StcChannel to do lipsync with the PCR */
		NEXUS_StcChannel_GetDefaultSettings(0, &stcSettings);
		stcSettings.timebase = NEXUS_Timebase_e0;
		stcSettings.mode = NEXUS_StcChannelMode_ePcr; /* live */
		stcSettings.modeSettings.pcr.pidChannel = pcrPidChannel; /* PCR happens to be on video pid */
		inHandle->stcChannel = NEXUS_StcChannel_Open(0, &stcSettings);
#endif        
		
		return NSK2HDI_TEST_STATUS_OK;
		
}

NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_CloseStcChannel(XConnection_t *xconn,unsigned short pid)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
	
#ifndef NSK2_RPC        
    NEXUS_StcChannel_Close(inHandle->stcChannel);
#endif

#if 0
	NEXUS_PidChannel_Close(hXConn->pidInfo[NSK2HDI_TEST_PidIndex_ePcr].hPidCh );
	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_ePcr].pid = NEXUS_TEST_INITAL_PID_VALUE;
#else
	NSK2HDI_Test_FreePidChannel(hXConn,pid,NSK2HDI_TEST_PidOwner_ePcr);
#endif
	
	return NSK2HDI_TEST_STATUS_OK;
}


NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_AddVideoOutput(XConnection_t *xconn,unsigned short pid)
{
    NEXUS_DisplaySettings displaySettings;
	NEXUS_PidChannelHandle videoPidChannel;
	XConnection_t *hXConn ;
	NSK2HDI_TEST_LivePlay_t *inHandle;
	unsigned int pidIndex;
    ESDESC es_pid;	

	hXConn = (XConnection_t *)xconn; 
	inHandle= hXConn->ioChHandle;
	printf(" %x, %x\n", hXConn, hXConn->ioChHandle );

#ifdef NSK2_RPC
    es_pid.type   = ESD_VIDEO;
    es_pid.es_pid = pid;

    HDISetConsumerPidsXt(DEMUX_DEV0, 1, &es_pid);
#endif

	/* Open the video pid channels */
#if 1	
	pidIndex = NSK2HDI_Test_AllocatePidChannel(hXConn,pid,NSK2HDI_TEST_PidOwner_eVideo);
	if ( pidIndex >= NSK2HDI_TEST_PID_ENTRY_MAX )
			return NSK2HDI_TEST_STATUS_FAILED ;
	
	videoPidChannel = hXConn->pidInfo[pidIndex].hPidCh ;
#else
	if ( pid == hXConn->pidInfo[NSK2HDI_TEST_PidIndex_ePcr].pid )
		videoPidChannel = hXConn->pidInfo[NSK2HDI_TEST_PidIndex_ePcr].hPidCh  ;
	else	
		videoPidChannel = NEXUS_PidChannel_Open(inHandle->settings.parserBand, pid , NULL);

	hXConn->pidInfo[hXConn->videoPrimPidIndex].pid = pid;
	hXConn->pidInfo[hXConn->videoPrimPidIndex].hPidCh = videoPidChannel;
#endif
	
	/* Set up decoder Start structures now. We need to know the audio codec to properly set up
	the audio outputs. */
	NEXUS_VideoDecoder_GetDefaultStartSettings(&inHandle->videoProgram);
	inHandle->videoProgram.codec = inHandle->settings.videoCodec ; /* NEXUS_VideoCodec_eMpeg2; */
	inHandle->videoProgram.pidChannel = videoPidChannel;
    
#ifndef NSK2_RPC    
	if ( inHandle->stcChannel == NULL ) {
		BDBG_ERR(("PCR pid need be added before Video Pid \n"));
		return NSK2HDI_TEST_STATUS_INVALID_REQUEST;
	}	
	
	inHandle->videoProgram.stcChannel = inHandle->stcChannel;
#endif    
	
#ifdef NSK2_RPC
    /* HDIEnableDecoderXt(hXConn, AV_DEV0); */
    BCMVIDEO_EnableDecoder(hXConn,AV_DEV0);

    HDISetInputVideoWindowXt(AV_DEV0, 0, 0, MAX_VIDEO_SCALE, MAX_VIDEO_SCALE);
    HDISetOutputVideoWindowXt(AV_DEV0, 0, 0, 0, 0);
    HDIEnablePcrRecoveryXt(DEMUX_DEV0);
    HDIStartVideoXt(AV_DEV0);
    HDISetOperatingMode(NORMAL_MODE);
    HDIEnableVideoPlaneXt(AV_DEV0, TRUE);
    HDIEnableVideoXt(AV_DEV0, TRUE);
    HDISetAudioMute (FALSE);
#else    
    /* Bring up display and outputs */
#if NEXUS_DTV_PLATFORM
    NEXUS_Display_GetDefaultSettings(&displaySettings);
    display = NEXUS_Display_Open(0, &displaySettings);
    NEXUS_Display_AddOutput(inHandle->display, NEXUS_PanelOutput_GetConnector(inHandle->platformConfig.outputs.panel[0]));
    NEXUS_BoardCfg_ConfigurePanel(true, true, true);
    fprintf(stderr, "Panel output ready\n");
#else
    NEXUS_Display_GetDefaultSettings(&displaySettings);
    displaySettings.format = NEXUS_VideoFormat_eNtsc;
    inHandle->display = NEXUS_Display_Open(0, &displaySettings);
#if NEXUS_NUM_COMPONENT_OUTPUTS
   if(inHandle->platformConfig.outputs.component[0]){
    	NEXUS_Display_AddOutput(inHandle->display, NEXUS_ComponentOutput_GetConnector(inHandle->platformConfig.outputs.component[0]));
   }
#endif 
#if NEXUS_NUM_COMPOSITE_OUTPUTS
    NEXUS_Display_AddOutput(inHandle->display, NEXUS_CompositeOutput_GetConnector(inHandle->platformConfig.outputs.composite[0]));
#endif
#if NEXUS_NUM_SVIDEO_OUTPUTS    
    if (inHandle->platformConfig.outputs.svideo[0]) {
        NEXUS_Display_AddOutput(inHandle->display, NEXUS_SvideoOutput_GetConnector(inHandle->platformConfig.outputs.svideo[0]));
    }
#endif    
#endif
    inHandle->window = NEXUS_VideoWindow_Open(inHandle->display, 0);

    /* bring up decoder and connect to display */
    inHandle->vdecode = NEXUS_VideoDecoder_Open(0, NULL); /* take default capabilities */
    NEXUS_VideoWindow_AddInput(inHandle->window, NEXUS_VideoDecoder_GetConnector(inHandle->vdecode));

    /* Start Decoders */
    NEXUS_VideoDecoder_Start(inHandle->vdecode, &inHandle->videoProgram);
#endif

	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_RemoveVideoOutput(XConnection_t *xconn,unsigned short pid)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
	
#ifdef NSK2_RPC
    HDIEnableVideoXt(AV_DEV0, FALSE);
    HDIStopVideoXt(AV_DEV0, FZ_DEFAULT);
	/* HDIDisableDecoderXt(AV_DEV0); */
    BCMVIDEO_DisableDecoder(AV_DEV0);
#else    
	NEXUS_VideoDecoder_Stop(inHandle->vdecode);
	NEXUS_VideoWindow_RemoveAllInputs(inHandle->window);
	NEXUS_VideoInput_Shutdown(NEXUS_VideoDecoder_GetConnector(inHandle->vdecode));
	NEXUS_VideoWindow_Close(inHandle->window);
	NEXUS_Display_Close(inHandle->display);
	NEXUS_VideoDecoder_Close(inHandle->vdecode);
#endif

#if 0	
	NEXUS_PidChannel_Close(hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].hPidCh);
	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].pid = NEXUS_TEST_INITAL_PID_VALUE;
#else
	NSK2HDI_Test_FreePidChannel(hXConn,pid,NSK2HDI_TEST_PidOwner_eVideo);
#endif
	
	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_AddAudioOutput(XConnection_t *xconn,unsigned short pid)
{
    NEXUS_PidChannelHandle audioPidChannel;	
	XConnection_t *hXConn ;
	NSK2HDI_TEST_LivePlay_t *inHandle;
	unsigned int pidIndex;
    ESDESC es_pid;	
	
	hXConn = (XConnection_t *)xconn; 
	inHandle= hXConn->ioChHandle;
	printf(" %x, %x\n", hXConn, hXConn->ioChHandle );

#ifdef NSK2_RPC
    es_pid.type   = ESD_AUDIO;
    es_pid.es_pid = pid;

    HDISetConsumerPidsXt(DEMUX_DEV0, 1, &es_pid);
#endif    


	/* Open the audio pid channels */
#if 1	
	pidIndex = NSK2HDI_Test_AllocatePidChannel(hXConn,pid,NSK2HDI_TEST_PidOwner_eAudio);
	if ( pidIndex >= NSK2HDI_TEST_PID_ENTRY_MAX )
			return NSK2HDI_TEST_STATUS_FAILED ;
	
	audioPidChannel = hXConn->pidInfo[pidIndex].hPidCh ;
#else
	audioPidChannel = NEXUS_PidChannel_Open(inHandle->settings.parserBand,pid , NULL);
	hXConn->pidInfo[hXConn->audioPrimPidIndex].pid = pid;
	hXConn->pidInfo[hXConn->audioPrimPidIndex].hPidCh = audioPidChannel;
#endif	

	/* Set up decoder Start structures now. We need to know the audio codec to properly set up the audio outputs. */
	NEXUS_AudioDecoder_GetDefaultStartSettings(&inHandle->audioProgram);
	inHandle->audioProgram.codec = inHandle->settings.audioCodec;  /* NEXUS_AudioCodec_eAc3; */
	inHandle->audioProgram.pidChannel = audioPidChannel;
    
#ifndef NSK2_RPC        
	if ( inHandle->stcChannel == NULL ) {
		BDBG_ERR(("PCR pid need be added before Audio Pid \n"));
		return NSK2HDI_TEST_STATUS_INVALID_REQUEST;
	}	
	inHandle->audioProgram.stcChannel = inHandle->stcChannel;
#endif
	
	BDBG_ERR((" line %d of %s\n", __LINE__,__FILE__));
	
#ifdef NSK2_RPC
    BCMAUDIO_EnableDecoder(hXConn,AV_DEV0);

    HDIStartAudioXt(AV_DEV0);
#else
	/* Bring up audio decoders and outputs */
	inHandle->pcmDecoder = NEXUS_AudioDecoder_Open(0, NULL);
	inHandle->compressedDecoder = NEXUS_AudioDecoder_Open(1, NULL);
	NEXUS_AudioOutput_AddInput(
		NEXUS_AudioDac_GetConnector(inHandle->platformConfig.outputs.audioDacs[0]),
		NEXUS_AudioDecoder_GetConnector(inHandle->pcmDecoder, NEXUS_AudioDecoderConnectorType_eStereo));
	if ( inHandle->audioProgram.codec == NEXUS_AudioCodec_eAc3 )
	{
		/* Only pass through AC3 */
		NEXUS_AudioOutput_AddInput(
			NEXUS_SpdifOutput_GetConnector(inHandle->platformConfig.outputs.spdif[0]),
			NEXUS_AudioDecoder_GetConnector(inHandle->compressedDecoder, NEXUS_AudioDecoderConnectorType_eCompressed));
	}
	else
	{
		NEXUS_AudioOutput_AddInput(
			NEXUS_SpdifOutput_GetConnector(inHandle->platformConfig.outputs.spdif[0]),
			NEXUS_AudioDecoder_GetConnector(inHandle->pcmDecoder, NEXUS_AudioDecoderConnectorType_eStereo));
}


    /* Start Decoders */
    NEXUS_AudioDecoder_Start(inHandle->pcmDecoder, &inHandle->audioProgram);
    if ( inHandle->audioProgram.codec == NEXUS_AudioCodec_eAc3 )
    {
        /* Only pass through AC3 */
        NEXUS_AudioDecoder_Start(inHandle->compressedDecoder, &inHandle->audioProgram);
    }
#endif

	return NSK2HDI_TEST_STATUS_OK;
}

NSK2HDI_TEST_STATUS NSK2HDI_Test_LivePlay_RemoveAudioOutput(XConnection_t *xconn,unsigned short pid)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_LivePlay_t *inHandle = hXConn->ioChHandle;
	
#ifdef NSK2_RPC
    HDIStopAudioXt(AV_DEV0);
    
    BCMAUDIO_DisableDecoder(AV_DEV0);
#else    
    NEXUS_AudioDecoder_Stop(inHandle->pcmDecoder);
    if ( inHandle->audioProgram.codec == NEXUS_AudioCodec_eAc3 )
    {
        NEXUS_AudioDecoder_Stop(inHandle->compressedDecoder);
    }	

	NEXUS_AudioOutput_RemoveAllInputs(NEXUS_AudioDac_GetConnector(inHandle->platformConfig.outputs.audioDacs[0]));
    NEXUS_AudioOutput_RemoveAllInputs(NEXUS_SpdifOutput_GetConnector(inHandle->platformConfig.outputs.spdif[0]));
    NEXUS_AudioInput_Shutdown(NEXUS_AudioDecoder_GetConnector(inHandle->pcmDecoder, NEXUS_AudioDecoderConnectorType_eStereo));
    NEXUS_AudioInput_Shutdown(NEXUS_AudioDecoder_GetConnector(inHandle->compressedDecoder, NEXUS_AudioDecoderConnectorType_eCompressed));
    NEXUS_AudioDecoder_Close(inHandle->pcmDecoder);
    NEXUS_AudioDecoder_Close(inHandle->compressedDecoder);
#endif

#if 0
	NEXUS_PidChannel_Close(hXConn->pidInfo[hXConn->audioPrimPidIndex].hPidCh );
	hXConn->pidInfo[hXConn->audioPrimPidIndex].pid = NEXUS_TEST_INITAL_PID_VALUE;
	hXConn->pidInfo[hXConn->audioPrimPidIndex].pidUsage = NSK2HDI_TEST_PidOwner_eUnused;
#else
	NSK2HDI_Test_FreePidChannel(hXConn,pid,NSK2HDI_TEST_PidOwner_eAudio);
#endif
	
	return NSK2HDI_TEST_STATUS_OK;
}

int DoCADesTest601(void)
{
	return 0;
}

int DoCADesTest604(void)
{
	return 0;
}

int DoCADesTest605(void)
{
	return 0;
}

int DoCADesTest606(void)
{
	return 0;
}

int DoCADesTest616(void)
{
	return 0;
}

int DoCADesTest627(void)
{
	return 0;
}

/*
 typedef struct _XCON_SETTINGS {
	 
	 unsigned short vidoe_pid;
	 unsigned short audio_pid;
	 unsigned short pcr_pid;
 
 } XCON_SETTINGS;
*/
 
#if 0
 /*************************************************************************
 * Function name : NSK2HARM_GetXConnection
 * Description		 : 
 * Return type		 : void 
 * Argument 		: unsigned long *x_connection
 * Argument 		: XCON_SETTINGS settings
 ***************************************************************************/
NSK2HDI_TEST_STATUS NSK2HARM_OpenXConnection(unsigned long *x_connection, XCON_SETTINGS settings)
 {
#if 0 
	  XConnSettings_t XConnSettings;
	  XConnection_t *hXConn ; 
	  NSK2HDI_TEST_LivePlay_t *inHandle;/* = hXConn->ioChHandle;*/
	  LivePlaySettings livePlaySettings;
  printf("@@@NSK2HARM_OpenXconnection........\n");
/*
	  NSK2HDI_Test_Nsk2_Open(&gDevice);
	  gNskhandle = gDevice.Nsk_handle;
*/	    
	  NSK2HDI_Test_XConnection_GetDefaultSettings(&XConnSettings);
	

	  NSK2HDI_Test_XConnection_Open( (NDS_ULONG *)&hXConn , &XConnSettings);
	 

	  NSK2HDI_Test_LivePlay_GetDefaultSettings( &livePlaySettings);
  
	  livePlaySettings.videoPid = settings.vidoe_pid;
	  livePlaySettings.audioPid = settings.audio_pid;
	  livePlaySettings.pcrPid = settings.pcr_pid;
#if 1 /*def NSK2_RPC*/
	  livePlaySettings.parserBand =GetParserband();

#else
	livePlaySettings.parserBand = settings.parser_band;
	  livePlaySettings.ecm_conn = settings.ecm_conn;
#endif
	  NSK2HDI_Test_LivePlay_Open( (NDS_ULONG )hXConn, &livePlaySettings); 
		
#if 0  
  /***************************************************************************************
	  Config CA descrambler 
  ***************************************************************************************/
	  inHandle = hXConn->ioChHandle;
	  NSK2HDI_Test_LivePlay_ConfigCA((NDS_ULONG)hXConn);
	 ca_test_num = 627;
	  NSK2HDX_RequestEcm(hXConn,0x500);
#endif
	  inHandle = hXConn->ioChHandle;
#if 1
	if(livePlaySettings.videoPid && livePlaySettings.audioPid )
	  NSK2HDI_Test_LivePlay_Start((NDS_ULONG)hXConn);
#endif
	  *x_connection = (unsigned long)hXConn;	
#ifdef NSK2_RPC
gXConnection = (unsigned long)hXConn;
#endif
#endif

 	  return NSK2HDI_TEST_STATUS_OK;
		
 }

NSK2HDI_TEST_STATUS NSK2HARM_CloseXConnection(unsigned long x_connection)
 {
 #if 0
 	
	NSK2HDI_Test_LivePlay_Stop(x_connection);
 		
	NSK2HDI_Test_LivePlay_Close(x_connection);
	
	NSK2HDI_Test_XConnection_Close (x_connection);
/*	
	NSK2HDI_Test_Nsk2_Close(&gDevice);
*/
#endif

	return NSK2HDI_TEST_STATUS_OK;
}
#endif

#if 1 
int Nsk2hdi_Test_601(void)
{
	XCON_SETTINGS settings;

    NDS_UBYTE  desc[] = {NSK2HDI_TEST_SOURCE_DESC_TAG, 1, NSK2HDI_TEST_DEFAULT_SOURCE};
	NSK2HDI_TEST_STATUS status ;
    
    status =  NSK2HDI_Test_AllocateXConnection(0, sizeof(desc), desc, &gXConnection); 
	if (status ) {
		printf("HARM2HDI_AllocateXConnection() failed (%d)\n", status );
	}


    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x1ffe, NSK2HDI_TEST_PCR_STREAM_TYPE); 
    if (status != HD_OK) {
        printf ("#################%s %d ERROR\n", __FILE__, __LINE__);
    }
/*
	if (status != HD_OK) {
		sprintf((char *)prn_buf,"HARM2HDI_AddStreamToXConnection() pid = 0x1ffe failed (%d)\n", status );
		DebugPrint(prn_buf);
	}
*/	

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x200, NSK2HDI_TEST_VIDEO_STREAM_TYPE); 
    if (status != HD_OK) {
        printf ("#################%s %d ERROR\n", __FILE__, __LINE__);
    }

/*
	if (status != HD_OK) {
		sprintf((char *)prn_buf,"HARM2HDI_AddStreamToXConnection() pid = 0x200 failed (%d)\n", status );
		DebugPrint(prn_buf);
	}
*/	

    status = NSK2HDI_Test_AddStreamToXConnection(gXConnection, 0x280, NSK2HDI_TEST_AUDIO_STREAM_TYPE); 
    
    if (status != HD_OK) {
        printf ("#################%s %d ERROR\n", __FILE__, __LINE__);
    }
/*
	if (status != HD_OK) {
		sprintf((char *)prn_buf,"HARM2HDI_AddStreamToXConnection() pid = 0x280 failed (%d)\n", status );
		DebugPrint(prn_buf);
	}
*/

	HDX_SetCaValue(gXConnection,1);
	NSK2HDX_RequestEcm(gXConnection,0x500);
	HDX_DefineDescramblerType(gXConnection,HD_DVB_CSA_2);
	HDX_ExtendedSetDescrambler(gXConnection,0x200, 8, control_data,0);
	HDX_ExtendedSetDescrambler(gXConnection,0x280, 8, control_data,0);
	printf("press any key to stop test...\n"); 
	getchar();
	getchar();

    NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x200);
    NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x280);
    NSK2HDI_Test_RemoveStreamFromXConnection(gXConnection, 0x1FFE);


	HDX_StopDescrambler(gXConnection, settings.vidoe_pid);
	HDX_StopDescrambler(gXConnection, settings.audio_pid);
    status =  NSK2HDI_Test_DeallocateXConnection(gXConnection); 

    return 0;
}

#else
int Nsk2hdi_Test_601(void)
{
	XCON_SETTINGS settings;

	settings.vidoe_pid = 0x200;
	settings.audio_pid = 0x280;
	settings.pcr_pid = 0x1FFE;
	settings.parser_band = 0;
	settings.ecm_conn = 0;
	NSK2HARM_OpenXConnection(&gXConnection, settings);
	HDX_SetCaValue(gXConnection,1);
	NSK2HDX_RequestEcm(gXConnection,0x500);
	HDX_DefineDescramblerType(gXConnection,HD_DVB_CSA_2);
	HDX_ExtendedSetDescrambler(gXConnection,settings.vidoe_pid, 8, control_data,0);
	HDX_ExtendedSetDescrambler(gXConnection,settings.audio_pid, 8, control_data,0);
	printf("press any key to stop test...\n"); 
	getchar();
	getchar();
	HDX_StopDescrambler(gXConnection, settings.vidoe_pid);
	HDX_StopDescrambler(gXConnection, settings.audio_pid);
	NSK2HARM_CloseXConnection(gXConnection);			



    return 0;
}
#endif

 int Nsk2hdi_Test_607(void)
  {
#if 0  
	 XCON_SETTINGS settings;
 
	 settings.vidoe_pid = 0x200;
	 settings.audio_pid = 0x280;
	 settings.pcr_pid = 0x1FFE;
	 settings.parser_band = 0;
	 settings.ecm_conn = 0;
	 NSK2HARM_OpenXConnection(&gXConnection, settings);
	 HDX_SetCaValue(gXConnection,1);
	 NSK2HDX_RequestEcm(gXConnection,0x500);
	 HDX_DefineDescramblerType(gXConnection,HD_DVB_CSA_3);

	 HDX_SetCaValue(gXConnection, 0);
	 HDX_ExtendedSetDescrambler(gXConnection,settings.vidoe_pid, 16, control_data_csa3,0);
	 HDX_ExtendedSetDescrambler(gXConnection,settings.audio_pid, 16, control_data_csa3,0);
	 printf("press any key to stop test...\n"); 
	 getchar();
	 getchar();
	 HDX_StopDescrambler(gXConnection, settings.vidoe_pid);
	 HDX_StopDescrambler(gXConnection, settings.audio_pid);
	 NSK2HARM_CloseXConnection(gXConnection);	 

#endif	  

	  return 0;
  }
  
 int Nsk2hdi_Test_609(void)
 {
#if 0
	XCON_SETTINGS settings;
	 num_of_ecms = 0;
	 ca_test_num = 609;
	settings.vidoe_pid = 0x200;
	 settings.audio_pid = 0x280;
	settings.pcr_pid = 0x1FFE;
	settings.parser_band = 0;
	settings.ecm_conn = 0;
	NSK2HARM_OpenXConnection(&gXConnection, settings);
	  HDX_DefineDescramblerType(gXConnection,HD_DVB_CSA_3);
	 HDX_SetCaValue(gXConnection,2);
	NSK2HDX_RequestEcm(gXConnection,0x500);

	printf("press any key to stop test...\n"); 
	getchar();
	getchar();
	HDX_StopDescrambler(gXConnection, settings.vidoe_pid);
	HDX_StopDescrambler(gXConnection, settings.audio_pid);
	NSK2HARM_CloseXConnection(gXConnection);	
	
 

#endif	  
  
	 return 0;
	 
 }

 
 int Nsk2hdi_Test_616(void)
  {
#if 0
	 XCON_SETTINGS settings;
	  num_of_ecms = 0;
	 ca_test_num = 616;
	 settings.vidoe_pid = 0x200;
	 settings.audio_pid = 0x280;
	 settings.pcr_pid = 0x1FFE;
	 settings.parser_band = 0;
	 settings.ecm_conn = 0;
	 NSK2HARM_OpenXConnection(&gXConnection, settings);
	 HDX_SetCaValue(gXConnection,1);
	 NSK2HDX_RequestEcm(gXConnection,0x500);
	 HDX_DefineDescramblerType(gXConnection,HD_DVB_CSA_2);
	 printf("press any key to stop test...\n"); 
	 getchar();
	 getchar();
	 HDX_StopDescrambler(gXConnection, settings.vidoe_pid);
	 HDX_StopDescrambler(gXConnection, settings.audio_pid);
	 NSK2HARM_CloseXConnection(gXConnection);	 


#endif	  

  
	  return 0;
  }
  

 
 
 int Nsk2hdi_Test_627(void)
 {
#if 0	
	XCON_SETTINGS settings;
	 num_of_ecms = 0;
	ca_test_num = 627;
	settings.vidoe_pid = 0x200;
	settings.audio_pid = 0x281;
	settings.pcr_pid = 0x1FFE;
	settings.parser_band = 0;
	settings.ecm_conn = 0;
	NSK2HARM_OpenXConnection(&gXConnection, settings);
	HDX_SetCaValue(gXConnection,1);
	NSK2HDX_RequestEcm(gXConnection,0x500);
	NSK2HDX_RequestEcm(gXConnection,0x504);
	HDX_DefineDescramblerType(gXConnection,HD_DVB_CSA_2);
	printf("press any key to stop test...\n"); 
	getchar();
	getchar();
	HDX_StopDescrambler(gXConnection, settings.vidoe_pid);
	HDX_StopDescrambler(gXConnection, settings.audio_pid);
	NSK2HARM_CloseXConnection(gXConnection);	
	
 
#endif	  
	 return 0;
 }
#if 0
  NDS_BYTE	  control_data_nsa[]  = { 
		  0x01,
		  0x10,
		  0x85, 0x37, 0x86, 0x42, 0xCF, 0x83, 0x87, 0xD9, 
		  0x15, 0xA7, 0x16, 0xD2, 0xC3, 0x13, 0x17, 0xED
	  };
#else
NDS_BYTE	control_data_nsa[]	= { 
		0x01,
		0x10,
		0xBC, 0xFB, 0xB2, 0x69, 0x13, 0xBA, 0xBE, 0x8B,
		0x1E, 0x2A, 0x29, 0x83, 0xf8, 0x22, 0x94, 0x56
	};

#endif
  int Nsk2hdi_Test_608(void)
 {
#if 0
	 XCON_SETTINGS settings;
 
	 settings.vidoe_pid = 0x200;
	 settings.audio_pid = 0x280;
	 settings.pcr_pid = 0x1ffe;
	 settings.parser_band = 0;
	 settings.ecm_conn = 0;
	 NSK2HARM_OpenXConnection(&gXConnection, settings);
	 HDX_SetCaValue(gXConnection,0);
	 NSK2HDX_RequestEcm(gXConnection,0x500);
	 HDX_DefineDescramblerType(gXConnection,HD_NSA);

	 HDX_SetCaValue(gXConnection, 0);
	 HDX_ExtendedSetDescrambler(gXConnection,settings.vidoe_pid, 16, control_data_nsa,0);
	 HDX_ExtendedSetDescrambler(gXConnection,settings.audio_pid, 16, control_data_nsa,0);
	 printf("press any key to stop test...\n"); 
	 getchar();
	 getchar();
	 HDX_StopDescrambler(gXConnection, settings.vidoe_pid);
	 HDX_StopDescrambler(gXConnection, settings.audio_pid);
	 NSK2HARM_CloseXConnection(gXConnection);			 
 
 
 
#endif	  
	 return 0;
 }

 void Nsk2hdi_Test_606(void) 
 {
#if 0
	  NDS_BYTE	  control_data_even[]  = { 
		  0x01,
		  0x10,
		  0x03, 0x87, 0x0D, 0x97, 0x02, 0x05, 0x01, 0x08,
		   0x03, 0x87, 0x0D, 0x97, 0x02, 0x05, 0x01, 0x08
	  };
	  NDS_BYTE	  control_data_odd[]  = { 
		  0x01,
		  0x10,
		  0x07, 0x83, 0x09, 0x93, 0xBA, 0x01, 0x05, 0xC0,
		   0x07, 0x83, 0x09, 0x93, 0xBA, 0x01, 0x05, 0xC0
	  };

	 NDS_STATUS status = HD_OK;
	 XCON_SETTINGS settings;
 
	 settings.vidoe_pid = 0x200;
	 settings.audio_pid = 0x280;
	 settings.pcr_pid = 0x1ffe;
	 settings.parser_band = 0;
	 settings.ecm_conn = 0;
	 NSK2HARM_OpenXConnection(&gXConnection, settings);
	 printf("descrambler Test 606 ");
	
	 
	 status = HDX_SetCaValue(gXConnection, 0);
	 if (status != HD_OK) {
		 printf("HDX_SetCaValue() failed (%d)\n", status );
	 }
 
	 status = HDX_ExtendedSetDescrambler(gXConnection, 0x200, sizeof(control_data_odd), control_data_odd, ODD);
	 if (status != HD_OK) {
		 printf("HDX_ExtendedSetDescrambler() failed (%d)\n", status );
	 }
 	 status = HDX_ExtendedSetDescrambler(gXConnection, 0x200, sizeof(control_data_even), control_data_even, EVEN);
	 if (status != HD_OK) {
		 printf("HDX_ExtendedSetDescrambler() failed (%d)\n", status );
	 }
		 status = HDX_ExtendedSetDescrambler(gXConnection, 0x280, sizeof(control_data_odd), control_data_odd, ODD);
	 if (status != HD_OK) {
		 printf("HDX_ExtendedSetDescrambler() failed (%d)\n", status );
	 }
 	 status = HDX_ExtendedSetDescrambler(gXConnection, 0x280, sizeof(control_data_even), control_data_even, EVEN);
	 if (status != HD_OK) {
		 printf("HDX_ExtendedSetDescrambler() failed (%d)\n", status );
	 }
	 printf("The video should not be visible" ); 
	 
	 printf("press any key to stop test...\n"); 
		 getchar();
		 getchar();

	 
	 HDX_StopDescrambler(gXConnection, 0x200);
	 HDX_StopDescrambler(gXConnection, 0x280);
#endif	  
 
 }
