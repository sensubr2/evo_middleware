/******************************************************************************
 *    (c)2008-2009 Broadcom Corporation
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
 * $brcm_Workfile: $
 * $brcm_Revision:  $
 * $brcm_Date: $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log:  $
 * 
 *
 *
 *****************************************************************************/
#if 0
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
#endif
#include "nsk2hdi_test_func.h" 
#include "nsk2hdi_test_recpb.h" 


BDBG_MODULE(nsk2hdi);

#define BDBG_MSG(x) printf x
#define PLAYMUMP_INDEX 0

extern NSK2HDI_TEST_Device_t gDevice;
/*extern NSK2HDI_HANDLE	gNskhandle ;*/


unsigned char CW_TS[] = {
	0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,
	0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f
};

static void dataready_callback(void *context, int param)
{
    BSTD_UNUSED(param);
    printf("Recive dataReady INT!!!!!\n");		

    BKNI_SetEvent((BKNI_EventHandle)context);
}

static void overflow_callback(void *context, int param)
{
    BSTD_UNUSED(param);
    printf("overflow %s\n", (const char *)context);
}

static void play_callback(void *context, int param)
{
    BSTD_UNUSED(param);
    BKNI_SetEvent((BKNI_EventHandle)context);
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_GetDefaultSettings(RecPbSettings *pSettings)
{
    BKNI_Memset(pSettings, 0, sizeof(*pSettings));
	pSettings->esaSelection = NSK2HDI_SPROFILE_DVB_CSA2;
	pSettings->ioFormat = XConnection_RecPb_eFile;
	
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_Open(NDS_ULONG xconn,RecPbSettings *pSettings)
{
	NSK2HDI_STATUS errCode = NSK2HDI_STATUS_OK;
	NSK2HDI_TEST_RecPb_t	*recPbHandle ; 
	XConnection_t *hXConn = (XConnection_t *)xconn; 

	/* Alloc memory from the system heap */
	if ((recPbHandle = ( NSK2HDI_TEST_RecPb_t *) BKNI_Malloc( sizeof(  NSK2HDI_TEST_RecPb_t))) == NULL) {
		/* wrap initially detected error code */
		errCode = NSK2HDI_STATUS_OUT_OF_MEMORY;
		goto NSK2HDI_P_DONE_LABEL;
	}

	BKNI_Memset(recPbHandle, 0, sizeof(  NSK2HDI_TEST_RecPb_t ));
	
	recPbHandle->settings = *pSettings ;
	
	hXConn->ioChHandle = recPbHandle;

	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_Init(xconn));

	
NSK2HDI_P_DONE_LABEL:
	return errCode;

}


NSK2HDI_STATUS NSK2HDI_Test_RecPb_Init(unsigned long xconn)
{
	NEXUS_PlaypumpSettings playpumpSettings;
	NEXUS_RecpumpSettings recpumpSettings;
	NEXUS_RecpumpOpenSettings RecpumpOpenSettings; 
/*
	NEXUS_PlaypumpHandle playpump;
	NEXUS_RecpumpHandle recpump;
	BKNI_EventHandle playback_event,record_event; 
*/	
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;

    /* set up the source */
    BKNI_CreateEvent(&inHandle->playback_event);
    inHandle->playpump = NEXUS_Playpump_Open(0, NULL);
	
    NEXUS_Playpump_GetSettings(inHandle->playpump, &playpumpSettings);
    playpumpSettings.dataCallback.callback = play_callback;
    playpumpSettings.dataCallback.context = inHandle->playback_event;
    /* set a stream format, it could be any audio video transport type or file format, i.e NEXUS_TransportType_eMp4, NEXUS_TransportType_eAvi ... */
    playpumpSettings.transportType = NEXUS_TransportType_eTs;
/*	
    playpumpSettings.allPass=true;
    playpumpSettings.acceptNullPackets=true;
*/    
    NEXUS_Playpump_SetSettings(inHandle->playpump, &playpumpSettings);


    BKNI_CreateEvent(&inHandle->upRecEvent);

    NEXUS_Recpump_GetDefaultOpenSettings( &RecpumpOpenSettings );
    RecpumpOpenSettings.data.dataReadyThreshold = 256;	
    RecpumpOpenSettings.data.atomSize = 0 ; 
    inHandle->upRecPump = NEXUS_Recpump_Open(0, &RecpumpOpenSettings);
    

    NEXUS_Recpump_GetSettings(inHandle->upRecPump, &recpumpSettings);
    recpumpSettings.data.dataReady.callback = dataready_callback;
    recpumpSettings.data.dataReady.context = inHandle->upRecEvent;
    recpumpSettings.index.dataReady.callback = dataready_callback; /* same callback */
    recpumpSettings.index.dataReady.context = inHandle->upRecEvent; /* same event */
    recpumpSettings.data.overflow.callback = overflow_callback;
    recpumpSettings.data.overflow.context = "data";
    recpumpSettings.index.overflow.callback = overflow_callback;
    recpumpSettings.index.overflow.context = "index";
    NEXUS_Recpump_SetSettings(inHandle->upRecPump, &recpumpSettings);


	/*Open Recpump for Lower Path*/	
    BKNI_CreateEvent(&inHandle->lowRecEvent);

    NEXUS_Recpump_GetDefaultOpenSettings( &RecpumpOpenSettings );
    RecpumpOpenSettings.data.dataReadyThreshold = 256;	
    RecpumpOpenSettings.data.atomSize = 0 ; 
    inHandle->lowRecPump = NEXUS_Recpump_Open(1, &RecpumpOpenSettings);
    

    NEXUS_Recpump_GetSettings(inHandle->lowRecPump, &recpumpSettings);
    recpumpSettings.data.dataReady.callback = dataready_callback;
    recpumpSettings.data.dataReady.context = inHandle->lowRecEvent;
    recpumpSettings.index.dataReady.callback = dataready_callback; /* same callback */
    recpumpSettings.index.dataReady.context = inHandle->lowRecEvent; /* same event */
    recpumpSettings.data.overflow.callback = overflow_callback;
    recpumpSettings.data.overflow.context = "data";
    recpumpSettings.index.overflow.callback = overflow_callback;
    recpumpSettings.index.overflow.context = "index";
    NEXUS_Recpump_SetSettings(inHandle->lowRecPump, &recpumpSettings);

	
	return NSK2HDI_STATUS_OK;
	
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_Close(unsigned long xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;
	
	NSK2HDI_Test_RecPb_UnInit(xconn);
	
	hXConn->ioChHandle = NULL;
	BKNI_Free(inHandle);
	
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_UnInit(unsigned long xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;

	NEXUS_Recpump_Close(inHandle->lowRecPump );
	NEXUS_Recpump_Close(inHandle->upRecPump );
	NEXUS_Playpump_Close(inHandle->playpump );
	

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_StartPb(NDS_ULONG xconn,const NDS_UBYTE *inPacket,NDS_ULONG inSize)
{
	const void *data_buffer, *index_buffer;
	size_t data_buffer_size, index_buffer_size;
	void *buffer;
	size_t buffer_size;
	int n = 188 ;
	NEXUS_Error rc;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;

#if 0
	NEXUS_Playpump_Start(inHandle->playpump);

	if (NEXUS_Playpump_GetBuffer(inHandle->playpump, &buffer, &buffer_size))
		return NSK2HDI_STATUS_FAILED;

	if ( inHandle->settings.ioFormat == XConnection_RecPb_eFile)
	{
		FILE *play_file;
		
		/* use stdio for file I/O to keep the example simple. */
		play_file = fopen((const char *)inPacket, "rb");
		if (!play_file) {
			fprintf(stderr, "can't open file:%s\n", inPacket);
			goto error;
		}

		n = fread(buffer, 1, buffer_size, play_file);

		if ( n == (int)buffer_size )
			BDBG_ERR(("Input File size > Playbck Buffer( %d ). Only send first %d bytes \n", buffer_size, buffer_size ));
error:	
		fclose(play_file);
		
	}else { /* if ( inHandle->settings.ioFormat == XConnection_RecPb_eBuffer) */
		BKNI_Memcpy(buffer,inPacket,inSize);
		n = inSize ;
	}	
		
	
	BDBG_MSG(("buffer = %p Buffer size = %d\n" ,buffer, buffer_size));	
	{
		int i;
					
		BDBG_MSG(("Send packets in Rave Buffer (size = %d ) : \n", n));
		for (i = 0 ; i <  n ; i++ )
		{
		   if ( i %16 == 0 )   printf (" \n");
		   BDBG_MSG(("%02x ", *((unsigned char*)buffer+i)));
		}  
	}	
 
	rc = NEXUS_Playpump_ReadComplete(inHandle->playpump, 0, n);
	BDBG_ASSERT(!rc);
	NEXUS_Playpump_Flush(inHandle->playpump);
	BDBG_ASSERT(!rc);

	BDBG_MSG(("played %d bytes\n", n));
 
#if 0
	while (1)  {
		if (NEXUS_Recpump_GetDataBuffer(inHandle->recpump, &data_buffer, &data_buffer_size))
			break;

/*in NSK2 test , We do not care index*/ 	
		if (NEXUS_Recpump_GetIndexBuffer(inHandle->recpump, &index_buffer, &index_buffer_size))
			break;

		
		if (data_buffer_size == 0 && index_buffer_size == 0) {
			BKNI_WaitForEvent(inHandle->record_event, BKNI_INFINITE);
			continue;
		}
		   
		if (data_buffer_size) {
{
	int i;
				
	printf ("Receive packets in Rave Buffer (size = %d ) : \n", data_buffer_size);
	for (i = 0 ; i <  data_buffer_size ; i++ )
	{
	   if ( i %16 == 0 )   printf (" \n");
	   printf ("%02x ", *((unsigned char*)data_buffer+i));
	}  
}	
/*			
			BKNI_Memcpy( upperdestpkt ,data_buffer, 188);
			BKNI_Memcpy( lowerdestpkt ,data_buffer + 188, 188);
			NEXUS_Recpump_DataWriteComplete(inHandle->recpump, 188 * 2 );
		
			return NSK2HDI_STATUS_OK;
*/				
		}

/*in NSK2 test , We do not care index*/
/*		
		if (index_buffer_size) {
			n = fwrite(index_buffer, 1, index_buffer_size, index_file);
			if (n < 0) goto error;
			NEXUS_Recpump_IndexWriteComplete(recpump, n);
		}
*/		
	}
#endif
#else
    printf ("###################NSK2HDI_Test_RecPb_StartPb NOT IMPLEMENTED#########\n");
#endif
	return NSK2HDI_STATUS_OK;

}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_StopPb(NDS_ULONG xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;
	
    NEXUS_Playpump_Stop(inHandle->playpump);

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_AddRecPid(NDS_ULONG xconn,NDS_ULONG pid)
{
#if 0	/*Todo : Fix it later 09/02/2011 */
    NEXUS_RecpumpAddPidChannelSettings addPidChannelSettings;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;

	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].pid = pid;

	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh = NEXUS_Playpump_OpenPidChannel(inHandle->playpump, pid , NULL);

	NEXUS_Recpump_GetDefaultAddPidChannelSettings(&addPidChannelSettings);
	addPidChannelSettings.useRPipe = false;
	NEXUS_Recpump_AddPidChannel(inHandle->upRecPump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh, &addPidChannelSettings);
	addPidChannelSettings.useRPipe = true;
	NEXUS_Recpump_AddPidChannel(inHandle->lowRecPump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh, &addPidChannelSettings);
#endif

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_RmoveRecPid(NDS_ULONG xconn,NDS_ULONG pid)
{
#if 0		/*Todo : Fix it later 09/02/2011 */
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;

	if ( hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].pid != pid  )
		return NSK2HDI_STATUS_INVALID_REQUEST;
	
	NEXUS_Playpump_Stop(inHandle->playpump);
	NEXUS_Recpump_Stop(inHandle->upRecPump);
	NEXUS_Recpump_Stop(inHandle->lowRecPump);

	NEXUS_Recpump_RemovePidChannel(inHandle->upRecPump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh);
	NEXUS_Recpump_RemovePidChannel(inHandle->lowRecPump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh);
	NEXUS_Playpump_ClosePidChannel(inHandle->playpump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh);
#endif
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_StartRec(NDS_ULONG xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;
	
	NEXUS_Recpump_Start(inHandle->upRecPump);
	NEXUS_Recpump_Start(inHandle->lowRecPump);
	
	return NSK2HDI_STATUS_OK;
}


	
#if 1
NSK2HDI_STATUS NSK2HDI_Test_P_RecPb_StopRec(NEXUS_RecpumpHandle recpump,BKNI_EventHandle recEvent,XConnection_RecPb_eIO ioFormat, NDS_UBYTE *outPacket,NDS_ULONG *outSize)
#else
NSK2HDI_STATUS NSK2HDI_Test_RecPb_StopRec(NDS_ULONG xconn,NDS_UBYTE *outPacket,NDS_ULONG *outSize)
#endif
{
	const void *data_buffer, *index_buffer;
	size_t data_buffer_size, index_buffer_size;
	int n ;
/*	
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;
*/

#if 0
	while (1)  {
		if (NEXUS_Recpump_GetDataBuffer(recpump, &data_buffer, &data_buffer_size))
			break;

/*in NSK2 test , We do not care index*/ 	
		if (NEXUS_Recpump_GetIndexBuffer(recpump, &index_buffer, &index_buffer_size))
			break;

		
		if (data_buffer_size == 0 && index_buffer_size == 0) {
			BKNI_WaitForEvent(recEvent, BKNI_INFINITE);
			continue;
		}
		   
		if (data_buffer_size) {
{
	int i;
				
	printf ("Receive packets in Rave Buffer (size = %d ) : \n", data_buffer_size);
	for (i = 0 ; i <  (int)data_buffer_size ; i++ )
	{
	   if ( i %16 == 0 )   printf (" \n");
	   printf ("%02x ", *((unsigned char*)data_buffer+i));
	}  
}	

		if ( ioFormat == XConnection_RecPb_eFile ) {
			FILE *data_file;
/*			
			FILE *index_file;
*/			
				
			data_file = fopen((const char *)outPacket, "wb");
			if (!data_file) {
				fprintf(stderr, "can't open data file:%s\n", outPacket);
				goto error;
			}
/*			
			index_file = fopen(index, "wb");
			if (!index_file) {
				fprintf(stderr, "can't open index file:%s\n", index);
				goto error;
			}
*/			
			
			n = fwrite(data_buffer, 1, data_buffer_size, data_file);
			if (n < 0) goto error;

/*
			n = fwrite(index_buffer, 1, index_buffer_size, index_file);
			if (n < 0) goto error;
*/			
			
error:
			fclose(data_file);
/*			
			fclose(index_file);
*/			
		}else {
			if ( *outSize > data_buffer_size )  *outSize = data_buffer_size;
			BKNI_Memcpy( outPacket ,data_buffer, *outSize);
		}

		/*If the output buffer size is small, we discard the rest data. So the Rave buffer is empty for next test*/
		NEXUS_Recpump_DataWriteComplete(recpump, data_buffer_size );	
		NEXUS_Recpump_IndexWriteComplete(recpump, index_buffer_size);

		break;
		
/*			
			BKNI_Memcpy( upperdestpkt ,data_buffer, 188);
			BKNI_Memcpy( lowerdestpkt ,data_buffer + 188, 188);
			NEXUS_Recpump_DataWriteComplete(recpump, 188 * 2 );
		
			return NSK2HDI_STATUS_OK;
*/				
		}

/*in NSK2 test , We do not care index*/
/*		
		if (index_buffer_size) {
			n = fwrite(index_buffer, 1, index_buffer_size, index_file);
			if (n < 0) goto error;
			NEXUS_Recpump_IndexWriteComplete(recpump, n);
		}
*/		
	}
	

    NEXUS_Recpump_Stop(recpump);
#else
    printf ("################NSK2HDI_Test_P_RecPb_StopRec NOT IMPLEMENTED ##########\n");
#endif
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_RecPb_StopRec(NDS_ULONG xconn,NDS_UBYTE *upPacket,NDS_ULONG *upSize,NDS_UBYTE *lowPacket,NDS_ULONG *lowSize)
{
		XConnection_t *hXConn = (XConnection_t *)xconn; 
		NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;

		NSK2HDI_Test_P_RecPb_StopRec(inHandle->upRecPump,inHandle->upRecEvent,inHandle->settings.ioFormat,upPacket,upSize);
		
		NSK2HDI_Test_P_RecPb_StopRec(inHandle->lowRecPump,inHandle->lowRecEvent,inHandle->settings.ioFormat,lowPacket,lowSize);

		return NSK2HDI_STATUS_OK;
}



#if 1
NSK2HDI_STATUS NSK2HDI_Test_StartFilteringEsPID(NDS_ULONG xconn,NDS_USHORT es_pid)
{
	return NSK2HDI_Test_RecPb_AddRecPid(xconn, es_pid) ;
}

NSK2HDI_STATUS NSK2HDI_Test_StopFilteringEsPID(NDS_ULONG xconn,NDS_USHORT es_pid)
{
	return NSK2HDI_Test_RecPb_RmoveRecPid(xconn, es_pid) ;
}

NSK2HDI_STATUS NSK2HDI_Test_AllocateSinglePacketProcessingXConnection(
	NSK2HDI_HANDLE CmChannelTable_handle,
	unsigned long *xconn)
{
	RecPbSettings recPbSettings;
	XConnSettings_t XConnSettings;

	BSTD_UNUSED(CmChannelTable_handle);

	NSK2HDI_TEST_CALL(NSK2HDI_Test_XConnection_GetDefaultSettings(&XConnSettings));
	NSK2HDI_TEST_CALL(NSK2HDI_Test_XConnection_Open( xconn , &XConnSettings));

	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_GetDefaultSettings( &recPbSettings));
	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_Open( *xconn, &recPbSettings));
	
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_DeallocateSinglePacketProcessingXConnection(
	unsigned long xconn)
{
	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_Close(xconn));
	NSK2HDI_TEST_CALL(NSK2HDI_Test_XConnection_Close(xconn));
	
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_ProcessSinglePacket(
	unsigned long xconn,
	const NDS_UBYTE *inpkt,
	NDS_UBYTE *lowerdestpkt,
	NDS_UBYTE *upperdestpkt,
	NDS_ULONG *outputsvalid)
{
	int size = 188 ;

	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_StartRec(xconn));

	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_StartPb(xconn, inpkt , size));

	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_StopPb(xconn));

	NSK2HDI_TEST_CALL(NSK2HDI_Test_RecPb_StopRec(xconn, upperdestpkt, (NDS_ULONG *)&size,lowerdestpkt, (NDS_ULONG *)&size));
/*
	NSK2HDI_Test_RecPb_StopPb(xconn, lowerdestpkt, &size);
*/
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_CmChannelTable_SetProfile(
	NSK2HDI_HANDLE CmChannelTable_handle,
	NDS_ULONG group_num,
	NSK2HDI_CM_CHANNEL_GROUP *group)
{
	return NSK2HDI_STATUS_OK;

}
#endif

int Nsk2hdi_Test_901(void) 
{
	unsigned long xconn;
/*
	RecPbSettings recPbSettings;
	NSK2HDI_TEST_RecPb_t	*inHandle;
*/	
		
#if NEXUS_HAS_RECORD
/*
    NEXUS_RecpumpHandle recpump;
    NEXUS_RecpumpSettings recpumpSettings;
    NEXUS_RecpumpAddPidChannelSettings addPidChannelSettings;
    NEXUS_PidChannelHandle pidCh0;
    NEXUS_PlaybackPidChannelSettings pidCfg0;
    NEXUS_RecordSettings recordCfg;
*/ 
/*
int n;
FILE *data_file;
FILE *index_file;
FILE *play_file;
*/
unsigned int es_pid = 805;
unsigned long outputsValid;
#if 0
unsigned char inpkt[] = "TS__6.bin";
unsigned char lowerdestpkt[] = "TS_Lower.bin" ;
unsigned char upperdestpkt[] = "TS_Upper.bin" ;

#else
    const char *upFname = "upperPath.bin";
	const char *lowFname = "lowerPath.bin";
/*    const char *index = "test.nav"; */
    const char *playfname = "TS__6.bin";
#endif	
	
/*
    NEXUS_PlaypumpHandle playpump;
    NEXUS_PlaypumpSettings playpumpSettings;
   
    NEXUS_PlaybackSettings playbackSettings;
	  
    NEXUS_PlatformSettings platformSettings;
*/    
#if 0
/*
    NEXUS_KeySlotHandle dataKeyHandle = NULL;
    NEXUS_SecurityKeySlotSettings keySlotSettings;    
*/    
    NEXUS_PidChannelStatus pidStatus;
    unsigned int dataPID;
#endif
/*
    BKNI_EventHandle playback_event,record_event;
*/    
/*	
    NEXUS_RecpumpOpenSettings RecpumpOpenSettings; 
*/

/*	
	unsigned char inpkt[] = 	{
			0x47, 0x43, 0x25, 0xD1, 0x97, 0xF8, 0x4D, 0x9C, 0xE0, 0x0A, 0x87, 0x0C,
			0xF3, 0xB0, 0x00, 0x3A, 0xB2, 0x2C, 0x8F, 0xF5, 0x04, 0xD9, 0x54, 0x29,
			0x9E, 0xC7, 0xFD, 0x44, 0x3C, 0xFF, 0x06, 0xED, 0x66, 0x62, 0xED, 0xE6,
			0x2A, 0x71, 0xCD, 0xCA, 0x84, 0x39, 0x1B, 0xB5, 0x6C, 0x09, 0x6E, 0xF3,
			0xD3, 0x07, 0xEA, 0x50, 0xC4, 0x34, 0xBA, 0x4D, 0xA1, 0x84, 0x7E, 0x47,
			0x2F, 0x4E, 0x92, 0x54, 0xE6, 0x77, 0x4B, 0xFF, 0x5A, 0xA5, 0xD5, 0xB1,
			0x40, 0x3B, 0xEE, 0xA3, 0xB5, 0xD6, 0x2C, 0xE8, 0x77, 0xF8, 0xC9, 0x59,
			0x3B, 0x6E, 0xD4, 0x95, 0x9F, 0xC5, 0xCE, 0x73, 0xBF, 0x18, 0x39, 0x2C,
			0xFF, 0x7C, 0x62, 0x8B, 0x3A, 0xEB, 0x8C, 0x37, 0x42, 0xB4, 0x03, 0xCE,
			0xF1, 0x61, 0xF6, 0xD5, 0x47, 0x6D, 0xFF, 0xA3, 0x61, 0x54, 0x95, 0x32,
			0x2A, 0x09, 0x29, 0x59, 0xDF, 0xFC, 0x29, 0x9D, 0xFA, 0xCE, 0x40, 0xA5,
			0x13, 0x47, 0x59, 0xEF, 0x77, 0x61, 0x26, 0x02, 0x80, 0x02, 0x97, 0x07,
			0x1C, 0x4D, 0x2A, 0xB7, 0xBC, 0x9E, 0x5A, 0x63, 0xA7, 0x97, 0x38, 0x17,
			0x4D, 0xF1, 0xE6, 0xBC, 0xFE, 0x25, 0xA0, 0x70, 0x00, 0x4F, 0xCD, 0x6C,
			0xB0, 0x69, 0x87, 0xF4, 0x43, 0x2C, 0xC9, 0x1D, 0xF9, 0x8F, 0x07, 0xF0,
			0xB1, 0xAC, 0xF4, 0xBB, 0x36, 0xAF, 0x69, 0x12
		};
*/		
#if 0
    /* Bring up all modules for a platform in a default configuraiton for this platform */
    NEXUS_Platform_GetDefaultSettings(&platformSettings);
    platformSettings.openFrontend = false;
    NEXUS_Platform_Init(&platformSettings);

    /* use stdio for file I/O to keep the example simple. */
    play_file = fopen(playfname, "rb");
    if (!play_file) {
        fprintf(stderr, "can't open file:%s\n", fname);
        goto error;
    }
#endif

#if 1
	NSK2HDI_Test_Nsk2_Open(&gDevice,"TS.hex");
/*	gNskhandle = gDevice.Nsk_handle; */
	NSK2HDI_Test_AllocateSinglePacketProcessingXConnection(NULL,&xconn);
#else
    /* set up the source */
    BKNI_CreateEvent(&playback_event);
    playpump = NEXUS_Playpump_Open(0, NULL);
    NEXUS_Playpump_GetSettings(playpump, &playpumpSettings);
	
    playpumpSettings.dataCallback.callback = play_callback;
    playpumpSettings.dataCallback.context = playback_event;
    /* set a stream format, it could be any audio video transport type or file format, i.e NEXUS_TransportType_eMp4, NEXUS_TransportType_eAvi ... */
    playpumpSettings.transportType = NEXUS_TransportType_eTs;
/*	
    playpumpSettings.allPass=true;
    playpumpSettings.acceptNullPackets=true;
*/    
    NEXUS_Playpump_SetSettings(playpump, &playpumpSettings);

	NEXUS_Playpump_GetDefaultOpenPidChannelSettings(&pidCfg0);
	pidCfg0.pidSettings.pidSettings.pidChannelIndex = 16 + PLAYMUMP_INDEX;
	pidCh0 = NEXUS_Playpump_OpenPidChannel(playpump, dataPid , NULL);

    BKNI_CreateEvent(&record_event);

    NEXUS_Recpump_GetDefaultOpenSettings( &RecpumpOpenSettings );
    RecpumpOpenSettings.data.dataReadyThreshold = 256;	
    RecpumpOpenSettings.data.atomSize = 0 ; 
    recpump = NEXUS_Recpump_Open(0, &RecpumpOpenSettings);
#endif  

#if 0
    data_file = fopen(fname, "wb");
    if (!data_file) {
        fprintf(stderr, "can't open data file:%s\n", fname);
        goto error;
    }
    index_file = fopen(index, "wb");
    if (!index_file) {
        fprintf(stderr, "can't open index file:%s\n", index);
        goto error;
    }
#endif
	
#if 0
    NEXUS_Recpump_GetSettings(recpump, &recpumpSettings);
    recpumpSettings.data.dataReady.callback = dataready_callback;
    recpumpSettings.data.dataReady.context = record_event;
    recpumpSettings.index.dataReady.callback = dataready_callback; /* same callback */
    recpumpSettings.index.dataReady.context = record_event; /* same event */
    recpumpSettings.data.overflow.callback = overflow_callback;
    recpumpSettings.data.overflow.context = "data";
    recpumpSettings.index.overflow.callback = overflow_callback;
    recpumpSettings.index.overflow.context = "index";
    NEXUS_Recpump_SetSettings(recpump, &recpumpSettings);

#endif 

#if 1
	NSK2HDI_Test_StartFilteringEsPID(xconn,es_pid);
#else
    NEXUS_Recpump_GetDefaultAddPidChannelSettings(&addPidChannelSettings);
/*	
    addPidChannelSettings.pidType = NEXUS_PidType_eVideo;
    addPidChannelSettings.pidTypeSettings.video.index = true;
    addPidChannelSettings.pidTypeSettings.video.codec = NEXUS_VideoCodec_eMpeg2;
*/    
    NEXUS_Recpump_AddPidChannel(recpump, pidCh0, &addPidChannelSettings);
#endif



/***************************************************************************************
	Config NSK2 
***************************************************************************************/
#if 0
inHandle->videoPid = es_pid ;
inHandle->audioPid = 0xaaa ;	/*Not used in this test*/
inHandle->esaSelection = NSK2HDI_eALGORITHM_DVB_CSA2;
inHandle->inputBand = 0;
inHandle->parseBand = 0;
#endif
	NSK2HDI_Test_RecPb_ConfigCA(xconn);


#if 1
/*
	NSK2HDI_Test_ProcessSinglePacket(xconn,inpkt,lowerdestpkt,upperdestpkt,&outputsvalid);
*/
	NSK2HDI_Test_ProcessSinglePacket(xconn,(NDS_BYTE *)playfname,(NDS_BYTE *)lowFname,(NDS_BYTE *)upFname,&outputsValid);

#else
      NEXUS_Recpump_Start(recpump);

      NEXUS_Playpump_Start(playpump);

/*
	n = fread(inpkt, 1, 188, play_file);

*/
	{
        const void *data_buffer, *index_buffer;
        size_t data_buffer_size, index_buffer_size;
        void *buffer;
        size_t buffer_size;
        int n;
        NEXUS_Error rc;

/*
	while (1) {
*/	
        if (NEXUS_Playpump_GetBuffer(playpump, &buffer, &buffer_size))
/*			
            break;
        if (buffer_size == 0) {
            BKNI_WaitForEvent(playback_event, BKNI_INFINITE);
            continue;
        	}	
	}      
*/	

        /* The first call to get_buffer will return the entire playback buffer.
        If we use it, we're going to have to wait until the descriptor is complete,
        and then we're going to underflow. So use a max size. */
#define MAX_READ (188*1024)
        if (buffer_size > MAX_READ)
            buffer_size = MAX_READ;

        n = fread(buffer, 1, buffer_size, play_file);
        if (n < 0) goto error;
        if (n == 0) {
            /* wait for the decoder to reach the end of the content before looping */
            fseek(play_file, 0, SEEK_SET);
            NEXUS_Playpump_Flush(playpump);
        }
        else {
            rc = NEXUS_Playpump_ReadComplete(playpump, 0, n);
            BDBG_ASSERT(!rc);
            printf("played %d bytes\n", n);
        }


	while (1)  {

/*Now get the data in XPT */
	  if (NEXUS_Recpump_GetDataBuffer(recpump, &data_buffer, &data_buffer_size))
            break;
        if (NEXUS_Recpump_GetIndexBuffer(recpump, &index_buffer, &index_buffer_size))
            break;
        if (data_buffer_size == 0 && index_buffer_size == 0) {
            BKNI_WaitForEvent(record_event, BKNI_INFINITE);
            continue;
		}
	       
   	if (data_buffer_size) {
   		n = fwrite(data_buffer, 1, data_buffer_size, data_file);
   		if (n < 0) goto error;
   		NEXUS_Recpump_DataWriteComplete(recpump, n);
		goto error;
   	}
   	if (index_buffer_size) {
   		n = fwrite(index_buffer, 1, index_buffer_size, index_file);
   		if (n < 0) goto error;
   		NEXUS_Recpump_IndexWriteComplete(recpump, n);
   	}
/*
    printf("press ENTER to stop record\n");
    getchar();
 */	
     }
}

	n = fwrite(lowerdestpkt, 1, 188, data_file);
	if (n < 0) goto error;

	n = fwrite(upperdestpkt, 1, 188, index_file);
	if (n < 0) goto error;
#endif


    printf("press ENTER to stop record\n");
    getchar();
	getchar();

	NSK2HDI_Test_RecPb_RemoveCA(xconn);
	NSK2HDI_Test_StopFilteringEsPID(xconn,es_pid);
	
#if 0
    NEXUS_Playpump_Stop(playpump);
    NEXUS_Recpump_Stop(recpump);
#endif

	NSK2HDI_Test_DeallocateSinglePacketProcessingXConnection(xconn);
	NSK2HDI_Test_Nsk2_Close(&gDevice);
/*
    fclose(play_file);
    fclose(data_file);
    fclose(index_file);
*/
#endif
    return 0;
}


NSK2HDI_STATUS NSK2HDI_Test_RecPb_ConfigCA(NDS_ULONG xconn)
{
#if 0	/*Todo : Fix it later 09/02/2011 */
		XConnection_t *hXConn = (XConnection_t *)xconn; 
		NSK2HDI_TEST_RecPb_t	*inHandle = hXConn->ioChHandle ;
		unsigned char desc[3];

#if 0
printf ("Step 0 \n");	
		/*Open NSK2HDI module */
	    inHandle->Nsk2Hdi_handle = NEXUS_Nsk2hdiModule_Init(NULL);
	    if ( !inHandle->Nsk2Hdi_handle )
	    {
	        printf("Unable to init Nsk2hdi");
	        return -1;
	    }

/*	a. Get a registration of the CA SoC device, open CA SoC Group device,	NSK device, CmChannel Table device. 	*/
printf ("Step 1 \n");	
		/*Open SOC Device*/
		Nsk2hdi_CaSoCGroupDevice_Open ( 0 , &inHandle->CaSoCGroup_handle);
		
printf ("Step 2 \n");	
		/*Open NSK Device*/
		gDevice.vTable.Nsk_Open ( 0 , &inHandle->Nsk_handle);

		/* Setup R Region */
		#if 0
		inHandle->rRegionSize = 16 * 1024; /*  BXPT_MessageBufferSize_e16kB  */
		inHandle->rRegionStart = ( uint32_t ) BMEM_AllocAligned( inHandle->hMem , inHandle->rRegionSize, 10, 0 ); 
		#endif 
/*		
	 	NSK2Test_SetUp_RG_Region( inHandle->rRegionStart , inHandle->rRegionStart + inHandle->rRegionSize );	
*/	 	
#endif

printf ("Step 3 \n");	
			
		/*NSK2 Initialization */
		NSK2Test_NskInit(gDevice.Nsk_handle,"TS.hex");

printf ("Step 4 \n");	

		/* Confirm BasicInitialization Complete */
		gDevice.vTable.Nsk_BasicInitializationComplete( gDevice.Nsk_handle, 0);

#if 0
printf ("Step 5 \n");	

/*	b. Set a profile for the CmChannel Table device, enumerate the CmChannel Tables and open them.	*/
		/*Open Transport CmChannel Table Devie*/
		Nsk2hdi_CmChannelTableDevice_Open (  0 , &inHandle->CmChannelTable_handle);

printf ("Step 6 \n");	

/*	c. Call Nsk2hdi_Test_AllocateSinglePacketProcessingXConnection				*/
		/*Open Xconnection */
/*
		Nsk2hdi_Test_AllocateSinglePacketProcessingXConnection(inHandle->CmChannelTable_handle,
																				&inHandle->xconnextion);
*/
printf ("Step 7 \n");	
/*
		inHandle->xconnextion->inputBand = inHandle->inputBand ;
		inHandle->xconnextion->parseBand = inHandle->settings.parserBand;
*/
#endif

/*	d. Call Nsk2hdi_CmChannelDevice_Open										*/
		/*Alloacate CmChannel Device A */
		gDevice.vTable.CmC_Open ( gDevice.CmChGroup[0].device_id , &(hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCmChnl));

printf ("Step 8 \n");	

/*	e. Call Nsk2hdi_CmChannelDevice_Configure									*/
		/*Configure CmChannel Device A */
		desc[0] = NSK2HDI_CMCHANNEL_ALGORITHM_DESC_TAG;
		desc[1] = 1;
		desc[2] = inHandle->settings.esaSelection;
		gDevice.vTable.CmC_Configure( hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCmChnl, 
/*                                           inHandle->settings.esaSelection,  */
                                           0, 
                                           NULL,
                                           sizeof(desc), 
                                           desc,
                                           0, 
                                           NULL);	
 
printf ("Step 9 \n");	
/*	f. Call Nsk2hdi_CaPIDProxy_Open 											*/
		/*Allocate CaPidProxy Device*/
		gDevice.vTable.CaPP_Open (xconn , &(hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCaPidProxy));
		/*Optional: Config PidProxy Device*/

	
printf ("Step 10 \n");	
/*	g. Call Nsk2hdi_CaPIDProxy_SetPrimaryStream 								*/
		/*Add Video Pid with CmChannel Device A*/
		gDevice.vTable.CaPP_SetPrimaryStreamPID(hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCaPidProxy,
												hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].pid);
		gDevice.vTable.CaPP_SetPrimaryStreamCmChannel(hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCaPidProxy,
													hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCmChnl);

/*	h. Cause NSK to output transport mode KTE									*/
		/*NSK2 Load CW and Switches */
	
		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCmChnl,
							2,
							0,
							16,
							CW_TS);



		NSK2HDI_Test_LoadCW(xconn,
							gDevice.Nsk_handle,
							hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCmChnl,
							3,
							0,
							16,
							CW_TS);


	
/*	k. Call Nsk2hdi_Test_ProcessSinglePacke 									*/
		/*Play streams or run Playpump*/
		/*Stop Record */
		/*Compare Result*/

#endif	
	return NSK2HDI_STATUS_OK;

}


NSK2HDI_STATUS NSK2HDI_Test_RecPb_RemoveCA(NDS_ULONG xconn)
{
#if 0	/*Todo : Fix it later 09/02/2011 */
		XConnection_t *hXConn = (XConnection_t *)xconn; 

		/*Optional:Remove Secondary Pid*/
		/*Optional:Close CmChannel Device B*/

/*	l. Call Nsk2hdi_CaPIDProxy_RemovePrimaryStream */
		/*Remove Primary Pid*/
		gDevice.vTable.CaPP_RemovePrimaryStreamCmChannel(hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCaPidProxy );

/*	m. Call Nsk2hdi_CmChannelDevice_Close */
		/*Close CmChannel Device A*/
		gDevice.vTable.CmC_Close(hXConn->cmChInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCmChnl);

/*	n. Call Nsk2hdi_Test_DeallocateSinglePacketProcessingXConnection */
		/*Close Xconnection */
/*
		Nsk2hdi_Test_DeallocateSinglePacketProcessingXConnection(inHandle->xconnextion);
*/		

		/*Close CaPidProxy Device*/
		gDevice.vTable.CaPP_Close (hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hCaPidProxy);
#if 0
		/*Close Transport CmChannel Table Devie*/
		Nsk2hdi_CmChannelTableDevice_Close ( inHandle->CmChannelTable_handle);
		
		/*Close NSK Device*/
		gDevice.vTable.Nsk_Close (inHandle->Nsk_handle);	
		
		/*Close SOC Device*/
		Nsk2hdi_CaSoCGroupDevice_Close ( inHandle->CaSoCGroup_handle);
		
		/*Close NSK2HDI module */
		NEXUS_Nsk2hdiModule_Uninit();
#endif		
#endif

	return NSK2HDI_STATUS_OK;
}



