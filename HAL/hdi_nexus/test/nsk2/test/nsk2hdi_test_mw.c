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
#include "nsk2hdi_test_mw.h" 
#include "nsk2hdi_test_liveplay.h" 
#include "highhdi121.h"
#include "nexus_nsk2hdx.h"
#include "harm_api.h"
#include "highhdi3.h"
#include "nsk2hdi_test.h"
#include "nsk2mw.h" 
#include "nexus_nsk2hdx.h"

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

extern unsigned long gXConnection;

unsigned char parserband[NEXUS_ParserBand_eMax]={0};
extern NEXUS_NSKHDX_EcmModuleHandle g_NSKEcmModuleHandle; 

static void configDemux(void);
static void unconfigDemux(void);


unsigned int NSK2HDI_Test_AllocateParserBand()
{
	unsigned int i;
	
	for(i=NEXUS_ParserBand_e0; i<NEXUS_ParserBand_eMax; i++){
		if( parserband[i] == 0){
			parserband[i] = 1;
			break;
		}
	}
	
	if(i==NEXUS_ParserBand_eMax){
		BDBG_ERR(("Parser band is not available...\n"));
		return -1;
	}
	return i; 
}

void NSK2HDI_Test_FreeParserBand(unsigned int parserBand)
{
	if(parserBand >= NEXUS_ParserBand_eMax){
		BDBG_ERR(("Parser band %d is invalid (> NEXUS_ParserBand_eMax %d) ...\n",parserBand,NEXUS_ParserBand_eMax));
		return ;
	}	
	
	parserband[parserBand]= 0;

	return;
}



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
		unsigned int i;

		BSTD_UNUSED(CmChannelTable_handle);
		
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
					livePlaySettings.parserBand = NSK2HDI_Test_AllocateParserBand();
					NSK2HDI_Test_LivePlay_Open( hXConn, &livePlaySettings); 
					inHandle = hXConn->ioChHandle;
					break;

			  case NSK2HDI_TEST_IoType_ePbRec : /*Todo */
			  		break;
			  
			  default:
					BDBG_ERR(("hXConn->settings.ioChType = 0x%x is not supported in NSK2HDI !",hXConn->settings.ioChType)); 
					return NSK2HDI_STATUS_INVALID_REQUEST;		  

	}

	for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
		hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eUnused;
		hXConn->pidInfo[i].pid = NEXUS_TEST_INITAL_PID_VALUE;
		hXConn->pidInfo[i].hPidCh = NULL ;
		hXConn->pidInfo[i].bDescrambling = false;
		hXConn->pidInfo[i].hCaPidProxy = NULL ;
	}		

	*xconn = (NDS_ULONG)hXConn ;

#ifdef NSK2_RPC
	gXConnection = (unsigned long)hXConn;
    configDemux (); 
    HDISetAllowedLineStandards(TRUE, TRUE);
#endif

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_DeallocateXConnection( NDS_ULONG   xconn )
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	unsigned int i;
	NEXUS_NSKHDX_EcmHandle ecmHandle; 

	NEXUS_NSKHDX_Ecm_GetEcmHandle(g_NSKEcmModuleHandle, xconn, &ecmHandle);
	if(ecmHandle !=NULL){
		NEXUS_NSKHDX_Ecm_Close(ecmHandle);
	}


	/*Close all the remaining Pid Channel before deallocating XConnection*/
	for ( i =0 ; i < NSK2HDI_TEST_PID_ENTRY_MAX ; i++ ) {
		if ( hXConn->pidInfo[i].owner != NSK2HDI_TEST_PidOwner_eUnused )
#ifndef NSK2_RPC            
			NEXUS_PidChannel_Close(hXConn->pidInfo[i].hPidCh);			
#endif
			hXConn->pidInfo[i].owner = NSK2HDI_TEST_PidOwner_eUnused;
			hXConn->pidInfo[i].pid = NEXUS_TEST_INITAL_PID_VALUE;
			hXConn->pidInfo[i].hPidCh = NULL ;
			hXConn->pidInfo[i].bDescrambling = false;
			hXConn->pidInfo[i].hCaPidProxy = NULL ;
	}		


	switch ( hXConn->settings.ioChType ) {
		case NSK2HDI_TEST_IoType_eLivePlay :
			NSK2HDI_Test_FreeParserBand(hXConn->parseBand);
			NSK2HDI_Test_LivePlay_Close(hXConn);
			break;

		case NSK2HDI_TEST_IoType_ePbRec : /*Todo*/
			break;

		default:
			BDBG_ERR(("hXConn->settings.ioChType = 0x%x is not supported in NSK2HDI !",hXConn->settings.ioChType)); 
			return NSK2HDI_STATUS_FAILED ;
	}		
	
	NSK2HDI_Test_XConnection_Close (xconn);
	
#ifdef NSK2_RPC            
    unconfigDemux();
#endif
    
	return NSK2HDI_STATUS_OK;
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
	XConnection_t *hXConn = (XConnection_t *)xconn; 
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
		switch ( hXConn->pidInfo[i].owner ) {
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
				BDBG_ERR(("pid = %d (usage = %d ) can not be removed !\n",hXConn->pidInfo[i].pid ,hXConn->pidInfo[i].owner)); 
				return NSK2HDI_STATUS_FAILED ;
			
		}
	} else if ( hXConn->settings.ioChType == NSK2HDI_TEST_IoType_eLivePlay ) {
		if ( i != NSK2HDI_TEST_PidOwner_eRecord)
			return NSK2HDI_STATUS_FAILED ;
	
		/*Todo : Remove Data Pid from X-Connection ( Remove everything except x-connection ) */
	}

	return NSK2HDI_STATUS_OK;
}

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
	XConnection_t *inHandle = (XConnection_t *)xconnection;
	xconnection = (NDS_ULONG)NULL;

	BKNI_Free(inHandle);
	return NSK2HDI_TEST_STATUS_OK;
}


static void configDemux(void)
{
    HDI_STATUS HdiStatus;

    HdiStatus = HDIDemuxRouteXt(DEMUX_DEV0,
                                gXConnection,
                                PDT_SATFRONTEND,
                                RF_DEV0,
                                CDT_DECODER,
                                AV_DEV0);

    if (HdiStatus != OK)
        printf ("%s %d> HDIDemuxRouteXt failed\n", __FILE__, __LINE__);          
}

static void unconfigDemux(void)
{
    HDI_STATUS HdiStatus;

    HdiStatus = HDIDemuxUnrouteXt(DEMUX_DEV0);
    
    if (HdiStatus != OK)
        printf ("%s %d> HDIDemuxUnrouteXt failed\n", __FILE__, __LINE__);          
}

