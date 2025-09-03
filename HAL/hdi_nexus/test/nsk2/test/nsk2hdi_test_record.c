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
#include "nsk2hdi_test_func.h" 
#include "nsk2hdi_test_record.h" 
extern unsigned char CW_TS[];


BDBG_MODULE(nsk2hdi);

#define BDBG_MSG(x) printf x
#define PLAYMUMP_INDEX 0

extern NSK2HDI_TEST_Device_t gDevice;
/*extern NSK2HDI_HANDLE	gNskhandle ;*/

#if 0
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
#endif

NSK2HDI_STATUS NSK2HDI_Test_Record_GetDefaultSettings(RecordSettings *pSettings)
{
#if NEXUS_HAS_PLAYBACK
    BKNI_Memset(pSettings, 0, sizeof(*pSettings));
	pSettings->esaSelection = NSK2HDI_SPROFILE_DVB_CSA2;
	pSettings->ioFormat = XConnection_Record_eFile;
#endif
	
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_Record_Open(NDS_ULONG xconn,RecordSettings *pSettings)
{
	NSK2HDI_STATUS errCode = NSK2HDI_STATUS_OK;
    
#if NEXUS_HAS_PLAYBACK 
	NSK2HDI_TEST_Record_t	*recordHandle ; 
	XConnection_t *hXConn = (XConnection_t *)xconn; 

	/* Alloc memory from the system heap */
	if ((recordHandle = ( NSK2HDI_TEST_Record_t *) BKNI_Malloc( sizeof(  NSK2HDI_TEST_Record_t))) == NULL) {
		/* wrap initially detected error code */
		errCode = NSK2HDI_STATUS_OUT_OF_MEMORY;
		goto NSK2HDI_P_DONE_LABEL;
	}

	BKNI_Memset(recordHandle, 0, sizeof(  NSK2HDI_TEST_Record_t ));
	
	recordHandle->settings = *pSettings ;
	
	hXConn->ioChHandle = recordHandle;

	NSK2HDI_TEST_CALL(NSK2HDI_Test_Record_Init(xconn));

#endif
	
NSK2HDI_P_DONE_LABEL:
	return errCode;

}


NSK2HDI_STATUS NSK2HDI_Test_Record_Init(unsigned long xconn)
{
#if 0	/*Todo : Fix it later 09/02/2011 */

#if 0
	NEXUS_PlaypumpSettings playpumpSettings;
	NEXUS_RecpumpSettings recpumpSettings;
	NEXUS_RecpumpOpenSettings RecpumpOpenSettings; 
/*
	NEXUS_PlaypumpHandle playpump;
	NEXUS_RecpumpHandle recpump;
	BKNI_EventHandle playback_event,record_event; 
*/	
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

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


    BKNI_CreateEvent(&inHandle->recordEvent);

    NEXUS_Recpump_GetDefaultOpenSettings( &RecpumpOpenSettings );
    RecpumpOpenSettings.data.dataReadyThreshold = 256;	
    RecpumpOpenSettings.data.atomSize = 0 ; 
    inHandle->recordPump = NEXUS_Recpump_Open(0, &RecpumpOpenSettings);
    

    NEXUS_Recpump_GetSettings(inHandle->recordPump, &recpumpSettings);
    recpumpSettings.data.dataReady.callback = dataready_callback;
    recpumpSettings.data.dataReady.context = inHandle->recordEvent;
    recpumpSettings.index.dataReady.callback = dataready_callback; /* same callback */
    recpumpSettings.index.dataReady.context = inHandle->recordEvent; /* same event */
    recpumpSettings.data.overflow.callback = overflow_callback;
    recpumpSettings.data.overflow.context = "data";
    recpumpSettings.index.overflow.callback = overflow_callback;
    recpumpSettings.index.overflow.context = "index";
    NEXUS_Recpump_SetSettings(inHandle->recordPump, &recpumpSettings);
#else
/*
    NEXUS_FilePlayHandle file;
    NEXUS_PlaypumpHandle playpump;
    NEXUS_PlaybackHandle playback;
    NEXUS_FileRecordHandle file;
    NEXUS_RecpumpHandle recpump;
    NEXUS_RecordHandle record;
*/    
    NEXUS_RecordSettings recordSettings;
	NEXUS_RecordPidChannelSettings pidSettings;
#if 0	
    NEXUS_PlaybackSettings playbackSettings;
    NEXUS_PlaybackPidChannelSettings playbackPidSettings;
#else	
    NEXUS_ParserBand parserBand = NEXUS_ParserBand_e0;
    NEXUS_ParserBandSettings parserBandSettings;
    NEXUS_PidChannelSettings pidCfg0;
#endif

	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

#if 0
	inHandle->hPlaypump = NEXUS_Playpump_Open(0, NULL);
	assert(inHandle->hPlaypump);
	inHandle->hPlayback = NEXUS_Playback_Create();
	assert(inHandle->hPlayback);

	inHandle->hPlayFile = NEXUS_FilePlay_OpenPosix(inHandle->settings.playFileName, NULL);
	if (!inHandle->hPlayFile) {
		fprintf(stderr, "can't open file:%s\n", inHandle->settings.playFileName);
		return -1;
	}

    NEXUS_Playback_GetSettings(inHandle->hPlayback, &playbackSettings);
    playbackSettings.playpump = inHandle->hPlaypump;
    /* set a stream format, it could be any audio video transport type or file format, i.e NEXUS_TransportType_eMp4, NEXUS_TransportType_eAvi ... */
    playbackSettings.playpumpSettings.transportType = NEXUS_TransportType_eTs;
/*	
    playbackSettings.stcChannel = stcChannel;
*/    
    NEXUS_Playback_SetSettings(inHandle->hPlayback, &playbackSettings);
#else
	NEXUS_ParserBand_GetSettings(parserBand, &parserBandSettings);
	parserBandSettings.sourceType = NEXUS_ParserBandSourceType_eInputBand;
	NEXUS_Platform_GetStreamerInputBand(0, &parserBandSettings.sourceTypeSettings.inputBand);
	parserBandSettings.transportType = NEXUS_TransportType_eTs;
/*	
	parserBandSettings.allPass=true;
	parserBandSettings.acceptNullPackets=true;
*/	
	NEXUS_ParserBand_SetSettings(parserBand, &parserBandSettings);

#endif

	inHandle->hRecpump = NEXUS_Recpump_Open(0, NULL);
	inHandle->hRecord = NEXUS_Record_Create();

	NEXUS_Record_GetSettings(inHandle->hRecord, &recordSettings);
	recordSettings.recpump = inHandle->hRecpump;
	NEXUS_Record_SetSettings(inHandle->hRecord, &recordSettings);

	inHandle->hRecFile = NEXUS_FileRecord_OpenPosix(inHandle->settings.recFileName, /* NULL  */ "stream.nav");
	if (!inHandle->hRecFile) {
		fprintf(stderr, "can't open file:%s\n", inHandle->settings.recFileName);
		return -1;
	}

    /* Open the audio and video pid channels */
	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].pid = inHandle->settings.recPid;

#if 0	

    NEXUS_Playback_GetDefaultPidChannelSettings(&playbackPidSettings);
    playbackPidSettings.pidSettings.pidType = NEXUS_PidType_eVideo;
    playbackPidSettings.pidTypeSettings.video.codec = NEXUS_VideoCodec_eMpeg2; /* must be told codec for correct handling */
    playbackPidSettings.pidTypeSettings.video.index = true;
    playbackPidSettings.pidTypeSettings.video.decoder = videoDecoder;
    hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh = 
		NEXUS_Playback_OpenPidChannel(inHandle->hPlayback, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].pid , &playbackPidSettings);
/*
    NEXUS_Playback_GetDefaultPidChannelSettings(&playbackPidSettings);
    playbackPidSettings.pidSettings.pidType = NEXUS_PidType_eAudio;
    playbackPidSettings.pidTypeSettings.audio.primary = audioDecoder;
    audioPidChannel = NEXUS_Playback_OpenPidChannel(playback, 0x22, &playbackPidSettings);
*/
#else
	NEXUS_PidChannel_GetDefaultSettings(&pidCfg0) ;
	pidCfg0.pidChannelIndex = parserBand;  /* for allpass record, pidChannelIndex = parserBand number */
	/* The pid number is redundant here. */
	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].hPidCh = NEXUS_PidChannel_Open(parserBand, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].pid, &pidCfg0) ;

#endif	


	/* configure the video pid for indexing */
	NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
#if 0
	pidSettings.recpumpSettings.pidType = NEXUS_PidType_eVideo;
	pidSettings.recpumpSettings.pidTypeSettings.video.index = true;
	pidSettings.recpumpSettings.pidTypeSettings.video.codec = NEXUS_VideoCodec_eMpeg2;
	pidSettings.recpumpSettings.pidTypeSettings.video.pid = hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].pid ;
#endif	
	NEXUS_Record_AddPidChannel(inHandle->hRecord, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eVideoPrim].hPidCh, NULL /*&pidSettings*/);
#if 0
	/* the audio pid requires no special configuration */
	pidChannel[1] = NEXUS_PidChannel_Open(parserBand, 0x34, NULL);
	NEXUS_Record_AddPidChannel(record, pidChannel[1], NULL);
#endif
/*
	NEXUS_Playback_Start(inHandle->hPlayback, inHandle->hPlayFile, NULL);
*/

	NEXUS_Record_Start(inHandle->hRecord, inHandle->hRecFile);


#endif
#endif

	return NSK2HDI_STATUS_OK;
	
}

NSK2HDI_STATUS NSK2HDI_Test_Record_Close(unsigned long xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;
	
	NSK2HDI_Test_Record_UnInit(xconn);
	
	hXConn->ioChHandle = NULL;
	BKNI_Free(inHandle);
	
	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_Record_UnInit(unsigned long xconn)
{
#if NEXUS_HAS_PLAYBACK
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;
#if 0
	NEXUS_Recpump_Close(inHandle->recordPump );
	NEXUS_Playpump_Close(inHandle->playpump );
#else	
    NEXUS_Record_Stop(inHandle->hRecord);
    NEXUS_Record_RemoveAllPidChannels(inHandle->hRecord);
    NEXUS_FileRecord_Close(inHandle->hRecFile);
    NEXUS_Record_Destroy(inHandle->hRecord);
    NEXUS_Recpump_Close(inHandle->hRecpump);
	
    NEXUS_Playback_Stop(inHandle->hPlayback);
    NEXUS_FilePlay_Close(inHandle->hPlayFile);
    NEXUS_Playback_Destroy(inHandle->hPlayback);
    NEXUS_Playpump_Close(inHandle->hPlaypump);
#endif
#endif
	return NSK2HDI_STATUS_OK;
}

#if 0
NSK2HDI_STATUS NSK2HDI_Test_Record_StartPb(NDS_ULONG xconn,const NDS_UBYTE *inPacket,NDS_ULONG inSize)
{
#if 0
	const void *data_buffer, *index_buffer;
	size_t data_buffer_size, index_buffer_size;
	void *buffer;
	size_t buffer_size;
	int n = 188 ;
	NEXUS_Error rc;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

	NEXUS_Playpump_Start(inHandle->playpump);

	if (NEXUS_Playpump_GetBuffer(inHandle->playpump, &buffer, &buffer_size))
		return NSK2HDI_STATUS_FAILED;

	if ( inHandle->settings.ioFormat == XConnection_Record_eFile)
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
		
	}else { /* if ( inHandle->settings.ioFormat == XConnection_Record_eBuffer) */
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
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

	NEXUS_Playback_Start(inHandle->hPlayback, inHandle->hPlayFile, NULL);

#endif

	return NSK2HDI_STATUS_OK;

}

NSK2HDI_STATUS NSK2HDI_Test_Record_StopPb(NDS_ULONG xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;
	
    NEXUS_Playpump_Stop(inHandle->playpump);

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_Record_AddRecPid(NDS_ULONG xconn,NDS_ULONG pid)
{
#if 0
    NEXUS_RecpumpAddPidChannelSettings addPidChannelSettings;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].pid = pid;

	hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh = NEXUS_Playpump_OpenPidChannel(inHandle->playpump, pid , NULL);

	NEXUS_Recpump_GetDefaultAddPidChannelSettings(&addPidChannelSettings);
	addPidChannelSettings.useRPipe = false;
	NEXUS_Recpump_AddPidChannel(inHandle->recordPump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh, &addPidChannelSettings);
#else
    NEXUS_RecordPidChannelSettings pidSettings;
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

	/* configure the video pid for indexing */
	NEXUS_Record_GetDefaultPidChannelSettings(&pidSettings);
	pidSettings.recpumpSettings.pidType = NEXUS_PidType_eVideo;
	pidSettings.recpumpSettings.pidTypeSettings.video.index = true;
	pidSettings.recpumpSettings.pidTypeSettings.video.codec = NEXUS_VideoCodec_eMpeg2;
	pidChannel[0] = NEXUS_PidChannel_Open(parserBand, pid, NULL);
	NEXUS_Record_AddPidChannel(/*record, pidChannel[0]*/inHandle->recordPump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh, &pidSettings);
#if 0
	/* the audio pid requires no special configuration */
	pidChannel[1] = NEXUS_PidChannel_Open(parserBand, 0x34, NULL);
	NEXUS_Record_AddPidChannel(record, pidChannel[1], NULL);
#endif
#endif

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_Record_RmoveRecPid(NDS_ULONG xconn,NDS_ULONG pid)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

	if ( hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].pid != pid  )
		return NSK2HDI_STATUS_INVALID_REQUEST;
	
	NEXUS_Playpump_Stop(inHandle->playpump);
	NEXUS_Recpump_Stop(inHandle->recordPump);

	NEXUS_Recpump_RemovePidChannel(inHandle->recordPump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh);
	NEXUS_Playpump_ClosePidChannel(inHandle->playpump, hXConn->pidInfo[NSK2HDI_TEST_PidIndex_eDataPrim].hPidCh);

	return NSK2HDI_STATUS_OK;
}

NSK2HDI_STATUS NSK2HDI_Test_Record_StartRec(NDS_ULONG xconn)
{
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;
	
	NEXUS_Recpump_Start(inHandle->recordPump);
	
	return NSK2HDI_STATUS_OK;
}


	
#if 1
NSK2HDI_STATUS NSK2HDI_Test_P_Record_StopRec(NEXUS_RecpumpHandle recpump,BKNI_EventHandle recEvent,XConnection_Record_eIO ioFormat, NDS_UBYTE *outPacket,NDS_ULONG *outSize)
#else
NSK2HDI_STATUS NSK2HDI_Test_Record_StopRec(NDS_ULONG xconn,NDS_UBYTE *outPacket,NDS_ULONG *outSize)
#endif
{
	const void *data_buffer, *index_buffer;
	size_t data_buffer_size, index_buffer_size;
	int n ;
/*	
	XConnection_t *hXConn = (XConnection_t *)xconn; 
	NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;
*/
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

		if ( ioFormat == XConnection_Record_eFile ) {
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
	
	return NSK2HDI_STATUS_OK;
}


NSK2HDI_STATUS NSK2HDI_Test_Record_StopRec(NDS_ULONG xconn,NDS_UBYTE *outPacket,NDS_ULONG *outSize)
{
		XConnection_t *hXConn = (XConnection_t *)xconn; 
		NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;

		NSK2HDI_Test_P_Record_StopRec(inHandle->recordPump,inHandle->recordEvent,inHandle->settings.ioFormat,outPacket,outSize);
		
		return NSK2HDI_STATUS_OK;
}
#endif

NSK2HDI_STATUS NSK2HDI_Test_Record_ConfigCA(NDS_ULONG xconn)
{
#if 0	/*Todo : Fix it later 09/02/2011 */
		XConnection_t *hXConn = (XConnection_t *)xconn; 
		NSK2HDI_TEST_Record_t	*inHandle = hXConn->ioChHandle ;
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


NSK2HDI_STATUS NSK2HDI_Test_Record_RemoveCA(NDS_ULONG xconn)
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
#if 0
#include "harm_api.h"
 extern unsigned long gXConnection;

 /*************************************************************************
 * Function name : NSK2HARM_GetXConnection
 * Description		 : 
 * Return type		 : void 
 * Argument 		: unsigned long *x_connection
 * Argument 		: XCON_SETTINGS settings
 ***************************************************************************/
NSK2HDI_STATUS NSK2HARM_OpenXConnection(unsigned long *x_connection, XCON_SETTINGS settings)
 {
 
	  XConnSettings_t XConnSettings;
	  XConnection_t *hXConn ; 
	  NSK2HDI_TEST_Record_t *inHandle;/* = hXConn->ioChHandle;*/
	  RecordSettings recordSettings;
  printf("@@@NSK2HARM_OpenXconnection........\n");
/*
	  NSK2HDI_Test_Nsk2_Open(&gDevice);
	  gNskhandle = gDevice.Nsk_handle;
*/	    
	  const char playfile[] = "Aladdin.188.clear.mpg";
	  const char recfile[] = "record.mpg";
		

	  NSK2HDI_Test_XConnection_GetDefaultSettings(&XConnSettings);
	  XConnSettings.ioChType = NSK2HDI_TEST_IoType_eRecord;

	  NSK2HDI_Test_XConnection_Open( (NDS_ULONG *)&hXConn , &XConnSettings);
	 

	  NSK2HDI_Test_Record_GetDefaultSettings( &recordSettings);

	  recordSettings.playFileName = playfile;
	  recordSettings.recFileName = recfile;
	  recordSettings.recPid = 0x200;
#if 0  
	  livePlaySettings.videoPid = settings.vidoe_pid;
	  livePlaySettings.audioPid = settings.audio_pid;
	  livePlaySettings.pcrPid = settings.pcr_pid;
#if 1 /*def NSK2_RPC*/
	  livePlaySettings.parserBand =GetParserband();

#else
	livePlaySettings.parserBand = settings.parser_band;
	  livePlaySettings.ecm_conn = settings.ecm_conn;
#endif
#endif

	  NSK2HDI_Test_Record_Open( (NDS_ULONG )hXConn, &recordSettings); 
		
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
#if 0
	if(livePlaySettings.videoPid && livePlaySettings.audioPid )
	  NSK2HDI_Test_LivePlay_Start((NDS_ULONG)hXConn);
#endif
	  *x_connection = (unsigned long)hXConn;	
#ifdef NSK2_RPC
gXConnection = (unsigned long)hXConn;
#endif
 	  return NSK2HDI_STATUS_OK;
		
 }

NSK2HDI_STATUS NSK2HARM_CloseXConnection(unsigned long x_connection)
 {
/* 	
	NSK2HDI_Test_LivePlay_Stop(x_connection);
 */		
	NSK2HDI_Test_Record_Close(x_connection);
	
	NSK2HDI_Test_XConnection_Close (x_connection);
/*	
	NSK2HDI_Test_Nsk2_Close(&gDevice);
*/
	return NSK2HDI_STATUS_OK;
}
#endif

