/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 
  1. Compares two binaries files.
  2. Compares events file from the IRD with a PC simulated file.
  3. Checks the ticks intervals for events file created on the IRD.

  ===========================================================================
  VSS file:    $Workfile: compare.cpp $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:01p $    $Modtime: 6/07/05 5:59p $
  $ History: $
  
\*****************************************************************************/

#include "stdafx.h"

#include <stdio.h>
#include <string.h>

#include "xtvTypes.h"
#include "raspldi.h"
#include "compare.h"

#ifdef DSS_PLATFORM
#define MPEG_PACK_LEN      130
#else
#define MPEG_PACK_LEN      188
#endif

#define EVENT_LEN		   20
#define TICK_TIME          45
#define FILE_UNIT		   0x400
#define TOTAL_PID		   32


typedef struct {
	XUSHORT			pid;
	F_RASP_EV_MASK	RequestedMask;
} REQUESTED_EVENTS;

REQUESTED_EVENTS RefEvents[TOTAL_PID];
/*******************************************************************
 *  					- LOCAL FUNCTIONS -
 *******************************************************************/

XSTATUS SaveRequestedEvents(FILE *RefFile)
{	
	int i;
	REQUESTED_EVENTS Event;
	for (i = 0 ; i<TOTAL_PID ;i++)
	{		
		fread(&(Event.pid), sizeof(RefEvents[0].pid),1, RefFile);
		fread(&(Event.RequestedMask), sizeof(RefEvents[0].RequestedMask),1, RefFile);
		RefEvents[i].pid = Event.pid;
		RefEvents[i].RequestedMask = Event.RequestedMask;
	}
	return X_OK;
}

XSTATUS GetSpecificPIDEvents(XUSHORT *pid, F_RASP_EV_MASK *mask)
{
	int i;

	for (i = 0 ; i<TOTAL_PID ;i++)
	{
		if(*pid == RefEvents[i].pid)
		{
			*mask = RefEvents[i].RequestedMask;
			return X_OK;
		}
	}
	return X_ERROR;
}


/*******************************************************************
 *  					- GLOBAL FUNCTIONS -
 *******************************************************************/
/****************************************************************************************
 *
 * CompEvent - local function 
 *
 * This function is responsible to compare the RASP events (ticks non
 * included) between two files (reference file and test file).
 * The time field is not checked. The invalid events are returned in a
 * list containing the packet numbers of the invalid events.
 * This function assumes that no tick events were included in the 
 * reference RASP event file.
 *
 *  INPUT:	leftEventsFilePath      -- path of the left events file.
 *          rightEventsFilePath     -- path of the right events file 
 *									   to be checked.
 *
 *	OUTPUT  InvalidEvent			-- pointer to the list of packet 
 *									   numbers of the invalid packets.
 *
 ****************************************************************************************/

XSTATUS CompEvent(		char   *leftEventsFilePath,
						char   *rightEventsFilePath,
						char   *logfilePath,
						XUCHAR *(InvalidEvents[4]))
{
	FILE		*LogFile, *leftfileHandle, *rightfileHandle;
	XBOOL		boolean, eventOk;
	RASP_EVENT	*raspEvent;
	RASP_EVENT	*refEvent;
	RASP_EVENT	*requestedEvent;
	XUCHAR		strLeftEvent[EVENT_LEN],strRightEvent[EVENT_LEN];
	XSTATUS		status;
	int			i, counter = 1, firstErr = 1;
	F_RASP_EV_MASK result = 0;
	
	raspEvent = NULL;
	refEvent = NULL;
	requestedEvent = (RASP_EVENT *)malloc(sizeof(requestedEvent));
	for (i = 0 ; i<TOTAL_PID ;i++)
	{
		requestedEvent->event_descriptor = 0x00000000;
		requestedEvent->packet_number = 0x00000000;
		requestedEvent->pid = 0x2000;
	}
	boolean = XTRUE;

	LogFile = fopen(logfilePath,"w");
	leftfileHandle = fopen(leftEventsFilePath,"rb");
	rightfileHandle = fopen(rightEventsFilePath,"rb");
	SaveRequestedEvents(rightfileHandle);
	fseek(leftfileHandle,0,SEEK_SET);	
	/* Moving the pointer forward (32 * (4+2)) bytes (on the reference file) */
	fseek(rightfileHandle,32*6,SEEK_SET);

	fprintf(LogFile,"====== Validating RASP Events ======\n\n\n");
	raspEvent = (RASP_EVENT *)strLeftEvent;
	refEvent = (RASP_EVENT *)strRightEvent;
	
	/*
		Checking that pointer to the reference or the test files has not reached 
		the end of the file.
	*/
	while((!feof(leftfileHandle)) && (!feof(rightfileHandle)))
	{
		/*
			Reading one event from the reference and from the test file.
			NOTE: Needs to manage when there is no another 16 bytes to be read.
		*/
		fread(strLeftEvent, EVENT_LEN, 1, leftfileHandle);
		fread(strRightEvent, EVENT_LEN, 1,rightfileHandle);

		if ((feof(leftfileHandle)) && (feof(rightfileHandle)))
		{
			/* Get out of while loop*/
			counter++;
			break;
		}

		/*
			We are not interested in ticks when comparing, so remove them
		*/
		raspEvent->event_descriptor &= (0xffffffff ^ INTERNAL_RASP_TICK);
		refEvent->event_descriptor	&= (0xffffffff ^ INTERNAL_RASP_TICK);
		eventOk = XTRUE;

		/*
			Validate event
		*/
		/*if(raspEvent->event_descriptor != refEvent->event_descriptor)*/
        result = (raspEvent->event_descriptor & refEvent->event_descriptor);
		if(result != refEvent->event_descriptor)
		{
			if(eventOk)
			{
				eventOk = XFALSE;
				SEND_DBNLog_MsgARGS(10,5,"Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
			}
			fprintf(LogFile, "Expected Event = 0x%08x, Actual Event = 0x%08x\n", refEvent->event_descriptor, raspEvent->event_descriptor);
			boolean = XFALSE;
		}


		/*
			Validate pid
		*/
        if(raspEvent->pid != refEvent->pid)
		{
			if(eventOk)
			{
				eventOk = XFALSE;
				SEND_DBNLog_MsgARGS(10,5,"Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
			}
			fprintf(LogFile, "Expected PID = 0x%03x, Actual PID = 0x%03x\n", refEvent->pid, raspEvent->pid);
			boolean = XFALSE;
		}

		/*
			Validate packet counter
		*/
        if(raspEvent->packet_number != refEvent->packet_number)
		{
			if(eventOk)
			{
				eventOk = XFALSE;
				SEND_DBNLog_MsgARGS(10,5,"Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
			}
			fprintf(LogFile, "Expected Counter = 0x%08x, Actual Counter = 0x%08x\n", refEvent->packet_number, raspEvent->packet_number);
			boolean = XFALSE;
		}

		/*
			Validate PCR value
		*/
        if(raspEvent->PCR != refEvent->PCR)
		{
			if(eventOk)
			{
				eventOk = XFALSE;
				SEND_DBNLog_MsgARGS(10,5,"Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "Event #%d at Target is invalid:\n", counter);
				fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
			}
			fprintf(LogFile, "Expected PCR = 0x%08x, Actual PCR = 0x%08x\n", refEvent->PCR, raspEvent->PCR);
			boolean = XFALSE;
		}

		if(!eventOk)	fprintf(LogFile, "\n");
		if(boolean)		firstErr++;
		counter++;
	}

	/* Check if one of the file shorter */
	if ((!feof(leftfileHandle)) && (feof(rightfileHandle)))
	{
		fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
		fprintf(LogFile, "Target event files contain more events then expected!!!\n");
		fprintf(LogFile, "Please check that additional wrong events\n");
		fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
	}

	if ((feof(leftfileHandle)) && (!feof(rightfileHandle)))
	{
		fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
		fprintf(LogFile, "Target event files missing events!!!\n");
		fprintf(LogFile, "Please check which events were missed\n");
		fprintf(LogFile, "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
	}

	fclose(leftfileHandle);
	fclose(rightfileHandle);

	if (boolean == XTRUE)
	{
		SEND_DBNLog_MsgARGS(10,5,"Target Event file is valid\n");
		fprintf(LogFile,"\nTarget Event file is valid - Total of #%d events validated\n", 
			(counter-2));//started counting at 1 and read last event swice.
		fclose(LogFile);
		status = X_OK;
	}
	else
	{
		SEND_DBNLog_MsgARGS(10,5,"Target Event file is invalid\n");
		fprintf(LogFile,"\nTarget Event file is invalid - First event validation error is at event #%d\n", firstErr);
		fclose(LogFile);
		status = X_ERROR;
	}
	return status;
}

/*******************************************************************
 * This function is responsable to compare the events (ticks non
 * included) between two files, one of the files is the reference.
 * The time is not checked. The invalid events are returned in a
 * pointer to a list of packet numbers.
 *
 *  INPUT:	EventsFilePath	-- Path of the events file to be checked.
 *          PacketError     -- Number of packets accepted to be the
 *						       error in the calculus of the Time.
 *			BitRate         -- Bit rate of the system.
 *	OUTPUT  InvalidTickEvent-- Pointer to the packet number of the
 *						       invalid events.
 *			TickAv			-- Returns the tick rate in ms.
 */
XSTATUS CheckTick(	char   *EventsFilePath,
							char   *logfilePath,
							XUCHAR PacketError,
							double BitRate,
							XUCHAR *(InvalidTickEvents[4]),
							XULONG TickAv)
{
	FILE *LogFile;
	FILE *leftfileHandle;
	XBOOL boolean;
	RASP_EVENT *raspEvent;
	XULONG  time;
	XULONG  previousTime;
	XULONG  delta;
	XUCHAR  strEvent[EVENT_LEN];

	time = 0;
	previousTime = 0;
	delta = 0;
	raspEvent = NULL;
	boolean = XTRUE;
	LogFile = fopen(logfilePath,"w");
	leftfileHandle = fopen(EventsFilePath,"rb");
	fseek(leftfileHandle,0,SEEK_SET);
	fprintf(LogFile,"=================== Ticks In Stream Analysis ==================\n");
	raspEvent = (RASP_EVENT *)strEvent;
 	while(!feof(leftfileHandle))
	{
		/*needs to manage when there is no another 16 bytes to be read*/
		fread(strEvent, EVENT_LEN, 1,leftfileHandle);

		if (((raspEvent->event_descriptor & INTERNAL_RASP_TICK) == INTERNAL_RASP_TICK) &&
			((raspEvent->event_descriptor & FIRST_RECORDED_PACKET) != FIRST_RECORDED_PACKET))
		{
			time = raspEvent->timer;
			delta = time - previousTime;
			if ((delta > TICK_TIME + (PacketError * 8 * MPEG_PACK_LEN ) / (BitRate * 1000)) ||
				(delta < TICK_TIME - (PacketError * 8 * MPEG_PACK_LEN ) / (BitRate * 1000)))
			{
                SEND_DBNLog_MsgARGS(10,5,"Unexpected tick event (either too early or too late). Packet = %d\n",raspEvent->packet_number);
				boolean = XFALSE;
				fprintf(LogFile, "Invalid Tick");
				fprintf(LogFile, "Packet Number: %d\n", raspEvent->packet_number);
                fprintf(LogFile, "RASP event Mask: 0x%08x\n", raspEvent->event_descriptor);
				fprintf(LogFile, "PID: 0x%04x\n",  raspEvent->pid);
                fprintf(LogFile, "Delta between the previous tick and the current: %d\n\n", delta);
				previousTime = time;
			}
		}
	}
	fclose(leftfileHandle);
	if (boolean == XTRUE)
	{
		fclose(LogFile);
		return(X_OK);
	}
	else
	{
		fclose(LogFile);
		return(X_ERROR);
	}
}

/*******************************************************************
 * This function is responsible to compare the events (ticks non
 * included) between two files, one of the files is the reference.
 * The time is not checked. The invalid events are returned in a
 * pointer to a list of packet numbers.
 *
 *  INPUT:	leftfilePath      -- path of the left file.
 *          righttfilePath    -- path of the right file.
 *          logfilePath       -- path of the log file.
 *	OUTPUT  boolean-- true if the files are identic.
 */
XSTATUS BinaryComparing(		char   *leftfilePath,
								char   *rightfilePath,
								char   *logfilePath)
{
	FILE *LogFile;
	FILE *leftfileHandle;
	FILE *rightfileHandle;
	XBOOL boolean=XTRUE;
	int unitsIndex=0;
	XUCHAR     strLeft[FILE_UNIT],strRight[FILE_UNIT];
	LogFile = fopen(logfilePath,"w");
	fprintf(LogFile,"============Binary Comparing Log File========\n");
	leftfileHandle = fopen(leftfilePath,"rb");
	rightfileHandle = fopen(rightfilePath,"rb");
	fseek(leftfileHandle,0,SEEK_SET);
	fseek(rightfileHandle,0,SEEK_SET);
	while((!feof(leftfileHandle)) && (!feof(rightfileHandle)))
	{
		/*needs to manage when there is no another 16 bytes to be read*/
		fread(strLeft, FILE_UNIT, 1, leftfileHandle);
		fread(strRight, FILE_UNIT, 1,rightfileHandle);
		if(memcmp(strLeft,strRight,FILE_UNIT))
		{
			fprintf(LogFile,"Differences after %d kilo bytes.\n",unitsIndex);
			boolean=XFALSE;
		}
		unitsIndex++;
	}
	if((!feof(leftfileHandle)) || (!feof(rightfileHandle)))
	{
		fprintf(LogFile,"Differences in sizes after %d kilo bytes\n",unitsIndex);
		boolean=XFALSE;
	}
	fclose(leftfileHandle);
	fclose(rightfileHandle);
	fclose(LogFile);
	if(boolean==XFALSE)
		return X_ERROR;
	return X_OK;
}


/*---------------------------------------------------------------------------*/
XSTATUS COMPARE_CheckTicksInterval(	char   *target_elu_file_path,
							char   *log_file_path,
							XULONG timer_units_per_second,
							XUSHORT minTimeBetweenRaspEvents,
							XUSHORT maxTimeBetweenRaspEvents,
							XBOOL just_ticks)
/*!<
  \Description: checks if the delta between two events/tick-events is valid
  \Parameters: 
      \- target_elu_file_path :		path to the events file.
      \- log_file_path :			path to the log file.
      \- timer_units_per_second :	get from the user timer units per second (from within RASPLDI_GetCapabilities) for the specific IRD.
      \- minTimeBetweenRaspEvents : minimum time allowed to be between two ticks.
      \- maxTimeBetweenRaspEvents : maximum time allowed to be between two events/ticks
      \- just_ticks :				identifies whether to check max time between any two events
									or only between two ticks.
  \Returns: 
\*---------------------------------------------------------------------------*/

{
	char		printStr[200];
	FILE		*log_file_handle;
	FILE		*target_elu_file_handle;
	XBOOL		boolean;
	RASP_EVENT	*raspEvent;
	XULONG		raspTicksDeltaInTimerUnits	=0;
	XULONG		prevRaspTickInTimerUnits	=0;
	XULONG		raspTickDeltaInTime			=0;
	XULONG		eventsDeltaInTimerUnits		=0;
	XULONG		prevEventTimerUnits			=0;
	XULONG		eventDeltaInTime			=0;
	XULONG		numOfTicks					=0;
	XULONG		meanTimeBetweenTickEvents	=0;
	XULONG		sumTimeBetweenTickEvents	=0;
	XULONG		maxTimeBetweenTickEvents	=0;
	XULONG		minTimeBetweenTickEvents	=0xffffffff;
	XULONG		numOfEvents					=0;
	XULONG		meanTimeBetweenEvents		=0;
	XULONG		sumTimeBetweenEvents		=0;
	XULONG		maxTimeBetweenEvents		=0;
	XULONG		minTimeBetweenEvents		=0;
	XUCHAR		strEvent[EVENT_LEN];

	raspEvent = NULL;
	boolean = XTRUE;
	
	log_file_handle = fopen(log_file_path,"w");
	target_elu_file_handle = fopen(target_elu_file_path,"rb");
	fseek(target_elu_file_handle,0,SEEK_SET);
	
	sprintf(printStr,"=== Ticks In Events File %s Analysis ===\n",target_elu_file_path);
	SEND_DBNLog_MsgARGS(10,3,printStr);
	fprintf(log_file_handle,printStr);
	
	raspEvent = (RASP_EVENT *)strEvent;
 	
	/* Loop to read all events from the file. */
	while(!feof(target_elu_file_handle))
	{
		/* Read the next event. */
		fread(strEvent, EVENT_LEN, 1,target_elu_file_handle);

		/* Check if the event is a tick. */
		if((raspEvent->event_descriptor & INTERNAL_RASP_TICK) == INTERNAL_RASP_TICK)
		{
			/* Put the timer units interval between the last tick in delta */
			raspTicksDeltaInTimerUnits = raspEvent->timer - prevRaspTickInTimerUnits;
			/* Translate delta from timer units to time in milisecs. */
			raspTickDeltaInTime = ((raspTicksDeltaInTimerUnits * 1000) / timer_units_per_second);
			/* For statistics */
			numOfTicks++;
			if(prevRaspTickInTimerUnits > 0)
			{
				sumTimeBetweenTickEvents += raspTickDeltaInTime;
				if(maxTimeBetweenTickEvents < raspTickDeltaInTime)
					maxTimeBetweenTickEvents = raspTickDeltaInTime; 
				if(minTimeBetweenTickEvents > raspTickDeltaInTime)
					minTimeBetweenTickEvents = raspTickDeltaInTime;
			}

			/* If the interval exceed the min allowed values (gave as function params). 
			and prevRaspTickInTimerUnits not equal to 0
			! This check is even if checking ANY events as lower limit checked only for ticks.*/
			if ((raspTickDeltaInTime < minTimeBetweenRaspEvents) &&
				 prevRaspTickInTimerUnits != 0)
			{
                SEND_DBNLog_MsgARGS(10,3,"Tick on packet %d is too close to the last tick.\n",raspEvent->packet_number);
				boolean = XFALSE;
				fprintf(log_file_handle, "Tick on packet %d is too far from the last tick.\n",raspEvent->packet_number);
				fprintf(log_file_handle, "RASP event Mask: 0x%08x\n", raspEvent->event_descriptor);
				fprintf(log_file_handle, "PID: 0x%04x\n",  raspEvent->pid);
                fprintf(log_file_handle, "Delta between previous RASP tick and the current one: %d\n\n", raspTickDeltaInTime);
			}
			/* If the interval exceed the max allowed values (gave as function params). 
			and prevRaspTickInTimerUnits not equal to 0
			and the call was to check just interval between ticks.*/
			if ((raspTickDeltaInTime > maxTimeBetweenRaspEvents) &&
				 prevRaspTickInTimerUnits != 0 &&
				 just_ticks)
			{
                SEND_DBNLog_MsgARGS(10,3,"Tick on packet %d is too far from the last tick.\n",raspEvent->packet_number);
				boolean = XFALSE;
				fprintf(log_file_handle, "Tick on packet %d is too far from the last tick.\n",raspEvent->packet_number);
                fprintf(log_file_handle, "RASP event Mask: 0x%08x\n", raspEvent->event_descriptor);
				fprintf(log_file_handle, "PID: 0x%04x\n",  raspEvent->pid);
                fprintf(log_file_handle, "Delta between previous RASP tick and the current one: %d\n\n", raspTickDeltaInTime);
			}
			/* Put the current tick ticks as prevRaspTickInTicks. */
			prevRaspTickInTimerUnits = raspEvent->timer;
		} /* if((raspEvent->event_descriptor & INTERNAL_RASP_TICK) == INTERNAL_RASP_TICK) */
		
		/* If checking interval between ANY event.
		! Need to check just upper limit as the lower limit was exmind in the above tick section.*/
		if(!(just_ticks))
		{
			
			/* Put the ticks interval between the last event in delta */
			eventsDeltaInTimerUnits = raspEvent->timer - prevEventTimerUnits;
			/* Translate delta from timer units to time in milisecs. */
			eventDeltaInTime = ((eventsDeltaInTimerUnits * 1000) / timer_units_per_second);
			
			/* For statistics */
			numOfEvents++;
			if(prevEventTimerUnits > 0)
			{
				sumTimeBetweenEvents += raspTickDeltaInTime;
				if(maxTimeBetweenEvents < raspTickDeltaInTime)
					maxTimeBetweenEvents = raspTickDeltaInTime; 
				if(minTimeBetweenEvents > raspTickDeltaInTime)
					minTimeBetweenEvents = raspTickDeltaInTime;
			}

			/* If delta between last event exceed the requested value
			and prevEventTimerUnits not equal to 0*/
			if((eventDeltaInTime > maxTimeBetweenRaspEvents) &&
				 prevEventTimerUnits != 0)
			{
                SEND_DBNLog_MsgARGS(10,3,"Event on packet %d is too far from the last event.\n",raspEvent->packet_number);
				boolean = XFALSE;
				fprintf(log_file_handle, "Event on packet %d is too far from the last event.\n",raspEvent->packet_number);
				fprintf(log_file_handle, "RASP event Mask: 0x%08x\n", raspEvent->event_descriptor);
				fprintf(log_file_handle, "PID: 0x%04x\n",  raspEvent->pid);
                fprintf(log_file_handle, "Delta between previous RASP event and the current one: %d\n\n", eventDeltaInTime);
			}
			/* Put the current event timer units as prevEventTimerUnits. */
			prevEventTimerUnits = raspEvent->timer;
		} /* if(!(just_ticks)) */
	} /* while(!feof(target_elu_file_path)) */

	/* Statistic summary */
	fprintf(log_file_handle,"\nStatistic Summary:\n");
	if(!(just_ticks))
	{
		meanTimeBetweenEvents = sumTimeBetweenEvents / 	(numOfEvents-1/*ignore first record*/);
		fprintf(log_file_handle,"Number of events:                 %d\n",numOfEvents);
		fprintf(log_file_handle,"Mean time between events:         %d\n",meanTimeBetweenEvents);
		fprintf(log_file_handle,"Minimum time between events:      %d\n",minTimeBetweenEvents);
		fprintf(log_file_handle,"Maximum time between events:      %d\n\n",maxTimeBetweenEvents);
	}
	if(sumTimeBetweenTickEvents > 1)
		meanTimeBetweenTickEvents = sumTimeBetweenTickEvents / 	(numOfTicks-1/*ignore first record*/);
	else
		meanTimeBetweenTickEvents = 0xffffffff;
	fprintf(log_file_handle,"Number of tick events:            %d\n",numOfTicks);
	fprintf(log_file_handle,"Mean time between tick events:    %d\n",meanTimeBetweenTickEvents);
	fprintf(log_file_handle,"Minimum time between tick events: %d\n",minTimeBetweenTickEvents);
	fprintf(log_file_handle,"Maximum time between tick events: %d\n\n",maxTimeBetweenTickEvents);

	sprintf(printStr,"=== End Of File %s Analysis. ===\n",target_elu_file_path);
	SEND_DBNLog_MsgARGS(10,3,printStr);
	fprintf(log_file_handle,printStr);

	fclose(target_elu_file_handle);

	if (boolean == XTRUE)
	{
		sprintf(printStr,"Compare succeeded.\n");
		SEND_DBNLog_MsgARGS(10,3,printStr);
		fprintf(log_file_handle,printStr);
		fclose(log_file_handle);
		return(X_OK);
	}
	else
	{
		sprintf(printStr,"Compare failed!!!\n");
		SEND_DBNLog_MsgARGS(10,3,printStr);
		fprintf(log_file_handle,printStr);
		fclose(log_file_handle);
		return(X_ERROR);
	}
}

/*---------------------------------------------------------------------------*/
XSTATUS PLUVerification(char   *f2pFilePath,
						char   *pluFilePath,
						char   *logFilePath)
/*!<
  \Description: Verifies that the payload events in the plu file match the f2p stream
  \Parameters: 
      \- pluFilePath : path to the plu file.
      \- f2pFilePath : path to the f2p file.
      \- logFilePath : path to the log file.
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	FILE		*logFileHandle;
	FILE		*pluFileHandle;
	FILE		*f2pFileHandle;
	XULONG		packetCounter;
	XULONG		payloadLen;
	XUCHAR		payload[200], packet[MPEG_PACK_LEN];
	int			eventCount = 0, passCount = 0;
	XBOOL		passFail = XTRUE;
	int			tmp;
	unsigned char byte;

	/* Open relevant files */
	logFileHandle = fopen(logFilePath,"w");
	pluFileHandle = fopen(pluFilePath,"rb");
	f2pFileHandle = fopen(f2pFilePath,"rb");

	fprintf(logFileHandle, "============ PLU File Validation ========\n");

	fseek(pluFileHandle, 0, SEEK_SET);
	while(!feof(pluFileHandle))
	{
		/* Read event, and payload */
		tmp = fread((XUCHAR*)&packetCounter,sizeof(XULONG),		1,	pluFileHandle);
		tmp = fread((XUCHAR*)&payloadLen,	sizeof(XULONG),		1,	pluFileHandle);
		tmp = fread((XUCHAR*)payload,		200/* see Rasp.h */,1,	pluFileHandle);

		/* Read the matching packet from the f2p */
		tmp = fseek(f2pFileHandle, packetCounter * MPEG_PACK_LEN, SEEK_SET);
		tmp = fread((XUCHAR*)packet, MPEG_PACK_LEN, 1, f2pFileHandle);
#ifdef DSS_PLATFORM
		/* cancel the PF for dss since most demux implementations adjust the PF at recording time. */
		byte = packet[0];
		packet[0]  = payload[0] & 0x80;        /* first we adjust the bit to be the same */
		packet[0] |= byte & 0x7f;         /* now set the rest of the byte to be the same */
#endif
		
		/* Compare packet <-> payload */
		if(memcmp((void*)payload, (void*)packet, MPEG_PACK_LEN))
		{
			fprintf(logFileHandle,"Payload mismatch !!! event[%d], packet[%d].\n",
												eventCount, packetCounter);
			passFail = XFALSE;
		}
		else
		{
			passCount++;
		}
		eventCount++;
	}

	fprintf(logFileHandle, "=====================================\n");
	fprintf(logFileHandle, "= %d Payload events checked:\n", eventCount-1);
	fprintf(logFileHandle, "= Validation OK    - %d\n", passCount-1);
	fprintf(logFileHandle, "= Validation ERROR - %d\n", eventCount-passCount);
	fprintf(logFileHandle, "=====================================\n");

	/* Close relevant files */
	fclose(logFileHandle);
	fclose(pluFileHandle);
	fclose(f2pFileHandle);

	if(passFail == XFALSE)
		return X_ERROR;

	return X_OK;
}

