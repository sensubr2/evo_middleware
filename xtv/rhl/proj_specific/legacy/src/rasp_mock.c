/******************************************************************************
 *
 * rasp_mock.c -- RASP High Level Component Mock source file for CDI layer
 *
 * This file contains the RASP High Level Component Mock, which provides a mock of 
 * the (third-party) RASP Low Level Driver and higher layer software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

#define MODULE_NAME				"RASP High Level Mock for CDI"
#define MODULE_NAME_NDSUK		"RaspHighMock"

#define FILE_NAME				"rasp_mock.c"

#define FILE_DATE				__DATE__" " __TIME__
#define FILE_DATE_NDSUK			__DATE__



#include <stdarg.h>
#include <stdio.h>		/* to call sprintf() */
#include <string.h>		/* to call strcpy() */
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

#include "rasp_mock.h"		/* this must be before rsph_inc.h */
#include "rsph_inc.h"		/* define various includes */

#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>


/* CDI include files */
#include "common.h"
#include "demuxcommon.h"
#ifdef META_SUPPORT_DSS_SYSTEM
#include "dssdemuxcommon.h"
#endif /* META_SUPPORT_DSS_SYSTEM */
#include "raspdemuxrasp.h"
#include "raspdemuxraspcontrol.h"
#include "raspdemuxraspindexer.h"
#ifdef META_SUPPORT_DSS_SYSTEM
#include "dssdemuxrasp.h"
#endif /* META_SUPPORT_DSS_SYSTEM */


#include "rasp_com.h"
#include "porting.h"
#include "rasp_hil.h"
#include "rasp_mw.h"


#ifdef META_SPECIAL
#include "meta_dbg.h"
#endif

/* Include the xtvtypes.h in order to use the XI64 functions */
#include "xtvtypes.h"
#include "rasp_com_int.h"

#include "xtvser_common.h" /* for XMSG in alarm.h */
#if 0
#include "alarm.h"
static int gTimeToSendEvent=0; 
#endif

static int gTimerRunning = 0;

#if 0
/* flush timer structure */
static ALARM_REL Timer;
#endif


#include "raspDbUtl.h"

#define STREAM_BITRATE_KBIT_PER_SEC   2600


	
#define RASP_TICKS_PER_SEC  105468				/*	
														Taken from BRCM7401 and also Viasat CAPS of
														the real rasp
													*/

#define	RASP_MILLI_TO_ADD		40


#define STREAM_BITRATE_PACKETS_PER_MILLI ((float)STREAM_BITRATE_KBIT_PER_SEC / ((float)8 * (float)188))


#define	RASP_PKT_TO_ADD			((float)RASP_MILLI_TO_ADD * (float)STREAM_BITRATE_PACKETS_PER_MILLI)					
													


#define MILLI_TO_TICKS(milliToAdd) ((float)milliToAdd / (float)1000) * (float)RASP_TICKS_PER_SEC

#define TICKS_TO_MILLI(ticks) ((float)ticks * (float)1000 / (float)RASP_TICKS_PER_SEC) 


#define RASP_TICKS_TO_ADD	(MILLI_TO_TICKS(RASP_MILLI_TO_ADD))

#define MAX_PATH_NAME 100

#define MAX_RASP_FDS 10

#define RASP_MOCK_INVALID_FD 0

typedef struct
{
	int		fd;
	char	pathName[MAX_PATH_NAME];
	XULONG	currentTime;
	XULONG	currentPkt;
	int 	firstRead;
	XBOOL	bRunning;
	char		inputDbName[100];
	xtvfsFile 	fileHandle;
	XBOOL		bClosedDueToError;
	XBOOL		bHeaderQueueUsed;
	XUSHORT		headerPid;
	XUSHORT		payloadPid;
} RASP_FD_INFO;


static RASP_FD_INFO	fdInfo[MAX_RASP_FDS];

static int gNumTimerStartEvents = 0;

#if 0
static XSTATUS RaspMockAlarmCallback(ALARM_REL *pTimer);
#endif
static void convertPacketNumber(XULONG 					pktNum,
										uint8_t               	*cdiPacketNum);
static XBOOL getIndexInFdInfo(int fd, int *pIndex);

void RaspMockStartMockEventTimer(int desc);
void RaspMockStopMockEventTimer(int desc);

void RaspMockInit()
{
	sendMsgHighLevel(
		RHI_WARN_MSG, 
		RASP_NULL_HANDLE, 
		"RaspMockInit: USING MOCK RASP!!!!!");
}

int RaspMockOpen(const char *pathname, int flags)
{
	static int fd=0;
	static int firstTime = 1;
	XBOOL bWasOpened;
	int i;
	XBOOL bFound;
	int firstFreeIndex;

	/* 
		This is the first one called so use it to initialize structures 
	*/
	if (firstTime == 1)
	{
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"RaspMockOpen %s, flags %#x",
		pathname,
		flags);

		for (i=0; i<MAX_RASP_FDS; i++)
		{
			fdInfo[i].fd = RASP_MOCK_INVALID_FD;
			fdInfo[i].pathName[0] = 0;
			fdInfo[i].currentTime = 0;
			fdInfo[i].currentPkt = 0;
			fdInfo[i].firstRead = 1;
			fdInfo[i].bRunning = XFALSE;
			strcpy(fdInfo[i].inputDbName, "");
			fdInfo[i].fileHandle = -1;
			fdInfo[i].bClosedDueToError = XFALSE;
			fdInfo[i].bHeaderQueueUsed = XFALSE;
			fdInfo[i].headerPid = (XUSHORT)INVALID_TPID;
			fdInfo[i].payloadPid = (XUSHORT)INVALID_TPID;
		}

		firstTime = 0;
	}

	bWasOpened = XFALSE;

	if (	(strcmp(pathname, "/dev/nds/demux0/rasp0") == 0)
		|| (strcmp(pathname, "/dev/nds/demux0/rasp1") == 0)
		|| (strcmp(pathname, "/dev/nds/demux0/rasp0/control") == 0)
		|| (strcmp(pathname, "/dev/nds/demux0/rasp0/rasp") == 0)
		|| (strcmp(pathname, "/dev/nds/demux0/rasp1/control") == 0)
		|| (strcmp(pathname, "/dev/nds/demux0/rasp1/rasp") == 0))
	{

		bFound = (getIndexInFdInfo(RASP_MOCK_INVALID_FD, &firstFreeIndex));

		if (bFound == XFALSE)
		{
			sendMsgHighLevel(
				RHI_DEBUG_MSG, 
				RASP_NULL_HANDLE,
				"RaspMockOpen %s, flags %#x, could not find free entry in fdInfo, not opening...",
				pathname,
				flags);
		}
		else
		{
		fd++;
		
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"RaspMockOpen %s, flags %#x giving fd=#%x",
			pathname,
			flags,
			fd);

			fdInfo[firstFreeIndex].fd = fd;
			strcpy(fdInfo[firstFreeIndex].pathName, pathname);
			fdInfo[firstFreeIndex].currentTime = 0;
			fdInfo[firstFreeIndex].currentPkt = 0;
			fdInfo[firstFreeIndex].firstRead = 1;
			fdInfo[firstFreeIndex].bClosedDueToError = XFALSE;
			fdInfo[firstFreeIndex].bHeaderQueueUsed = XFALSE;
			fdInfo[firstFreeIndex].headerPid = (XUSHORT)INVALID_TPID;
			fdInfo[firstFreeIndex].payloadPid = (XUSHORT)INVALID_TPID;
			

		bWasOpened = XTRUE;

			/*
				open the database to get the events for the mock...
			*/
			strcpy(fdInfo[firstFreeIndex].inputDbName, "/NDS/TESTDB");
#if 0			
			if( 	openRaspDb(	fdInfo[firstFreeIndex].inputDbName,
							&(fdInfo[firstFreeIndex].fileHandle)) != META_SUCCESS
   			  )
			{
				sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE,
					"RaspMockOpen failed to open Mock Rasp DB");
			}
			else
			{
				sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE,
					"RaspMockOpen Mock Rasp DB opened successfully");
			}
#endif
	}
	}
	else
	{
		bWasOpened = XFALSE;

		sendMsgHighLevel(
			RHI_WARN_MSG, 
			RASP_NULL_HANDLE, 
			"RaspMockOpen %s, flags %#x RETURNING FAILURE",
			pathname,
			flags);
	}

	return((bWasOpened == XTRUE)?fd:-1);
}


int RaspMockClose(int desc)
{
	XBOOL bFound;
	int indexInFdInfo;	

	bFound = getIndexInFdInfo(desc, &indexInFdInfo);
	
	if (bFound == XFALSE)
	{
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"RaspMockClose desc %#x was not opened!",
			desc);

	}
	else
	{
		sendMsgHighLevel(
		RHI_DEBUG_MSG, 
		RASP_NULL_HANDLE, 
			"RaspMockClose closing desc %#x ",
		desc);


		/*
			close the database to get the events for the mock...
		*/
		if (fdInfo[indexInFdInfo].fileHandle != -1)
		{
			if( 	closeRaspDb( fdInfo[indexInFdInfo].inputDbName,
							&(fdInfo[indexInFdInfo].fileHandle)) != META_SUCCESS
			  )
			{
				sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE,
					"RaspMockClose failed to clsoe Mock Rasp DB");
			}
			else
			{
				sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE,
					"RaspMockClose Mock Rasp DB closed successfully");
			}
			fdInfo[indexInFdInfo].fileHandle = -1;
		}

		fdInfo[indexInFdInfo].fd = RASP_MOCK_INVALID_FD;
		fdInfo[indexInFdInfo].pathName[0] = 0;
		fdInfo[indexInFdInfo].firstRead = 1;
		fdInfo[indexInFdInfo].bRunning = XFALSE;
		fdInfo[indexInFdInfo].bClosedDueToError = XFALSE;
	}
	
	return 0;
}

int RaspMockPoll(void *fds, int nfds, int timeout)
{
	static int numTimesCalled = 0;
	int i;
	XBOOL bFound;
	int pollResult;
	int indexInFdInfo;

	struct pollfd	pipeFd;
#if 0
	if (numTimesCalled == 0)
	{
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"calling RaspMockStartMockEventTimer!");
		RaspMockStartMockEventTimer();
	}
#endif
	numTimesCalled++;

	/*sendMsgHighLevel(
		RHI_DEBUG_MSG, 
		RASP_NULL_HANDLE, 
		"RaspMockPoll numTimesCalled=%d",
		numTimesCalled);*/

		for (i=0; i<nfds; i++)
		{
			((struct pollfd *)fds)[i].revents = 0;
		}	


/*
		for (i=0; i<nfds; i++)
		{
			sendMsgHighLevel(
				RHI_DEBUG_MSG, 
				RASP_NULL_HANDLE,
				"RaspMockPoll - BEFORE poll i=%d, fd = %#x, events=%#x %s, revents=%#x %s",
				i,
				((struct pollfd *)fds)[i].fd,
				((struct pollfd *)fds)[i].events,
				(((struct pollfd *)fds)[i].events == POLLPRI)?"POLLPRI": ((((struct pollfd *)fds)[i].events == POLLIN)?"POLLIN":"UNKNOWN"),
				((struct pollfd *)fds)[i].revents,
				(((struct pollfd *)fds)[i].revents == POLLPRI)?"POLLPRI": ((((struct pollfd *)fds)[i].revents == POLLIN)?"POLLIN":"UNKNOWN"));		
		}		

*/
#if 0


	for (i=0; i<nfds; i++)
	{
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"RaspMockPoll i=%d, fd = %#x, events=%#x %s",
			i,
			((struct pollfd *)fds)[i].fd,
			((struct pollfd *)fds)[i].events,
			(((struct pollfd *)fds)[i].events == POLLPRI)?"POLLPRI": ((((struct pollfd *)fds)[i].events == POLLIN)?"POLLIN":"UNKNOWN"));		
	}

#endif
	pipeFd = ((struct pollfd *)fds)[nfds-1];


	pollResult = poll(&pipeFd, 1, 40);
	if (pollResult == 0)
	{
		/* got out of the poll due to timeout, no event */
		if (gTimerRunning == 1) 
		{
/*			sendMsgHighLevel(
				RHI_DEBUG_MSG, 
				RASP_NULL_HANDLE, 
				"RaspMockPoll time to send event!");		
*/
			/*
				Check that the poll was done on one of the FDs that
				we have open, and if so, return an event
			*/
			for (i=0; i<(nfds-1); i++)
			{
				bFound = getIndexInFdInfo(((struct pollfd *)fds)[i].fd, &indexInFdInfo);

				if (bFound == XTRUE)
				{
					((struct pollfd *)fds)[i].revents = POLLPRI;
					pollResult = 1;
				}
			}
		}
	}	
		
	((struct pollfd *)fds)[nfds-1] = pipeFd;

	return(pollResult);
}



int RaspMockIoctl0(int desc, int oper)
{
	switch(oper)
	{
	case DEMUX_RASP_START:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_START");
		RaspMockStartMockEventTimer(desc);	
		break;
	case DEMUX_RASP_STOP:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_STOP");
		RaspMockStopMockEventTimer(desc);	
		break;
	default:
		sendMsgHighLevel(
			RHI_WARN_MSG, 
			RASP_NULL_HANDLE, 
			"RaspMockIoctl0 desc=%#x, oper=%#x UNKNOWN OPER",
			desc,
			oper);
		break;
	}
	
	return 0;
}

int RaspMockIoctl1(int desc, int oper, void * param)
{
	DemuxRaspCapsV1 *pCapsV1;
	int indexInFdInfo;
	DemuxRaspTPPayloadCaps		*pTpPayloadCaps;
	DemuxRaspTPPayloadESCaps	*pTpPayloadEsCaps;
	RASP_EVENT_FORMAT			raspEvent;
	META_STATUS					metaStatus;
	XBOOL						bClosedDueToError;
	DemuxRaspTPMask 			*pPidFilter;
    DemuxRaspTPPayloadMask     	*pTpPayloadPidFilter;

	bClosedDueToError = XFALSE;
	
	switch(oper)
	{
	case DEMUX_RASP_CONTROL_SET_MODE:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_CONTROL_SET_MODE");
		break;
	case DEMUX_SET_TS_MODE:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_SET_TS_MODE");
		break;
	case DEMUX_RASP_CONTROL_GET_CAPS:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_CONTROL_GET_CAPS, returning DEMUX_RASP_MODE_RASP_EXCLUSIVE");
		*((int *)param) = DEMUX_RASP_MODE_RASP_EXCLUSIVE;
		break;
	case DEMUX_RASP_GET_CAPS_EX_VERSIONS:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_GET_CAPS_EX_VERSIONS, returning DEMUX_RASP_CAP_V1");
		*((int *)param) = DEMUX_RASP_CAP_V1;
		break;
	case DEMUX_RASP_GET_CAPS_EX:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_GET_CAPS_EX");
		(*((DemuxRaspCapsEx *)param)).version = DEMUX_RASP_CAP_V1;
		(*((DemuxRaspCapsEx *)param)).capabilitySize = sizeof(DemuxRaspCapsV1);
		pCapsV1 = (DemuxRaspCapsV1 *)((*((DemuxRaspCapsEx *)param)).capability);
		pCapsV1->clockRate = RASP_TICKS_PER_SEC;
		pCapsV1->raspEvents = DEMUX_RASP_TPID_PAYLOAD_UNIT_START_INDICATOR | DEMUX_RASP_TPID_RANDOM_ACCESS_INDICATOR | DEMUX_RASP_GENERAL_FIRST_PACKET ;
		pCapsV1->numConnections = 1;
		pCapsV1->numRaspDataBlocks = 500;
		pCapsV1->numTPs = 0;
		pCapsV1->numTPMasks = 10;
		pCapsV1->features = DEMUX_RASP_FEATURE_LOCAL_CLOCK_STAMP | 
							DEMUX_RASP_FEATURE_TRIGGER_BY_RASP_DATA |
							DEMUX_RASP_FEATURE_TRIGGER_BY_TIME | 
							DEMUX_RASP_FEATURE_TP_PAYLOAD_INDEXING |
							DEMUX_RASP_FEATURE_GET_TIMER_IN_TICKS;
		break;
	case DEMUX_RASP_GET_EVENTS:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_GET_EVENTS - desc = %#x sending DEMUX_RASP_EVENT_THRESHOLD_REACHED event!",
			desc);

		*((int *)param) = DEMUX_RASP_EVENT_TP_PAYLOAD_THRESHOLD_REACHED;
		break;
	case DEMUX_RASP_READ:
		if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
		{
			/* Got Read on a fd that is our rasp */
			if (fdInfo[indexInFdInfo].firstRead == 1)
			{
				sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE, 
					"RaspMockIoctl1 Got ioctl DEMUX_RASP_READ - sending first recorded packet event!");
					(*((DemuxRaspRead *)param)).numDataBlocksReturned = 1;

					((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->eventDescriptor = COMMON_FIRST_RECORDED_PACKET;
					((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->tpid = fdInfo[indexInFdInfo].headerPid;
						((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->timer = fdInfo[indexInFdInfo].currentTime;
					((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->streamClock = 0;
						
						convertPacketNumber(fdInfo[indexInFdInfo].currentPkt, ((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->packetNumber);

						fdInfo[indexInFdInfo].firstRead = 0;
			}
			else
			{
				if (fdInfo[indexInFdInfo].bRunning == XTRUE)
				{
					fdInfo[indexInFdInfo].currentPkt += RASP_PKT_TO_ADD; 
					fdInfo[indexInFdInfo].currentTime += RASP_TICKS_TO_ADD;

					sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE, 
						"Got ioctl DEMUX_RASP_READ - sending tick event currentPkt=%#x, currentTime=%#x !",
						fdInfo[indexInFdInfo].currentPkt, 
						fdInfo[indexInFdInfo].currentTime);

					
					(*((DemuxRaspRead *)param)).numDataBlocksReturned = 1;

					((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->eventDescriptor = COMMON_INTERNAL_RASP_TICK;
					((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->tpid = fdInfo[indexInFdInfo].headerPid;
					((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->timer = fdInfo[indexInFdInfo].currentTime;
					((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->streamClock = 0;
					convertPacketNumber(fdInfo[indexInFdInfo].currentPkt, ((DemuxRaspDataBlock *)((*((DemuxRaspRead *)param)).dataBlocks))->packetNumber);
				}
				else
				{
					/* last event has already been sent, so return 0  data blocks */
					(*((DemuxRaspRead *)param)).numDataBlocksReturned = 0;
				}
			}
		}
		else
		{
			/* 
				Got Read for a fd that is not our rasp, don't do anything
			*/
			
		}
		break;		
	case DEMUX_RASP_CONFIGURE:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_CONFIGURE");
			if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
			{
				fdInfo[indexInFdInfo].bHeaderQueueUsed = XTRUE;
			}
		
		break;
	case DEMUX_RASP_GET_TIMER_AND_TP_NUMBER:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_GET_TIMER_AND_TP_NUMBER");
		if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
		{
			fdInfo[indexInFdInfo].currentPkt += RASP_PKT_TO_ADD; 
			fdInfo[indexInFdInfo].currentTime += RASP_TICKS_TO_ADD;

			((DemuxRaspTimerTPNumber *)param)->time = TICKS_TO_MILLI(fdInfo[indexInFdInfo].currentTime);

			convertPacketNumber(fdInfo[indexInFdInfo].currentPkt, ((DemuxRaspTimerTPNumber *)param)->packetNumber);

			sendMsgHighLevel(
				RHI_DEBUG_MSG, 
				RASP_NULL_HANDLE, 
				"RaspMockIoctl1 Got ioctl DEMUX_RASP_GET_TIMER_AND_TP_NUMBER - sending tick event currentPkt=%#x, currentTime=%#x currentTime in ticks =%#x!",
				fdInfo[indexInFdInfo].currentPkt, 
				fdInfo[indexInFdInfo].currentTime,
				TICKS_TO_MILLI(fdInfo[indexInFdInfo].currentTime));
		}
		break;
	case DEMUX_RASP_GET_TP:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"Got ioctl DEMUX_RASP_GET_TP");
		break;
	case DEMUX_RASP_SET_TP_MASK:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"Got ioctl DEMUX_RASP_SET_TP_MASK");

			if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
			{
				pPidFilter = (DemuxRaspTPMask *)param;
				fdInfo[indexInFdInfo].headerPid = pPidFilter->tpid;
			}
			
		break;		
	case DEMUX_RASP_GET_TP_PAYLOAD_CAPS:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"Got ioctl DEMUX_RASP_GET_TP_PAYLOAD_CAPS");
		pTpPayloadCaps = (DemuxRaspTPPayloadCaps *)param;
		pTpPayloadCaps->features = DEMUX_RASP_TP_PAYLOAD_FEATURE_LOCAL_CLOCK_STAMP |
									DEMUX_RASP_TP_PAYLOAD_FEATURE_TRIGGER_BY_RASP_DATA |
									DEMUX_RASP_TP_PAYLOAD_FEATURE_TRIGGER_BY_TIME;
		pTpPayloadCaps->pesEvents = DEMUX_RASP_GENERAL_FIRST_PACKET | DEMUX_RASP_PES_PTS; 
		pTpPayloadCaps->esEncodingFormats = DEMUX_RASP_ES_ENCODING_FORMAT_MPEG2;
		pTpPayloadCaps->numRaspTPPayloadDataBlocks = 500;
		pTpPayloadCaps->numTPPayloadMasks = 10;
		pTpPayloadCaps->tpPayloadDataBlockVersion = DEMUX_RASP_TP_PAYLOAD_DATABLOCK_V0;
		break;
	case DEMUX_RASP_GET_TP_PAYLOAD_ES_CAPS:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"Got ioctl DEMUX_RASP_GET_TP_PAYLOAD_ES_CAPS");
		pTpPayloadEsCaps = 	(DemuxRaspTPPayloadESCaps *)param;
		pTpPayloadEsCaps->esEvents = DEMUX_RASP_ES_MPEG2_SEQUENCE_START |
									DEMUX_RASP_ES_MPEG2_PICTURE_I_START |
									DEMUX_RASP_ES_MPEG2_PICTURE_P_START | 
									DEMUX_RASP_ES_MPEG2_PICTURE_B_START;
		break;
	case DEMUX_RASP_TP_PAYLOAD_CONFIGURE:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"Got ioctl DEMUX_RASP_TP_PAYLOAD_CONFIGURE");
		
		break;
	case DEMUX_RASP_TP_PAYLOAD_SET_MASK:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE,
			"Got ioctl DEMUX_RASP_TP_PAYLOAD_SET_MASK");
		if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
		{
			pTpPayloadPidFilter = (DemuxRaspTPPayloadMask *)param;
			fdInfo[indexInFdInfo].payloadPid = pTpPayloadPidFilter->tpid;
		}
		break;
	case DEMUX_RASP_TP_PAYLOAD_READ:
		sendMsgHighLevel(
			RHI_DEBUG_ALL_MSG, 
			RASP_NULL_HANDLE,
			"Got ioctl DEMUX_RASP_TP_PAYLOAD_READ");

		if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
		{
			/* Got Read on a fd that is our rasp */

			if (fdInfo[indexInFdInfo].bRunning == XTRUE)
			{
				(*((DemuxRaspTPPayloadRead *)param)).numDataBlocksReturned = 1;

				fdInfo[indexInFdInfo].currentTime += RASP_TICKS_TO_ADD;
		
				if (	(fdInfo[indexInFdInfo].fileHandle == -1)
					 && (bClosedDueToError == XFALSE)
					)
				{
					if( 	openRaspDb( fdInfo[indexInFdInfo].inputDbName,
									&(fdInfo[indexInFdInfo].fileHandle)) != META_SUCCESS
					  )
					{
						sendMsgHighLevel(
							RHI_DEBUG_MSG, 
							RASP_NULL_HANDLE,
							"RaspMockOpen failed to open Mock Rasp DB");
					}
					else
					{
						sendMsgHighLevel(
							RHI_DEBUG_MSG, 
							RASP_NULL_HANDLE,
							"RaspMockOpen Mock Rasp DB opened successfully");
					}
				}

				metaStatus = readEntryFromRaspDb(
											fdInfo[indexInFdInfo].inputDbName,
											fdInfo[indexInFdInfo].fileHandle,
											&raspEvent);

				if(metaStatus == META_SUCCESS)
				{
					/* Check if PTS (0x80) is on	*/
					if (raspEvent.picType & 0x80)
					{
						((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->pesEventDescriptor = DEMUX_RASP_PES_PTS;
					}
					else
					{
						((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->pesEventDescriptor = 0;
					}

					if (fdInfo[indexInFdInfo].firstRead == 1)
					{	
						if (fdInfo[indexInFdInfo].bHeaderQueueUsed == XFALSE)
						{
							((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->pesEventDescriptor |= DEMUX_RASP_GENERAL_FIRST_PACKET;
						}
						fdInfo[indexInFdInfo].firstRead = 0;
					}

					/*	Turn off the "PTS 0x80" in case it is on	*/
					((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->esEventDescriptor		= (	raspEvent.picType 
										 & (	DEMUX_RASP_ES_MPEG2_SEQUENCE_START 
											 |	DEMUX_RASP_ES_MPEG2_PICTURE_I_START
											 |	DEMUX_RASP_ES_MPEG2_PICTURE_P_START
											 |	DEMUX_RASP_ES_MPEG2_PICTURE_B_START
											)
										);;

					((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->tpid	= fdInfo[indexInFdInfo].payloadPid;
					convertPacketNumber(raspEvent.packetNumLow, ((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->packetNumber);
					((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->timer = fdInfo[indexInFdInfo].currentTime;

					((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->pts.high = raspEvent.ptsHigh;
					((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->pts.low = raspEvent.ptsLow;
					((DemuxRaspTPPayloadDataBlockV0 *)((*((DemuxRaspTPPayloadRead *)param)).dataBlocks))->pictureType = 0;

					
					sendMsgHighLevel(RHI_DEBUG_ALL_MSG, RASP_NULL_HANDLE,
								"picType=%#x, pid=%#x, pktNum=%#x_%#x, pts=%#x_%#x",
								raspEvent.picType,
								raspEvent.pid,
								raspEvent.packetNumHigh,
								raspEvent.packetNumLow,
								raspEvent.ptsHigh,
								raspEvent.ptsLow);

				}
				else
				{
					sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE,
								"error reading from db");
					bClosedDueToError = XTRUE;
					closeRaspDb(
											fdInfo[indexInFdInfo].inputDbName,
											&(fdInfo[indexInFdInfo].fileHandle));
					fdInfo[indexInFdInfo].fileHandle = -1;
				}			
			}
			else
			{
				/* last event has already been sent, so return 0  data blocks */
				(*((DemuxRaspTPPayloadRead *)param)).numDataBlocksReturned = 0;
			}
		
		}
		else
		{
			/* 
				Got Read for a fd that is not our rasp, don't do anything
			*/
			
		}
		break;		
	default:
		sendMsgHighLevel(
			RHI_WARN_MSG, 
			RASP_NULL_HANDLE,
			"RaspMockIoctl1 desc=%#x, oper=%#x UNKNOWN OPER",
			desc,
			oper);
		break;
	}
	return 0;
}

int RaspMockIoctl1i(int desc, int oper, int param)
{

	switch(oper)
	{
	case DEMUX_RASP_ATTACH_REMUX:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_ATTACH_REMUX");
		break;
	case DEMUX_RASP_SUBSCRIBE_EVENTS:
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"Got ioctl DEMUX_RASP_SUBSCRIBE_EVENTS");
		break;
	default:
		sendMsgHighLevel(
			RHI_WARN_MSG, 
			RASP_NULL_HANDLE, 
			"RaspMockIoctl1i desc=%#x, oper=%#x UNKNOWN OPER",
			desc,
			oper);
		break;
	}

	return 0;
}



void RaspMockStartMockEventTimer(int desc)
{
	int 					indexInFdInfo;

	sendMsgHighLevel(
		RHI_DEBUG_MSG, 
		RASP_NULL_HANDLE, 
		"RaspMockStartMockEventTimer");	
	
	if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
	{
		gNumTimerStartEvents++;
		
		if (gNumTimerStartEvents == 1)
		{
/*
Test on viasat showed timer not waking up every 70 milli, but rather
every second, so don't use Alarm but rather timeout of the poll
*/

#if 0
			if (ALARM_Init() != XSTATUS_OK)
			{
				sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE, 
					"RaspMockStartMockEventTimer: failed call to ALARM_Init");
			}
			else	
			{
				/* define the flush timer period constant so that every master context will be flushed every flush period */
				Timer.milli = 2000;
				/* make the timer repeatable */
				Timer.repeat = XTRUE;
				Timer.timer_proc = RaspMockAlarmCallback;
				Timer.userdata = NULL;
				sendMsgHighLevel(
					RHI_DEBUG_MSG, 
					RASP_NULL_HANDLE, 
					"RaspMockStartMockEventTimer started");
				ALARM_SetREL(&Timer);
#endif			
				gTimerRunning = 1;
#if 0
			}
#endif
		}
		fdInfo[indexInFdInfo].bRunning = XTRUE;
	}
	else
	{
		/* didn't find desc, don't do anything */
	}
}

void RaspMockStopMockEventTimer(int desc)
{

	int 				indexInFdInfo;

	if (getIndexInFdInfo(desc, &indexInFdInfo) == XTRUE)
	{

		gNumTimerStartEvents--;
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"RaspMockStopMockEventTimer");	

		if (gNumTimerStartEvents == 0)
		{
#if 0
			ALARM_ClearREL(&Timer);
#endif
			gTimerRunning = 0;
		}
	
		fdInfo[indexInFdInfo].bRunning = XFALSE;
	}
	else
	{
		/* didn't find desc, don't do anything */
	}
}


#if 0
static XSTATUS RaspMockAlarmCallback(ALARM_REL *pTimer)
{
	sendMsgHighLevel(
		RHI_DEBUG_MSG, 
		RASP_NULL_HANDLE, 
		"RaspMockAlarmCallback");

	gTimeToSendEvent = 1;

	return (XSTATUS_OK);
}



int RaspMockMwInit()
{
	sendMsgHighLevel(
	RHI_DEBUG_MSG, 
	RASP_NULL_HANDLE,
	"RaspMockMwInit");

	return XSTATUS_OK;
}



int RaspMockGetDeviceOwnership()
{
	sendMsgHighLevel(
	RHI_DEBUG_MSG, 
	RASP_NULL_HANDLE,
	"RaspMockGetDeviceOwnership");

	return XSTATUS_OK;
}


int RaspMockReleaseDevice()
{
	sendMsgHighLevel(
	RHI_DEBUG_MSG, 
	RASP_NULL_HANDLE,
	"RaspMockReleaseDevice");

	return XSTATUS_OK;
}



int RaspMockGetDeviceInfo()
{
	sendMsgHighLevel(
	RHI_DEBUG_MSG, 
	RASP_NULL_HANDLE,
	"RaspMockGetDeviceInfo");

	return XSTATUS_OK;
}

#endif



static void convertPacketNumber(XULONG 					pktNum,
										uint8_t               	*cdiPacketNum)
{
	cdiPacketNum[0] = 0;
	cdiPacketNum[1] = 0;
	cdiPacketNum[2] = 0;
	cdiPacketNum[3] = 0;
	cdiPacketNum[4] = pktNum >>24;
	cdiPacketNum[5] = (pktNum % 0x01000000) >>16;
	cdiPacketNum[6] = (pktNum % 0x00010000) >>8;
	cdiPacketNum[7] = pktNum % 0x100;

/*	sendMsgHighLevel(
		RHI_DEBUG_MSG, 
		RASP_NULL_HANDLE, 
		"convertPacketNumber: converted %#x to %02x %02x %02x %02x",
		pktNum,
		cdiPacketNum[4],
		cdiPacketNum[5],
		cdiPacketNum[6],
		cdiPacketNum[7]);
*/

}


static XBOOL getIndexInFdInfo(int fd, int *pIndex)
{
	int j;
	XBOOL bFound;
	
	j=0;
	bFound = XFALSE;
	
	while ( 	(j<MAX_RASP_FDS)
			&&	(bFound == XFALSE)
		  )
	{
		if (fdInfo[j].fd == fd)
		{
			bFound = XTRUE;
		}
		else
		{
			j++;
		}
	}

	if (bFound == XTRUE)
	{
		*pIndex = j;
	}

	return(bFound);
}



