/******************************************************************************
 *
 *  rsph_ldi.c -- RASP High Level Component source file
 *
 * This file contains the RASP High Level Component, which provides an interface
 * between the (third-party) RASP Low Level Driver and higher layer software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 
 *					 
 *
 ******************************************************************************/

/*
  Define identification strings for the What utility, and for the Hello message.
 */

#define MODULE_NAME				"RASP High Level"
#define MODULE_NAME_NDSUK		"RaspHigh"
#define MODULE_VERSION			"XTV5.4.4.2"
								/*
								  Version labeling as per XT-P198A:
								  3		-- major version number
								  .nn	-- minor version number
								  a		-- revision
								 */
#define MODULE_VERSION_NDSUK	"4.04.02"
								/*
								  Same, but as per NDS-UK requirements.
								 */

#define FILE_NAME				"$Workfile: rsph_ldi.c $"
#define FILE_DATE				__DATE__" " __TIME__
#define FILE_DATE_NDSUK			__DATE__

/*
  Get macros values from XTV Services, or specify default values.
 */
#ifdef RASP_BUILD_INC_XTVSERV
#include "XTVSer_common.h"
#define BUILD_PROCESSOR			XTVSER_CONFIG_CPU_NAME
#define BUILD_MESSAGE			XTVSER_BUILD_TYPE

#else
#define BUILD_PROCESSOR			"UnknownProc"
#define BUILD_MESSAGE			"DEBUG"
#endif

static const char *whatString		= "@(#)"MODULE_NAME" "MODULE_VERSION" "FILE_DATE;
static const char *helloString		= FILE_NAME;
static const char RcsId[]			= \
	"@@"MODULE_NAME_NDSUK"@ObjectVer@"MODULE_VERSION_NDSUK"@"BUILD_PROCESSOR"@"BUILD_MESSAGE"@"FILE_DATE_NDSUK"@";


#include <stdarg.h>
#include <stdio.h>		/* to call vsprintf() */
#include "raspldi.h"
#include "xtt367.h"
#include "porting.h"
#include "rasp_hil.h"
#include "rasp_com.h"



/*
  Define parameters for the task.  The priority must be coordinated with other
  clients of the Porting Layer; Aharon Rozenhauz currently is responsible.
 */
#define TASK_PRIORITY			NDS_OS_PRIORITY_10

#define MAX_RASP_UNITS			4
#define MAX_FILTERS_PER_RASP	16
#define INVALID_PID				0xFFFF

/*
  Define the maximum length of the packet payload, for any transport.
 */
#define	TRANSPORT_PAYLOAD_LEN	188

/*
  Ensure that the Payload bit in eventMask doesn't conflict with any bits
  defined by the RASP Low Level.
 */
#if (EVENT_MASK_PAYLOAD & COMMON_EVENT_MASK_SPARE & COMMON_F_RASP_EV_RESERVED_DSS) != EVENT_MASK_PAYLOAD
#error Event Mask Payload conflicts with RASP Driver bit!
#endif	
/******************** TYPE DEFINITIONS ****************************************/

/*
  Define the messages that may be sent to the task.
 */
typedef enum
{
	RASP_START_ID,
	RASP_STOP_ID,
	RASP_ADD_FILTER_ID,
	RASP_REMOVE_FILTER_ID,
	RASP_EVENTS_ID,
	RASP_LOG_OVERFLOW_ID,
	RASP_STATUS_ID
} RASP_MSG_ID;

/*
  Define the structure of a message sent to the task.  A RASP_EVENT structure is
  included, and fields within it are used by messages that do not contain Event
  Descriptors, to help keep down the size of a message.

  Not all fields are set for all messages; this depends on the message ID.
	connectionHandle			-- set for all messages
	msgId						-- set for all messages
	raspEvent
		event_descriptor		-- set for some host messages
		pid						-- set for some host messages
		all fields				-- set for RASP_EVENTS_ID messages
 */
typedef struct
{
	XCONNECTION			connectionHandle;
	XUCHAR				msgId;
	RASP_EVENT	        raspEvent;
} RASP_MSG;

/*
  Define a descriptor containing the state of one of the RASP units in the STB.
 */
typedef enum
{
	DESC_UNUSED,
	DESC_UNSTARTED,
	DESC_STARTED
} RASP_DESC_STATE;

typedef struct
{
	XUSHORT					pid;
	XULONG					eventMask;
	XULONG					payloadMask;
} RASP_PID_FILTER;

typedef struct
{
	XCONNECTION				connectionHandle;
	RASP_DESC_STATE			descState;
	RASP_PID_FILTER			pidFilters[MAX_FILTERS_PER_RASP];
	unsigned int			eventsReceived;
	unsigned int			payloadsRequested;
	unsigned int			payloadsReceived;
	XULONG					lastPacketNumber;
	META_PACKET_NUM			lastEventPacket;
} RASP_DESCRIPTOR;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static NDS_OS_MAIN_FUNCTION				raspHighTask;

static XSTATUS RaspEventNotifyFunction	(XCONNECTION			connectionHandle,
										 XUSHORT				NumEvents,
										 RASP_EVENT				RaspEvent[]);

static XSTATUS RaspOverflowNotifyFunction	(XCONNECTION			connectionHandle);

static XSTATUS raspStart	(XCONNECTION			connectionHandle,
							 XULONG					eventMask);

static XSTATUS raspStop	(XCONNECTION			connectionHandle);

static XSTATUS raspAddFilter	(XCONNECTION			connectionHandle,
								 XUSHORT				pid,
								 XULONG					eventMask);

static XSTATUS processEvent	(XCONNECTION			connectionHandle,
							 RASP_EVENT	   *pRaspEvent);

static XSTATUS setPidFilter	(const RASP_DESCRIPTOR	   *pRaspDesc,
							 const RASP_PID_FILTER	   *pPidFilter);

static XSTATUS sendMessageToTask	(XCONNECTION			connectionHandle,
									 XUCHAR					msgId,
									 RASP_EVENT	   *pRaspEvent);

static RASP_PID_FILTER *getPidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
										 XUSHORT				pid);

static RASP_DESCRIPTOR *getRaspDesc	(XCONNECTION			connectionHandle);

static RASP_DESCRIPTOR *allocRaspDesc	(XCONNECTION			connectionHandle);

static XSTATUS sendMsgHighLevel	(RHI_NOTIFY_ID			notifyId,
								 XCONNECTION			connectionHandle,
								 const char			   *formatString, ...);

static XSTATUS printStat	(XCONNECTION			connectionHandle,
							 XULONG					fullStat);

/******************** MODULE-LEVEL DATA ***************************************/

static unsigned long			raspTaskProcessHandle;
static void					   *processCreationSem;

static RHI_FN_NOTIFY_EVENT		fnHighNotifyEvent;
static RHI_FN_NOTIFY_OTHER		fnHighNotifyOther;

static COMMON_RASP_CAPS			raspCapabilities;

static RASP_DESCRIPTOR			raspDescriptors[MAX_RASP_UNITS];

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * RaspHighInit -- initialize the RASP High Level Component
 *
 * This function is called, at system initialization time, to initialize the
 * Component.
 *
 * The function initializes module-level data and creates the RASP High Level
 * Task, optionally returning the Capabilities from the Low Level Driver.
 *
 * INPUTS
 *		maxBufferedEvents		# events that may be buffered, waiting for task
 *		taskStackSize			stack size for Task
 *		fnNotifyEvent			high level notification func for RASP Events
 *		fnNotifyOther			high level notification func for miscellaneous
 *		pRaspCapabilities		-> buffer to return RASP Capabilities if wanted,
 *								NULL if not 
 *
 * OUTPUTS
 *		returns				X_OK if initialization successful,
 *							failure status if not
 *		pRaspCapabilities		-> RASP Capabilities from Low Level Driver,
 *								if not NULL
 *
 ******************************************************************************/

XSTATUS RaspHighInit	(unsigned int				maxBufferedEvents,
						 unsigned int				taskStackSize,
						 RHI_FN_NOTIFY_EVENT		fnNotifyEvent,
						 RHI_FN_NOTIFY_OTHER		fnNotifyOther,
						 COMMON_RASP_CAPS		   *pRaspCapabilities)
{
	XSTATUS                xStatus = X_OK;
	
	RASP_DESCRIPTOR		   *pRaspDesc;

	RASP_CAPS              raspCaps;

	/*
	  First save the notification functions and print ID messages.
	 */
	if ((fnNotifyEvent == NULL) || (fnNotifyOther == NULL))
	{
		return(X_ERROR);
	}
	fnHighNotifyEvent	= fnNotifyEvent;
	fnHighNotifyOther	= fnNotifyOther;
	sendMsgHighLevel(RHI_WHAT_MSG, 0, whatString);
	sendMsgHighLevel(RHI_DEBUG_MSG, 0, helloString);

	/*
	  Now get the RASP Low Level's capabilities, returning them to the caller if
	  he wants them.
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, 0,
					 "RaspHighInit: RASPLDI_GetCapabilities().");
	if (RASPLDI_GetCapabilities(&raspCaps) != X_OK)
	{
		return(X_ERROR);
	}
	
	raspCapabilities.supported_events					= raspCaps.supported_events;
	raspCapabilities.event_timer_rate					= raspCaps.event_timer_rate;
	raspCapabilities.num_rasps							= raspCaps.num_rasps;
	raspCapabilities.max_event_num_in_fifo				= raspCaps.max_event_num_in_fifo;
	raspCapabilities.num_of_payload_buffers				= raspCaps.num_of_payload_buffers;
	raspCapabilities.number_of_filters					= raspCaps.number_of_filters;
	raspCapabilities.event_generation_every_slot_time	= raspCaps.event_generation_every_slot_time;
	raspCapabilities.PCR_stamp							= raspCaps.PCR_stamp;
	raspCapabilities.local_clock_stamp				    = raspCaps.local_clock_stamp;
	raspCapabilities.trigger_by_event				    = raspCaps.trigger_by_event;
	raspCapabilities.trigger_by_time				    = raspCaps.trigger_by_time;

	
	if (pRaspCapabilities != NULL)
	{
		*pRaspCapabilities = raspCapabilities;
	}

	/*
	  Initialize the RASP Descriptors.
	 */
	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		pRaspDesc->descState = DESC_UNUSED;
	}

	/*
	  Then start up the Task that will receive messages from higher layer
	  software and from the RASP Low Level Driver.  Use a semaphore to make sure
	  that it doesn't try to receive a message before the queue is created.
	 */
	if (NDS_OS_CreateSemaphore(&processCreationSem, 0) != NDS_OS_STATUS_OK)
	{
		return(X_ERROR);
	}
	if (NDS_OS_CreateProcess("raspHigh",
							 raspHighTask,
							 TASK_PRIORITY,
							 (unsigned long) taskStackSize,
							 (unsigned long) maxBufferedEvents,
							 sizeof(RASP_MSG),
                             &raspTaskProcessHandle) != NDS_OS_STATUS_OK)
	{
		xStatus = X_ERROR;
	}
	/*
	  If create process failed or release semaphore failed return an error
	*/
	if ((NDS_OS_ReleaseSemaphore(processCreationSem) != NDS_OS_STATUS_OK) || (xStatus == X_ERROR))
	{
		return(X_ERROR);
	}


	return(xStatus);
}


/******************************************************************************
 *
 * RaspStart -- start a RASP
 *
 * This function is called, by higher layer software, to start one of the RASP
 * units in the STB.  It does this by sending a RASP_START_ID message to the
 * task.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		eventMask			bit mask of PID-independent events to be filtered
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

XSTATUS RaspStart	(XCONNECTION			connectionHandle,
					 XULONG					eventMask,
           			 RASP_INDEXER_EVENT_TYPE     eventType,
					 RASP_TS_MODE				 rspTsMode)
{
	RASP_EVENT				raspEvent;

	raspEvent.event_descriptor	= eventMask;
	return(sendMessageToTask(connectionHandle, RASP_START_ID, &raspEvent));
}


/******************************************************************************
 *
 * RaspStop -- stop a RASP
 *
 * This function is called, by higher layer software, to stop one of the RASP
 * units in the STB.  It does this by sending a RASP_STOP_ID message to the
 * task.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

XSTATUS RaspStop	(XCONNECTION			connectionHandle)
{

	return(sendMessageToTask(connectionHandle, RASP_STOP_ID, NULL));
}


/******************************************************************************
 *
 * RaspAddPidFilter -- filter PID for specified event(s)
 *
 * This function is called, by higher layer software, to tell one of the RASPs
 * to start filtering an Elementary Stream PID for specified event(s).
 * The function sends a RASP_ADD_FILTER_ID message to the task, which performs
 * the actual work.
 *
 * Note that some platforms may not allow a PID filter to be set after the RASP
 * has been started.  For those platforms, this function should not be called
 * after RaspStart for a given recording.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		esPid				the Elementary Stream PID
 *		eventMask			bit mask of events to be filtered;
 *							EVENT_MASK_PAYLOAD set to return payload with event
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

XSTATUS RaspAddPidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask,
							 RASP_INDEXER_EVENT_TYPE     eventType)
{
	RASP_EVENT				raspEvent;

	raspEvent.pid				= esPid;
	raspEvent.event_descriptor	= eventMask;
	return(sendMessageToTask(connectionHandle, RASP_ADD_FILTER_ID, &raspEvent));
}


/******************************************************************************
 *
 * RaspRemovePidFilter -- remove filter for specified event(s)
 *
 * This function is called, by higher layer software, to tell one of the RASPs
 * to stop filtering an Elementary Stream PID for specified event(s).
 *
 * The functionality is not yet implemented; if called, we only return an error
 * status, without printing a message, because we're not sure how much it matters
 * to the caller.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		esPid				the Elementary Stream PID
 *		eventMask			bit mask of events to stop filtering
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

XSTATUS RaspRemovePidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask)
{

	return(X_ERROR);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * raspHighTask -- RASP High Level Component task
 *
 * This function is a task, or thread, which implements the functionality of the
 * RASP High Level Component.  It is started up at system initialization time,
 * and never terminates.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		never returns
 *
 ******************************************************************************/

static void raspHighTask	(void				   *dummy)
{
	int						osStatus;
	RASP_MSG				raspMsg;
	RASP_DESCRIPTOR		   *pRaspDesc;
	int						creationComplete;

	/*
	  Wait for the process creation semaphore to be released, before starting.
	 */
	creationComplete = (NDS_OS_RequestSemaphore(processCreationSem) == NDS_OS_STATUS_OK);
	sendMsgHighLevel(RHI_DEBUG_MSG, 0,
					 "RASP High Level task starting ...");

	while (creationComplete)
	{
		/*
		  Get the next message, aborting the task on error.
		 */
		if ((osStatus = NDS_OS_Get_MessageEx(raspTaskProcessHandle, &raspMsg, sizeof(raspMsg))) != NDS_OS_STATUS_OK)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, 0,
							 "raspHighTask: NDS_OS_Get_MessageEx returned status %d!",
							 osStatus);
			break;
		}
		switch (raspMsg.msgId)
		{
		case RASP_START_ID:
			raspStart(raspMsg.connectionHandle, raspMsg.raspEvent.event_descriptor);
			break;
		case RASP_STOP_ID:
			raspStop(raspMsg.connectionHandle);
			break;
		case RASP_ADD_FILTER_ID:
			raspAddFilter(raspMsg.connectionHandle, raspMsg.raspEvent.pid, raspMsg.raspEvent.event_descriptor);
			break;
		case RASP_EVENTS_ID:
			processEvent(raspMsg.connectionHandle, &raspMsg.raspEvent);
			break;
		case RASP_LOG_OVERFLOW_ID:
			/*
			  Look for a Started RASP Descriptor with the specified XConnection.
			  If not found, skip this message.
			 */
			if (((pRaspDesc = getRaspDesc(raspMsg.connectionHandle)) == NULL) ||
				(pRaspDesc->descState != DESC_STARTED))
			{
				sendMsgHighLevel(RHI_ABORT_CONNECTION, raspMsg.connectionHandle,
								 "raspHighTask: No Started RASP Descriptor for Overflowed XConnection %u!",
								 raspMsg.connectionHandle);
				break;
			}
			sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
							 "raspHighTask: RASP Low Level reported overflow on XConnection %u!",
							 pRaspDesc->connectionHandle);
			break;
		case RASP_STATUS_ID:
			printStat(raspMsg.connectionHandle, raspMsg.raspEvent.event_descriptor);
			break;
		default:
			sendMsgHighLevel(RHI_ERROR_MSG, 0,
							 "raspHighTask: invalid message id=%u; xcon=%u, pid=%u, mask=0x%x!",
							 raspMsg.msgId,
							 raspMsg.connectionHandle,
							 raspMsg.raspEvent.pid,
							 raspMsg.raspEvent.event_descriptor);
			break;
		}
	}

	/*
	  An error occurred, and we can't continue.  Just wait forever.
	 */
	while (1)
	{
		sendMsgHighLevel(RHI_ERROR_MSG, 0,
						 "raspHighTask: Aborting main loop!");
		NDS_OS_Time_Delay(-1);
	}
}


/******************************************************************************
 *
 * RaspEventNotifyFunction -- RASP Low Level event notification
 *
 * This function is called, by the RASP Low Level Driver, to pass events to the
 * RASP High Level Component.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		NumEvents			number of events being passed
 *		RaspEvent			-> events being passed
 *
 * OUTPUTS
 *		returns			XSTATUS -- details TBD
 *
 ******************************************************************************/

static XSTATUS RaspEventNotifyFunction	(XCONNECTION			connectionHandle,
										 XUSHORT				NumEvents,
										 RASP_EVENT		        RaspEvent[])
{
	XSTATUS					xStatus;


	/*
	  Send the events, one at a time, to the task.
	 */

	while (NumEvents-- > 0)
	{
	
		if ((xStatus = sendMessageToTask(connectionHandle, RASP_EVENTS_ID, RaspEvent++)) != X_OK)
		{
			return(xStatus);
		}
		
	}

	return(X_OK);
}


/******************************************************************************
 *
 * RaspOverflowNotifyFunction -- RASP Low Level overflow notification
 *
 * This function is called, by the RASP Low Level Driver, to notify the
 * RASP High Level Component that its event FIFO has overflowed.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *
 * OUTPUTS
 *		returns			XSTATUS -- details TBD
 *
 ******************************************************************************/

static XSTATUS RaspOverflowNotifyFunction	(XCONNECTION			connectionHandle)
{
	XSTATUS					xStatus;

	if ((xStatus = sendMessageToTask(connectionHandle, RASP_LOG_OVERFLOW_ID, NULL)) != X_OK)
	{
		return(xStatus);
	}

	return(X_OK);
}


/******************************************************************************
 *
 * raspStart -- start a RASP
 *
 * This function is called, by the RASP High Level task, to set up a RASP unit
 * to process a stream that is about to be recorded.  This is done by calling a
 * sequence of functions in the RASP Low Level Driver.
 *
 * INPUTS
 *		connectionHandle		XConnection
 *		eventMask				bit mask of PID-independent events to be filtered
 *
 * OUTPUTS
 *		returns				X_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/

static XSTATUS raspStart	(XCONNECTION			connectionHandle,
							 XULONG					eventMask)
{
	XSTATUS					xStatus;
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;

	/*
	  Get an RASP Descriptor for the XConnection.  If it's already started,
	  return an error.
	 */
	if ((pRaspDesc = getRaspDesc(connectionHandle)) != NULL)
	{
		if (pRaspDesc->descState == DESC_STARTED)
		{
			sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
							 "raspStart: XConnection %u already started!",
							 pRaspDesc->connectionHandle);
			return(X_ERROR);
		}
	}
	/*
	  If there's no RASP Descriptor for the XConnection, allocate one.
	 */
	else
	{
		if ((pRaspDesc = allocRaspDesc(connectionHandle)) == NULL)
		{
			sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
							 "raspStart: Can't allocate RASP Descriptor for XConnection %u!",
							 connectionHandle);
			return(X_ERROR);
		}
	}

	/*
	  We have an Unstarted Descriptor.  Reset the RASP and set the notification
	  functions.
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
					 "raspStart: RASPLDI_Reset(xCon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_Reset(pRaspDesc->connectionHandle)) != X_OK)
	{
		sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
						 "raspStart: RASPLDI_Reset(%u) returned status %u!",
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
					 "raspStart: RASPLDI_SetEventNotifyFunction(xCon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_SetEventNotifyFunction(pRaspDesc->connectionHandle,
												  RaspEventNotifyFunction)) != X_OK)
	{
		sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
						 "raspStart: RASPLDI_SetEventNotifyFunction(%u, func) returned status %u!",
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
					 "raspStart: RASPLDI_SetOverflowNotifyFunction(xCon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_SetOverflowNotifyFunction(pRaspDesc->connectionHandle,
													 RaspOverflowNotifyFunction)) != X_OK)
	{
		sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
						 "raspStart: RASPLDI_SetOverflowNotifyFunction(%u, func) returned status %u!",
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}

	/*
	  Configure the RASP to send us events every time that at least 1 is put
	  into the log, with the PID-independent events specified by the caller.
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
					 "raspStart: RASPLDI_Configure(xCon=%u,tr=%u,ew=0,tw=0,msk=0x%08x)",
					 pRaspDesc->connectionHandle,
					 F_TRIGGER_BY_EVENT,
					 eventMask);
	if ((xStatus = RASPLDI_Configure(pRaspDesc->connectionHandle,
									 F_TRIGGER_BY_EVENT,
									 0, 0,
									 eventMask)) != X_OK)
	{
		sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
						 "raspStart: RASPLDI_Configure(%u, %u, 0, 0, 0x%x) returned status %u!",
						 pRaspDesc->connectionHandle,
						 F_TRIGGER_BY_EVENT,
						 eventMask,
						 xStatus);
		return(xStatus);
	}

	/*
	  Now set the RASP to filter the PIDs as specified by preceding calls to
	  raspAddFilter.
	 */
	for (pPidFilter = &pRaspDesc->pidFilters[0];
		 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
		 pPidFilter++)
	{
		if (pPidFilter->pid != INVALID_PID)
		{
			if ((xStatus = setPidFilter(pRaspDesc, pPidFilter)) != X_OK)
			{
				return(xStatus);
			}
		}
	}

	/*
	  Start the specified RASP!
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
					 "raspStart: RASPLDI_Start(xCon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_Start(pRaspDesc->connectionHandle)) != X_OK)
	{
		sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
						 "raspStart: RASPLDI_Start(%u) returned status %u!",
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}

	/*
	  Finally, indicate that the RASP has been started, and return.
	 */
	pRaspDesc->descState = DESC_STARTED;

	/*
	  Send a notification that we're done, and reset the RASP.
	 */
	(*fnHighNotifyOther) (connectionHandle, RHI_STARTED_ID, 0);

	return(X_OK);
}


/******************************************************************************
 *
 * raspStop -- stop a RASP
 *
 * This function is called, by the RASP High Level task, to stop a RASP unit's
 * processing of a stream that has been recorded.  This is done by calling a
 * function in the RASP Low Level Driver, after checking the recording's status
 * and passing information to the higher layer.
 *
 * INPUTS
 *		connectionHandle		XConnection
 *
 * OUTPUTS
 *		returns				X_OK if no errors encountered,
 *							otherwise failure status
 *
 ******************************************************************************/

static XSTATUS raspStop	(XCONNECTION			connectionHandle)
{
	XSTATUS					xStatus;
	XSTATUS					tempStatus;
	RASP_DESCRIPTOR		   *pRaspDesc;
	COMMON_RASP_EVENT		dummyCommonRaspEvent;
	RASP_EVENT				dummyRaspEvent;
	META_PACKET_NUM			packetsSinceLast;

	/*
	  Look for a RASP Descriptor with the specified XConnection.  If none,
	  that's an error.
	 */
	if ((pRaspDesc = getRaspDesc(connectionHandle)) == NULL)
	{
		sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
						 "raspStop: No Descriptor for XConnection %u!",
						 connectionHandle);
		xStatus = X_ERROR;
	}

	else
	{
		/*
		  We've got a RASP Descriptor with the specified XConnection.  If it
		  isn't started, that's an error.
		 */
		if (pRaspDesc->descState != DESC_STARTED)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
							 "raspStop: XConnection %u at state %u!",
							 pRaspDesc->connectionHandle,
							 pRaspDesc->descState);
			xStatus = X_ERROR;
		}

		else
		{
			/*
			  The RASP was started.  If no events were received for the
			  recording, that's an error.
			 */
			if (pRaspDesc->eventsReceived == 0)
			{
				sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
								 "raspStop: No events received on XConnection %u!",
								 pRaspDesc->connectionHandle);
				xStatus = X_ERROR;
			}

			else
			{
				/*
				  Events were received for the recording.  Get the final Timer
				  and Packet Number, and send them as a final event.
				 */
				sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
								 "raspStop: RASPLDI_GetTimerAndPacketNumber(xCon=%u).",
								 pRaspDesc->connectionHandle);
				if ((xStatus = RASPLDI_GetTimerAndPacketNumber(pRaspDesc->connectionHandle,
															   &dummyRaspEvent.timer,
															   &dummyRaspEvent.packet_number)) != X_OK)
				{
					sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
									 "raspStop: RASPLDI_GetTimerAndPacketNumber(%u) returned status %u!",
									 pRaspDesc->connectionHandle,
									 xStatus);
				}
				else
				{	
					dummyCommonRaspEvent.timer         = dummyRaspEvent.timer;
					dummyCommonRaspEvent.event_descriptor	   = 0;
					dummyCommonRaspEvent.PCR				   = 0;
					dummyCommonRaspEvent.pid				   = 0;
					
					XI64SetLong(&packetsSinceLast, 0, (dummyRaspEvent.packet_number - pRaspDesc->lastPacketNumber));
		            XI64Add(&pRaspDesc->lastEventPacket, &pRaspDesc->lastEventPacket, &packetsSinceLast);
					
					dummyCommonRaspEvent.packet_number = pRaspDesc->lastEventPacket;

					(*fnHighNotifyEvent) (pRaspDesc->connectionHandle, &dummyCommonRaspEvent, NULL, 0);
				}
			}
		}

		/*
		  Whether or not the RASP was started, deallocate the Descriptor.
		 */
		pRaspDesc->descState = DESC_UNUSED;
	}

	/*
	  Send a notification that we're done, and reset the RASP.
	 */
	(*fnHighNotifyOther) (connectionHandle, RHI_STOPPED_ID, 0);
	sendMsgHighLevel(RHI_DEBUG_MSG, connectionHandle,
					 "raspStop: RASPLDI_Reset(xCon=%u).",
					 connectionHandle);
	if ((tempStatus = RASPLDI_Reset(connectionHandle)) != X_OK)
	{
		sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
						 "raspStop: RASPLDI_Reset(%u) returned status %u!",
						 connectionHandle,
						 tempStatus);
		xStatus = tempStatus;
	}

	return(xStatus);
}


/******************************************************************************
 *
 * raspAddFilter -- filter PID for specified event(s)
 *
 * This function is called, by the RASP High Level task, to set up filtering of
 * a PID by a RASP unit for a stream that is about to be recorded.  This is done
 * by saving the filtering information in the RASP Descriptor, from which it
 * will be read by function raspStart above.
 *
 * Note that this function may be called multiple times for the same PID, before
 * the RASP is started.  In this case, that PID will be filtered for every event
 * specified in a call.
 *
 * If the specified RASP already has been started, setPidFilter is called to add
 * this filter.  Otherwise, raspStart will do this.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		pid					the PID to be filtered
 *		eventMask			bit mask of events to be filtered;
 *							EVENT_MASK_PAYLOAD set to return payload with event
 *
 * OUTPUTS
 *		returns			X_OK if RASP started,
 *						failure status if not
 *
 ******************************************************************************/

static XSTATUS raspAddFilter	(XCONNECTION			connectionHandle,
								 XUSHORT				pid,
								 XULONG					eventMask)
{
	XSTATUS					xStatus;
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;
	XULONG					payloadMask;

	/*
	  First look for an existing RASP Descriptor for the XConnection.
	 */
	if ((pRaspDesc = getRaspDesc(connectionHandle)) != NULL)
	{
		/*
		  Look for a previously defined filter for this PID.  If there is none,
		  look for an available slot.
		 */
		if ((pPidFilter = getPidFilter(pRaspDesc, pid)) == NULL)
		{
			if ((pPidFilter = getPidFilter(pRaspDesc, INVALID_PID)) == NULL)
			{
				sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
								 "raspAddFilter: No available filter for mask 0x%08x for pid %u!",
								 eventMask,
								 pid);
				return(X_ERROR);
			}
		}
	}

	/*
	  If there's no existing RASP Descriptor for the XConnection, allocate a new
	  one and use its first slot.
	 */
	else
	{
		if ((pRaspDesc = allocRaspDesc(connectionHandle)) == NULL)
		{
			sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
							 "raspAddFilter: Can't allocate RASP Descriptor for XConnection %u!",
							 connectionHandle);
			return(X_ERROR);
		}
		pPidFilter = &pRaspDesc->pidFilters[0];
	}

	/*
	  Set the payload mask according to whether packet payload has been
	  requested for the event(s).
	 */
	if (eventMask & EVENT_MASK_PAYLOAD)
	{
		payloadMask	= eventMask & ~EVENT_MASK_PAYLOAD;
		eventMask	= payloadMask;
	}
	else
	{
		payloadMask	= 0;
	}

	/*
	  Set the filter according to whether or not this is the first for the PID.
	 */
	if (pPidFilter->pid == INVALID_PID)
	{
		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
						 "raspAddFilter: PID %u (0x%06x,0x%06x)",
						 pid,
						 eventMask,
						 payloadMask);
		pPidFilter->pid			= pid;
		pPidFilter->eventMask	= eventMask;
		pPidFilter->payloadMask	= payloadMask;
	}
	else
	{
		eventMask				|= pPidFilter->eventMask;
		payloadMask				|= pPidFilter->payloadMask;
		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
						 "raspAddFilter: PID %u (0x%06x,0x%06x) -> (0x%06x,0x%06x)",
						 pid,
						 pPidFilter->eventMask,
						 pPidFilter->payloadMask,
						 eventMask,
						 payloadMask);
		pPidFilter->eventMask	= eventMask;
		pPidFilter->payloadMask	= payloadMask;
	}

	/*
	  If this RASP already has been started, add this filter.
	 */
	if (pRaspDesc->descState == DESC_STARTED)
	{
		if ((xStatus = setPidFilter(pRaspDesc, pPidFilter)) != X_OK)
		{
			return(xStatus);
		}
	}

	return(X_OK);
}


/******************************************************************************
 *
 * processEvent -- process Event received from RASP Low Level
 *
 * This function is called, by the RASP High Level task, to process an Event
 * that has been received from the RASP Low Level Driver.  After checking for
 * error conditions and adjusting fields, it sends the Event to the higher layer
 * software.
 *
 * INPUTS
 *		connectionHandle		XConnection
 *		pRaspEvent				-> event to be processed
 *
 * OUTPUTS
 *		returns				X_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/

static XSTATUS processEvent	(XCONNECTION			connectionHandle,
							 RASP_EVENT	   *pRaspEvent)
{
	XSTATUS						xStatus;
	RASP_DESCRIPTOR			   *pRaspDesc;
	RASP_PID_FILTER			   *pPidFilter;
	XUCHAR						packetPayload[TRANSPORT_PAYLOAD_LEN];
	unsigned int				payloadLength;
	META_PACKET_NUM				packetsSinceLast;
	
	COMMON_RASP_EVENT           commonRaspEvent;

	/*
	  Look for a Started RASP Descriptor with the specified XConnection.
	  If not found, return an error.
	 */
	if (((pRaspDesc = getRaspDesc(connectionHandle)) == NULL) ||
		(pRaspDesc->descState != DESC_STARTED))
	{
		sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
						 "processEvent: No Descriptor for Started XConnection %u!",
						 connectionHandle);
		return(X_ERROR);
	}

	/*
	  If we haven't received an event since starting the RASP, this event should
	  have First Recorded Packet.  If not, just discard the event.
	 */
	if (pRaspDesc->eventsReceived == 0)
	{
		if (!(pRaspEvent->event_descriptor & COMMON_FIRST_RECORDED_PACKET))
		{
			sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
							 "processRaspEvent(xCon=%u): Discarding event before FIRST_RECORDED_PACKET!",
							 connectionHandle);
			return(X_ERROR);
		}
		XI64SetLong(&pRaspDesc->lastEventPacket, 0, 0);
	}

	/*
	  If we have received other events since starting the RASP, this event
	  should not have First Recorded Packet.  If it does, abort the recording.
	 */
	else
	{
		if (pRaspEvent->event_descriptor & COMMON_FIRST_RECORDED_PACKET)
		{
			sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
							 "processRaspEvent(xCon=%u): Additional event with FIRST_RECORDED_PACKET!",
							 connectionHandle);
			return(X_ERROR);
		}

		XI64SetLong(&packetsSinceLast, 0, (pRaspEvent->packet_number - pRaspDesc->lastPacketNumber));
		XI64Add(&pRaspDesc->lastEventPacket, &pRaspDesc->lastEventPacket, &packetsSinceLast);
	}
	pRaspDesc->lastPacketNumber = pRaspEvent->packet_number;

	commonRaspEvent.packet_number	 = pRaspDesc->lastEventPacket;
	commonRaspEvent.event_descriptor = pRaspEvent->event_descriptor;
	commonRaspEvent.pid              = pRaspEvent->pid ;
	commonRaspEvent.timer			 = pRaspEvent->timer ;
	commonRaspEvent.PCR				 = pRaspEvent->PCR ;

	/*
	  Try to get the packet payload, if it was requested for this event.
	  Update the appropriate counter(s).
	 */
	payloadLength = 0;
	if ((pPidFilter = getPidFilter(pRaspDesc, pRaspEvent->pid)) != NULL)
	{
		if (pRaspEvent->event_descriptor & pPidFilter->payloadMask)
		{
			pRaspDesc->payloadsRequested++;
			if ((xStatus = RASPLDI_GetTSPayload(pRaspDesc->connectionHandle,
												pRaspEvent->packet_number,
												packetPayload)) == X_OK)
			{
				payloadLength = TRANSPORT_PAYLOAD_LEN;
				pRaspDesc->payloadsReceived++;
			}
		}
	}

	/*
	  Update the event counter, send the event to the higher layer, and return
	  to the caller.
	 */
	pRaspDesc->eventsReceived++;
	(*fnHighNotifyEvent) (connectionHandle,
						  &commonRaspEvent,
						  (payloadLength) ? packetPayload : NULL,
						  payloadLength);
	return(X_OK);
}


/******************************************************************************
 *
 * setPidFilter -- set the filter for a specified PID
 *
 * This function is called to set the filter (event and payload masks) for a
 * specified PID in a recording.  This is done by calling RASPLDI_SetEventMask.
 *
 * INPUTS
 *		pRaspDesc				-> RASP Descriptor
 *		pPidFilter				-> Filter Descriptor for the PID
 *
 * OUTPUTS
 *		returns				X_OK if filter set successfully,
 *							failure status if not
 *
 ******************************************************************************/

static XSTATUS setPidFilter	(const RASP_DESCRIPTOR	   *pRaspDesc,
							 const RASP_PID_FILTER	   *pPidFilter)
{
	XSTATUS					xStatus;
	XUCHAR					filterNum;

	filterNum = (XUCHAR) (pPidFilter - &pRaspDesc->pidFilters[0]);
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
					 "setPidFilter: RASPLDI_SetEventMask(f=%u,pid=%u): (0x%06x,0x%06x)",
					 filterNum,
					 pPidFilter->pid,
					 pPidFilter->eventMask,
					 pPidFilter->payloadMask);
	if ((xStatus = RASPLDI_SetEventMask(pRaspDesc->connectionHandle,
										filterNum,
										pPidFilter->pid,
										pPidFilter->eventMask,
										pPidFilter->payloadMask)) != X_OK)
	{
		sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
						 "setPidFilter: RASPLDI_SetEventMask(%u,%u,%u,0x%06x,0x%06x) ret %u!",
						 pRaspDesc->connectionHandle,
						 filterNum,
						 pPidFilter->pid,
						 pPidFilter->eventMask,
						 pPidFilter->payloadMask,
						 xStatus);
		return(xStatus);
	}

	return(X_OK);
}


/******************************************************************************
 *
 * sendMessageToTask -- send a message to the task
 *
 * This function send a message, with caller-supplied parameters, to the task.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		msgId				message ID
 *		pRaspEvent			-> event to be sent in message,
 *							or NULL if not required for this ID
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

static XSTATUS sendMessageToTask	(XCONNECTION			connectionHandle,
									 XUCHAR					msgId,
									 RASP_EVENT	   *pRaspEvent)
{
	int						osStatus;
	RASP_MSG				raspMsg;

	raspMsg.connectionHandle	= connectionHandle;
	raspMsg.msgId				= msgId;
	if (pRaspEvent != NULL)
	{
		raspMsg.raspEvent		= *pRaspEvent;
	}

	if ((osStatus = NDS_OS_Send_MessageEx(raspTaskProcessHandle, &raspMsg, sizeof(raspMsg))) != NDS_OS_STATUS_OK)
	{
		sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
						 "rsph_ldi sendMessageToTask: NDS_OS_Send_MessageEx returned status %d!",
						 osStatus);
		return(X_ERROR);
	}

	return(X_OK);
}


/******************************************************************************
 *
 * getPidFilter -- get pointer to PID filter
 *
 * This function returns a pointer to the filter structure for a given PID.  If
 * such a structure isn't found, an error status is returned.
 *
 *** No error message is printed if the requested structure isn't found!
 *** For some callers, that isn't an error.
 *
 * INPUTS
 *		pRaspDesc			-> RASP Descriptor
 *		pid					the PID number
 *
 * OUTPUTS
 *		returns			-> PID filter structure,
 *						or NULL if not found
 *
 ******************************************************************************/

static RASP_PID_FILTER *getPidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
										 XUSHORT				pid)
{
	RASP_PID_FILTER		   *pPidFilter;

	/*
	  Search the RASP Descriptor's filter structures for one with this PID.
	  If found, return it to the caller.
	 */
	for (pPidFilter = &pRaspDesc->pidFilters[0];
		 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
		 pPidFilter++)
	{
		if (pPidFilter->pid == pid)
		{
			return(pPidFilter);
		}
	}

	/*
	  We can't find a filter structure for this PID, so return NULL.
	 */
	return(NULL);
}


/******************************************************************************
 *
 * getRaspDesc -- get RASP Descriptor
 *
 * This function returns a pointer to the RASP Descriptor for a specified
 * XConnection.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *
 * OUTPUTS
 *		returns			-> RASP Descriptor,
 *						or NULL if not found
 *
 ******************************************************************************/

static RASP_DESCRIPTOR *getRaspDesc	(XCONNECTION			connectionHandle)
{
	RASP_DESCRIPTOR		   *pRaspDesc;

	/*
	  Look for a RASP Descriptor in use for the specified XConnection.
	  If found, return it to the caller.
	 */
	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		if ((pRaspDesc->connectionHandle == connectionHandle) &&
			(pRaspDesc->descState != DESC_UNUSED))
		{
			return(pRaspDesc);
		}
	}

	/*
	  We can't find a RASP Descriptor for the XConnection, so return NULL.
	 */
	return(NULL);
}


/******************************************************************************
 *
 * allocRaspDesc -- allocate RASP Descriptor
 *
 * This function allocates an used RASP Descriptor for a specified XConnection,
 * returning a pointer to it.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *
 * OUTPUTS
 *		returns			-> RASP Descriptor,
 *						or NULL if not found
 *
 ******************************************************************************/

static RASP_DESCRIPTOR *allocRaspDesc	(XCONNECTION			connectionHandle)
{
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;

	/*
	  Look for an unused RASP Descriptor.  If found, initialize it and
	  return it to the caller.
	 */
	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		if (pRaspDesc->descState == DESC_UNUSED)
		{
			pRaspDesc->connectionHandle		= connectionHandle;
			pRaspDesc->descState			= DESC_UNSTARTED;
			pRaspDesc->eventsReceived		= 0;
			pRaspDesc->payloadsRequested	= 0;
			pRaspDesc->payloadsReceived		= 0;
			for (pPidFilter = &pRaspDesc->pidFilters[0];
				 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
				 pPidFilter++)
			{
				pPidFilter->pid = INVALID_PID;
			}
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
							 "allocRaspDesc: Allocated for XConnection %u.",
							 pRaspDesc->connectionHandle);
			return(pRaspDesc);
		}
	}

	/*
	  We can't find an unused RASP Descriptor, so return NULL to the caller.
	 */
	return(NULL);
}


/******************************************************************************
 *
 * sendMsgHighLevel -- send a formatted message to the High Level software
 *
 * This function formats and sends a message to the High Level software,
 * presumably to be printed on the debug console.
 *
 * The function takes a parameter indicating its severity level, which is passed
 * along with the message.
 *
 * INPUTS
 *		notifyId			notification ID, indicating the severity level
 *		connectionHandle	XConnection, if applicable to notification
 *		formatString		standard C formatting string
 *		...					arguments to be formatted
 *
 * OUTPUTS
 *		returns			X_OK if message sent to High Level,
 *						failure status otherwise
 *
 ******************************************************************************/

static XSTATUS sendMsgHighLevel	(RHI_NOTIFY_ID			notifyId,
								 XCONNECTION			connectionHandle,
								 const char			   *formatString, ...)
{
	char					printBuffer[200];
	va_list					list;

	va_start(list, formatString);
	if (vsprintf(printBuffer, formatString, list) < 0)
	{
		return(X_ERROR);
	}

	(*fnHighNotifyOther) (connectionHandle, notifyId, printBuffer);
	return(X_OK);
}

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * RaspHighStat -- print information about the RASP High Level Component
 *
 * This function shows the current status of the Component.  It does this by
 * sending a message to the task, which calls printStat to print the status.
 *
 * INPUTS
 *		connectionHandle	XConnection for which to print information
 *		fullStat			if True, print full report;
 *							else summary
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

XSTATUS RaspHighStat	(XCONNECTION			connectionHandle,
						 int					fullStat)
{
	RASP_EVENT				raspEvent;

	raspEvent.event_descriptor = (XULONG) fullStat;
	return(sendMessageToTask(connectionHandle, RASP_STATUS_ID, &raspEvent));
}


static XSTATUS printStat	(XCONNECTION			connectionHandle,
							 XULONG					fullStat)
{
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;

	sendMsgHighLevel(RHI_DEBUG_MSG, 0, whatString);
	sendMsgHighLevel(RHI_DEBUG_MSG, 0, helloString);
	sendMsgHighLevel(RHI_DEBUG_MSG, 0,
					 "rsph_ldi: %u units in RASP Driver, %u in RASP High.",
					 raspCapabilities.num_rasps,
					 MAX_RASP_UNITS);

	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		if ((pRaspDesc->connectionHandle == connectionHandle) &&
			(pRaspDesc->descState != DESC_UNUSED))
		{
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
							 "          XCon %u %s; %u events, %u/%u payloads.",
							 pRaspDesc->connectionHandle,
							 (pRaspDesc->descState == DESC_STARTED) ? "Started" : "Unstarted",
							 pRaspDesc->eventsReceived,
							 pRaspDesc->payloadsReceived,
							 pRaspDesc->payloadsRequested);
			for (pPidFilter = &pRaspDesc->pidFilters[0];
				 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
				 pPidFilter++)
			{
				if (pPidFilter->pid != INVALID_PID)
				{
					sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
									 "          filter %u, PID %u (0x%08x,0x%08x)",
									 (pPidFilter - &pRaspDesc->pidFilters[0]),
									 pPidFilter->pid,
									 pPidFilter->eventMask,
									 pPidFilter->payloadMask);
				}
			}
		}
	}

	return(X_OK);
}
