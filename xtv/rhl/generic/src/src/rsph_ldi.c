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
#ifdef RASP_BUILD_INC_XTVSERV
#include "xtvser_common.h"
#endif

#define MODULE_NAME				"RASP High Level"
#define MODULE_NAME_NDSUK		"RaspHigh"

#define FILE_NAME				"rsph_ldi.c"
#define FILE_DATE				__DATE__" " __TIME__
#define FILE_DATE_NDSUK			__DATE__

/*
  Get macros values from XTV Services, or specify default values.
 */
#ifdef RASP_BUILD_INC_XTVSERV
#define BUILD_PROCESSOR			XTVSER_CONFIG_CPU_NAME
#define BUILD_MESSAGE			XTVSER_BUILD_TYPE

#else
#define BUILD_PROCESSOR			"UnknownProc"
#define BUILD_MESSAGE			"DEBUG"
#endif

#include "rhl_version.h"

#ifdef RASP_BUILD_INC_XTVSERV
const char *RASP_VersionString = XTVSER_VERSION_STRING(MODULE_NAME, RHL_VERSION);
#else
const char *RASP_VersionString = "@(#)"MODULE_NAME" "RHL_VERSION" "FILE_DATE;
#endif

static const char *helloString		= FILE_NAME;
static const char *RcsId			= \
	"@@"MODULE_NAME_NDSUK"@ObjectVer@"RHL_VERSION_NDSUK"@"BUILD_PROCESSOR"@"BUILD_MESSAGE"@"FILE_DATE_NDSUK"@";


#include <stdarg.h>
#include <stdio.h>		/* to call vsprintf() */
#include <string.h>		/* to call strcpy() */
#include "raspldi.h"
#include "xtt367.h"
#include "porting.h"
#include "rasp_hil.h"
#include "rasp_com_int.h"

/*
  Define parameters for the task.  The priority must be coordinated with other
  clients of the Porting Layer; Aharon Rozenhauz currently is responsible.
 */
#define TASK_PRIORITY			NDS_OS_PRIORITY_10
#define MAX_FILTERS_PER_RASP	16
#define INVALID_PID				0xFFFF

#define XCON_NOT_KNOWN          0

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
#ifdef RASP_STUB_ES_PES_INDEXING
	RASP_PAYLOAD_EVENTS_ID,
#endif
	RASP_LOG_OVERFLOW_ID,
	RASP_STATUS_ID,
	RASP_OPEN_DESC_ID,
	RASP_CLOSE_DESC_ID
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
	RASP_HIGH_CONTEXT	raspHighConHandle;
	XUCHAR				msgId;
	RASP_EVENT	        raspEvent;
#ifdef RASP_STUB_ES_PES_INDEXING
	COMMON_RASP_PAYLOAD_EVENT	raspPayloadEvent;
#endif
} RASP_MSG;

/*
  Define a descriptor containing the state of one of the RASP units in the STB.
 */
typedef enum
{
	DESC_UNUSED,
	DESC_UNSTARTED,
	DESC_STARTED,
	DESC_STOPPED
} RASP_DESC_STATE;

typedef struct
{
	XUSHORT					pid;
	XUSHORT					eventCounter;
	XULONG					eventMask;
	XULONG					payloadMask;
} RASP_PID_FILTER;

typedef struct
{
	XCONNECTION				connectionHandle;
	RASP_HIGH_CONTEXT		raspHighConHandle;
	RASP_DESC_STATE			descState;
	RASP_PID_FILTER			pidFilters[MAX_FILTERS_PER_RASP];
	unsigned int			eventsReceived;
	unsigned int			payloadsRequested;
	unsigned int			payloadsReceived;
	XULONG					lastPacketNumber;
	META_PACKET_NUM			lastEventPacket;
	XULONG					lastTicks;
#ifdef RASP_STUB_ES_PES_INDEXING
	XULONG					lastPayloadPacketNumber;
	META_PACKET_NUM			lastPayloadEventPacket;
	XBOOL					bUseHeaderQueue;	
	XBOOL					bUsePayloadQueue;	
#endif
} RASP_DESCRIPTOR;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static NDS_OS_MAIN_FUNCTION				raspHighTask;

static XSTATUS RaspEventNotifyFunction	(XCONNECTION			connectionHandle,
										 XUSHORT				NumEvents,
										 RASP_EVENT				RaspEvent[]);
#ifdef RASP_STUB_ES_PES_INDEXING
static XSTATUS RaspPayloadEventNotifyFunction	(
										XCONNECTION				connectionHandle,
										XUSHORT					NumEvents,
										COMMON_RASP_PAYLOAD_EVENT	RaspPayloadEvent[]);
#endif

static XSTATUS RaspOverflowNotifyFunction	(XCONNECTION			connectionHandle);


static XSTATUS raspStart	(RASP_HIGH_CONTEXT		raspHighConHandle,
							 XULONG					eventMask);

static XSTATUS raspStop	(RASP_HIGH_CONTEXT		raspHighConHandle);

static XSTATUS raspAddFilter	(RASP_HIGH_CONTEXT		raspHighConHandle,
								 XUSHORT				pid,
								 XULONG					eventMask);

static XSTATUS raspRemoveFilter	(RASP_HIGH_CONTEXT		raspHighConHandle,
								 XUSHORT				pid,
								 XULONG					eventMask);

static XSTATUS getLastEvent 	(RASP_DESCRIPTOR	   *pRaspDesc);


static XSTATUS processEvent	(XCONNECTION	connectionHandle,
							 RASP_EVENT	   *pRaspEvent);

#ifdef RASP_STUB_ES_PES_INDEXING
static XSTATUS processPayloadEvent	(XCONNECTION			connectionHandle,
									 COMMON_RASP_PAYLOAD_EVENT	*pRaspPayloadEvent);
#endif

static XSTATUS setPidFilter	(const RASP_DESCRIPTOR	   *pRaspDesc,
							 const RASP_PID_FILTER	   *pPidFilter);

static XSTATUS getNumOfRaspEvents	(const XULONG		 eventMask,
									 int				*pNum);

static XSTATUS sendMessageToTask	(XCONNECTION			connectionHandle,
									 RASP_HIGH_CONTEXT		raspHighConHandle,
									 XUCHAR					msgId,
									 RASP_EVENT				*pRaspEvent,
									 COMMON_RASP_PAYLOAD_EVENT	*pRaspPayloadEvent);

static RASP_PID_FILTER *getPidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
										 XUSHORT				pid);

static RASP_DESCRIPTOR *getRaspDesc	(RASP_HIGH_CONTEXT		raspHighConHandle);

static RASP_DESCRIPTOR *getRaspDescByXcon (XCONNECTION		connectionHandle);

static XSTATUS allocRaspDesc	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle);

static XSTATUS releaseRaspDesc	(RASP_HIGH_CONTEXT      raspHighConHandle);

static XSTATUS sendMsgHighLevel	(RHI_NOTIFY_ID			notifyId,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 const char			   *formatString, ...);

static XSTATUS printStat	(RASP_HIGH_CONTEXT		raspHighConHandle);

static XSTATUS errorRecover (RASP_HIGH_CONTEXT		raspHighConHandle);

static void printVersionString (void);

/******************** MODULE-LEVEL DATA ***************************************/

static unsigned long			raspTaskProcessHandle;
static void					   *processCreationSem;

static RHI_FN_NOTIFY_EVENT		fnHighNotifyEvent;
static RHI_FN_NOTIFY_OTHER		fnHighNotifyOther;
#ifdef RASP_STUB_ES_PES_INDEXING
static RHI_FN_NOTIFY_PAYLOAD_QUEUE_EVENT fnHighNotifyPayloadQueueEvent;
static COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS	raspTpPayloadCapabilities;
#endif
static COMMON_RASP_CAPS			raspCapabilities;

static RASP_DESCRIPTOR			raspDescriptors[MAX_RASP_UNITS];

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
XSTATUS RaspHighInit	(unsigned int							maxBufferedEvents,
						 unsigned int							taskStackSize,
						 RHI_FN_NOTIFY_EVENT					fnNotifyEvent,
						 RHI_FN_NOTIFY_PAYLOAD_QUEUE_EVENT 		fnNotifyPayloadQueueEvent,
						 RHI_FN_NOTIFY_OTHER					fnNotifyOther,
						 COMMON_RASP_CAPS						*pRaspCapabilities,
						 COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS		*pRaspPayloadQueueCapabilities)
{
	XSTATUS                xStatus = XSTATUS_OK;
	
	RASP_DESCRIPTOR		   *pRaspDesc;
    char				   *temp;
	RASP_CAPS              raspCaps;

#ifndef RASP_STUB_ES_PES_INDEXING
	UNUSED_ARGUMENT(fnNotifyPayloadQueueEvent);
	UNUSED_ARGUMENT(pRaspPayloadQueueCapabilities);
#endif

	temp = (char *)RcsId; /* for compilers that may optimize away variables that are not used */
		
	/* for compilers that warn about unused variable (temp) */
	if (temp) 
	{
		temp = (char*)helloString;
	}


	/*
	  First save the notification functions and print ID messages.
	 */
	if ((fnNotifyEvent == NULL) || (fnNotifyOther == NULL))
	{
		return(XSTATUS_ERROR);
	}
	fnHighNotifyEvent	= fnNotifyEvent;
	fnHighNotifyOther	= fnNotifyOther;
#ifdef RASP_STUB_ES_PES_INDEXING
	fnHighNotifyPayloadQueueEvent = fnNotifyPayloadQueueEvent;
#endif
	printVersionString();
	sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE, helloString);

	/*
	  Now get the RASP Low Level's capabilities, returning them to the caller if
	  he wants them.
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: RASPLDI_GetCapabilities().");
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: RASPLDI_GetCapabilities().");

	if ((xStatus = RASPLDI_GetCapabilities(&raspCaps)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: RASPLDI_GetCapabilities failed with status %u",
					 xStatus);
		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);
		return(XSTATUS_ERROR);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: RASPLDI_GetCapabilities tick rate %u",
					 raspCaps.event_timer_rate);
	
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
	raspCapabilities.get_timer_in_ticks					= XFALSE;
#ifndef RASP_STUB_ES_PES_INDEXING
	raspCapabilities.tp_payload_indexing				= XFALSE;
#else
	raspCapabilities.tp_payload_indexing				= XTRUE;
#endif

	
	if (pRaspCapabilities != NULL)
	{
		*pRaspCapabilities = raspCapabilities;
	}

#ifdef RASP_STUB_ES_PES_INDEXING
	/*
	Now get the RASP Low Level's capabilities, returning them to the caller if
	he wants them.
	*/
	sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE,
					"RaspHighInit: RaspLowStubGetTpPayloadCapabilities().");
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, RASP_NULL_HANDLE,
					"RaspHighInit: RaspLowStubGetTpPayloadCapabilities().");

	if ((xStatus = RaspLowStubGetTpPayloadCapabilities(&raspTpPayloadCapabilities)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
						"RaspHighInit: RaspLowStubGetTpPayloadCapabilities failed with status %u",
			xStatus);
		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);
		return(XSTATUS_ERROR);
	}

	if (pRaspPayloadQueueCapabilities != NULL)
	{
		*pRaspPayloadQueueCapabilities = raspTpPayloadCapabilities;
	}
#endif

	/*
	  Initialize the RASP Descriptors.
	 */
	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		pRaspDesc->descState = DESC_UNUSED;
	}
#ifdef RASP_INIT_PORTING_LAYER
	 if ((xStatus = NDS_OS_InitPortingLayer()) != NDS_OS_STATUS_OK)
	 {
		 sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE,
						  "NDS_OS_InitPortingLayer returned status %u.",
						   xStatus);
		 return(XSTATUS_ERROR);
	 }
#endif
	/*
	  Then start up the Task that will receive messages from higher layer
	  software and from the RASP Low Level Driver.  Use a semaphore to make sure
	  that it doesn't try to receive a message before the queue is created.
	 */
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_CreateSemaphore");
	if (NDS_OS_CreateSemaphore(&processCreationSem, 0) != NDS_OS_STATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_CreateSemaphore failed with status %u",
					 xStatus);
		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);
		return(XSTATUS_ERROR);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_CreateSemaphore");

	sendMsgHighLevel(RHI_EXTBEFORE_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_CreateProcess");
	if (NDS_OS_CreateProcess("raspHigh",
							 raspHighTask,
							 TASK_PRIORITY,
							 (unsigned long) taskStackSize,
							 (unsigned long) maxBufferedEvents,
							 sizeof(RASP_MSG),
                             &raspTaskProcessHandle) != NDS_OS_STATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_CreateProcess failed with status %u",
					 xStatus);
		xStatus = XSTATUS_ERROR;
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_CreateProcess");

	/*
	  If create process failed or release semaphore failed return an error
	*/
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_ReleaseSemaphore");
	if ((NDS_OS_ReleaseSemaphore(processCreationSem) != NDS_OS_STATUS_OK) || (xStatus == XSTATUS_ERROR))
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_ReleaseSemaphore failed with status %u",
					 xStatus);
		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);
		return(XSTATUS_ERROR);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE,
					 "RaspHighInit: NDS_OS_ReleaseSemaphore");

	(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_SUCCEED, 0, NULL);
	return(xStatus);
}

/*===========================================================================*/
XSTATUS RaspOpenDesc (XCONNECTION			connectionHandle,
					  RASP_HIGH_CONTEXT			raspHighConHandle)
{
	return(sendMessageToTask(connectionHandle, raspHighConHandle, RASP_OPEN_DESC_ID, NULL, NULL));
}

/*===========================================================================*/
XSTATUS RaspCloseDesc (RASP_HIGH_CONTEXT			raspHighConHandle)
{
	return(sendMessageToTask(XCON_NOT_KNOWN, raspHighConHandle, RASP_CLOSE_DESC_ID, NULL, NULL));
}

/*===========================================================================*/
XSTATUS RaspStart	(RASP_HIGH_CONTEXT				raspHighConHandle,
					 XULONG							eventMask,
           			 RASP_INDEXER_EVENT_TYPE		eventType,
					 RASP_TS_MODE					rspTsMode,
					 RASP_ENCODING_STREAM_TYPE		encType /* Needed only in rsph_cdi.c */)
{
	RASP_EVENT				raspEvent;

	/*
		In Rasp LDI we always expect only RASP_EVENT_TYPE and RASP_TS_MODE_MPEG2
	*/
	if (RASP_EVENT_TYPE != eventType)
	{
		sendMsgHighLevel(RHI_ERROR_MSG, 
						raspHighConHandle,
						"RaspStart: wrong eventType %d!",
						eventType);
	}
	if (RASP_TS_MODE_UNDEF == rspTsMode)
	{
		sendMsgHighLevel(RHI_ERROR_MSG, 
						raspHighConHandle,
						"RaspStart: rspTsMode undefined !");
	}

	raspEvent.event_descriptor	= eventMask;
	return(sendMessageToTask(XCON_NOT_KNOWN, raspHighConHandle, RASP_START_ID, &raspEvent, NULL));
}

/*===========================================================================*/
XSTATUS RaspStop	(RASP_HIGH_CONTEXT		raspHighConHandle)
{

	return(sendMessageToTask(XCON_NOT_KNOWN, raspHighConHandle, RASP_STOP_ID, NULL, NULL));
}

/*===========================================================================*/
XSTATUS RaspAddPidFilter	(RASP_HIGH_CONTEXT		raspHighConHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask,
							 RASP_INDEXER_EVENT_TYPE     eventType)
{
	RASP_EVENT				raspEvent;

	/*
		In Rasp LDI we always expect only RASP_EVENT_TYPE
	*/	
	if (RASP_EVENT_TYPE != eventType)

	{
		sendMsgHighLevel(RHI_ERROR_MSG, 
						raspHighConHandle,
						"RaspAddPidFilter: wrong eventType %d!",
						eventType);
	}

	raspEvent.pid				= esPid;
	raspEvent.event_descriptor	= eventMask;
	return(sendMessageToTask(XCON_NOT_KNOWN, raspHighConHandle, RASP_ADD_FILTER_ID, &raspEvent, NULL));
}

/*===========================================================================*/
XSTATUS RaspAddTpPayloadPidFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
									 XULONG						esPid,
									 XULONG						pesEventMask,
									 XULONG						esEventMask)
{
	XSTATUS				raspStatus;	
#ifdef RASP_STUB_ES_PES_INDEXING
	RASP_DESCRIPTOR		*pRaspDesc;
#endif

	UNUSED_ARGUMENT(esPid);
	UNUSED_ARGUMENT(pesEventMask);
	UNUSED_ARGUMENT(esEventMask);

#ifdef RASP_STUB_ES_PES_INDEXING
    /* in cunit not really configuring RASP, just simulates payload queue */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		pRaspDesc->bUsePayloadQueue	= XTRUE;
		raspStatus = XSTATUS_OK;
	}
#else
	sendMsgHighLevel(RHI_ERROR_MSG, 
					raspHighConHandle,
					"RaspAddTpPayloadPidFilter is not supported!!!");

	raspStatus = XSTATUS_ERROR;
#endif

	return raspStatus;
}

/*===========================================================================*/
XSTATUS RaspRemovePidFilter	(RASP_HIGH_CONTEXT		raspHighConHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask,
							 RASP_INDEXER_EVENT_TYPE    eventType)
{
	RASP_EVENT				raspEvent;

	/*
		In Rasp LDI we always expect only RASP_EVENT_TYPE
	*/	
	if (RASP_EVENT_TYPE != eventType)
	{
		sendMsgHighLevel(RHI_ERROR_MSG, 
						raspHighConHandle,
						"RaspRemovePidFilter: wrong eventType %d!",
						eventType);
	}

	raspEvent.pid				= esPid;
	raspEvent.event_descriptor	= eventMask;
	return(sendMessageToTask(XCON_NOT_KNOWN, raspHighConHandle, RASP_REMOVE_FILTER_ID, &raspEvent, NULL));
}

/*===========================================================================*/
XSTATUS RaspRemoveTpPayloadPidFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
										 XULONG						esPid,
										 XULONG					   	pesEventMask,
										 XULONG					   	esEventMask)
{
	XSTATUS	raspStatus;		

	UNUSED_ARGUMENT(esPid);
	UNUSED_ARGUMENT(pesEventMask);
	UNUSED_ARGUMENT(esEventMask);

#ifdef RASP_STUB_ES_PES_INDEXING
	raspStatus = XSTATUS_OK;
#else
	sendMsgHighLevel(RHI_ERROR_MSG, 
					raspHighConHandle,
					"RaspRemoveTpPayloadPidFilter is not supported!!!");

	raspStatus = XSTATUS_ERROR;
#endif

	return raspStatus;
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
* errorRecover -- RASP High Level Component task
*
* This function will be called in case of a FATAL error (i.e.: messages RHI_ABORT_DEVICE_FATAL_ERROR,
* RHI_ABORT_INTERNAL_FATAL_ERROR, RHI_ABORT_CANNOT_OPEN, RHI_ABORT_CANNOT_CLOSE will be sent).
* The function will close all the rasp descriptor associated with the rasp context.
*
* INPUTS
*		connectionHandle - raspHighConHandle
*
* OUTPUTS
*		XSTATUS_OK if recovered,
*		XSTATUS_ERROR if errors were encountered during recovery
*
******************************************************************************/

static XSTATUS errorRecover (RASP_HIGH_CONTEXT		raspHighConHandle)
{

	RASP_DESCRIPTOR *pRaspDesc;
	
	if ((pRaspDesc = getRaspDesc(raspHighConHandle))!= NULL)
	{
		pRaspDesc->descState = DESC_STOPPED;
	}
	return XSTATUS_OK;
}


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
static void raspHighTask	(void* dummy)
{
	int						osStatus;
	RASP_MSG				raspMsg;
	RASP_DESCRIPTOR		   *pRaspDesc;
	int						creationComplete;
	int						status;

	/* the line bellow intended to silence the compiler warning, otherwise dummy never used */ 
	UNUSED_ARGUMENT(dummy);

	/*
	  Wait for the process creation semaphore to be released, before starting.
	 */
	creationComplete = (NDS_OS_RequestSemaphore(processCreationSem) == NDS_OS_STATUS_OK);
	sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE,
					 "RASP High Level task starting ...");

	while (creationComplete)
	{
		/*
		  Get the next message, aborting the task on error.
		  Since this function may be called many times, we only print on error
		 */
		if ((osStatus = NDS_OS_Get_MessageEx(raspTaskProcessHandle, &raspMsg, sizeof(raspMsg))) != NDS_OS_STATUS_OK)
		{
			sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE,
							 "raspHighTask: NDS_OS_Get_MessageEx returned status %d!",
							 osStatus);
			break;
		}
		switch (raspMsg.msgId)
		{
		case RASP_OPEN_DESC_ID:
			allocRaspDesc(raspMsg.connectionHandle, raspMsg.raspHighConHandle);
			break;
		case RASP_CLOSE_DESC_ID:
			releaseRaspDesc(raspMsg.raspHighConHandle);
			break;
		case RASP_START_ID:
			if (raspStart(raspMsg.raspHighConHandle, raspMsg.raspEvent.event_descriptor) != XSTATUS_OK)
			{
				errorRecover(raspMsg.raspHighConHandle);
			}
			break;
		case RASP_STOP_ID:
			status = raspStop(raspMsg.raspHighConHandle);
			/*
			Send a notification that we're done, and reset the RASP.
			*/
			if (status == XSTATUS_OK)
			{
				(*fnHighNotifyOther) (raspMsg.raspHighConHandle, RHI_STOPPED_ID, 0, NULL);
			}
			else
			{
				(*fnHighNotifyOther) (raspMsg.raspHighConHandle, RHI_CANNOT_STOP, 0, NULL);
			}
			break;
		case RASP_ADD_FILTER_ID:
			raspAddFilter(raspMsg.raspHighConHandle, raspMsg.raspEvent.pid, raspMsg.raspEvent.event_descriptor);
			break;
        case RASP_REMOVE_FILTER_ID:
			raspRemoveFilter(raspMsg.raspHighConHandle, raspMsg.raspEvent.pid, raspMsg.raspEvent.event_descriptor);
			break;
		case RASP_EVENTS_ID:
			processEvent(raspMsg.connectionHandle, &raspMsg.raspEvent);
			break;
#ifdef RASP_STUB_ES_PES_INDEXING		
		case RASP_PAYLOAD_EVENTS_ID:
			processPayloadEvent(raspMsg.connectionHandle, &raspMsg.raspPayloadEvent);
			break;
#endif
		case RASP_LOG_OVERFLOW_ID:
			/*
			  Look for a Started RASP Descriptor with the specified XConnection.
			  If not found, skip this message.
			 */
			pRaspDesc = getRaspDescByXcon(raspMsg.connectionHandle);
			if (pRaspDesc == NULL)
			{
				sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, raspMsg.raspHighConHandle,
								 "raspHighTask: No Started RASP Descriptor for Overflowed context %#x!",
								 raspMsg.raspHighConHandle);
			}
			else
			{
				sendMsgHighLevel(RHI_OVERFLOW, pRaspDesc->raspHighConHandle,
								"raspHighTask: RASP Low Level reported overflow on context %#x!",
								pRaspDesc->raspHighConHandle);
			}
			break;
		case RASP_STATUS_ID:
			printStat(raspMsg.raspHighConHandle);
			break;
		default:
			sendMsgHighLevel(RHI_FATAL_MSG, raspMsg.raspHighConHandle,
							 "raspHighTask: invalid message id=%u; con=%#x, pid=%u, mask=%#x!",
							 raspMsg.msgId,
							 raspMsg.raspHighConHandle,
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
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE,
						 "raspHighTask: Aborting main loop!");
		NDS_OS_Time_Delay(0xFFFFFFFF);	/* this is 2^32-1, the max value of unsigned long (decimal: 4294967295) */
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
	  Since this function may be called many times, we only print on error
	 */

	while (NumEvents-- > 0)
	{
	
		if ((xStatus = sendMessageToTask(connectionHandle, RASP_NULL_HANDLE, RASP_EVENTS_ID, RaspEvent++, NULL)) != XSTATUS_OK)
		{
			sendMsgHighLevel(RHI_EAPIEXIT_MSG, RASP_NULL_HANDLE,
				 "RaspEventNotifyFunction xcon=%u status=%u",
				 connectionHandle,
				 xStatus);

			return(xStatus);
		}
		
	}

	return(XSTATUS_OK);
}

#ifdef RASP_STUB_ES_PES_INDEXING
/******************************************************************************
 *
* RaspPayloadEventNotifyFunction -- RASP Low Level Payload event notification
*
* This function is called, by the RASP Low Level STUB, to pass payload events to the
* RASP High Level Component.
*
* INPUTS
*		connectionHandle	XConnection
*		NumEvents			number of events being passed
*		RaspPayloadEvent	-> events being passed
*
* OUTPUTS
*		returns			XSTATUS -- details TBD
*
******************************************************************************/
static XSTATUS RaspPayloadEventNotifyFunction	(
										XCONNECTION				connectionHandle,
										XUSHORT					NumEvents,
										COMMON_RASP_PAYLOAD_EVENT	RaspPayloadEvent[])
{
	XSTATUS					xStatus;

	/*
	Send the events, one at a time, to the task.
	Since this function may be called many times, we only print on error
	*/

	while (NumEvents-- > 0)
	{

		if ((xStatus = sendMessageToTask(connectionHandle, RASP_NULL_HANDLE, RASP_PAYLOAD_EVENTS_ID, NULL, RaspPayloadEvent++)) != XSTATUS_OK)
		{
			sendMsgHighLevel(RHI_EAPIEXIT_MSG, RASP_NULL_HANDLE,
				"RaspPayloadEventNotifyFunction xcon=%u status=%u",
				connectionHandle,
				xStatus);

			return(xStatus);
		}

	}

	return(XSTATUS_OK);
}
#endif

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
	XSTATUS		xStatus;

	sendMsgHighLevel(RHI_EAPIENTER_MSG, RASP_NULL_HANDLE,
					 "RaspOverflowNotifyFunction xcon=%u",
					 connectionHandle);

	xStatus = sendMessageToTask(connectionHandle, 
								RASP_NULL_HANDLE, 
								RASP_LOG_OVERFLOW_ID, 
								NULL,
								NULL);

	sendMsgHighLevel(RHI_EAPIEXIT_MSG, RASP_NULL_HANDLE,
					 "RaspOverflowNotifyFunction xcon=%u status=%u",
					 connectionHandle,
					 xStatus);
	return(xStatus);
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
 *		raspHighConHandle   Rasp High context handle
 *
 * OUTPUTS
 *		returns				XSTATUS_OK if descriptor opened,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS allocRaspDesc	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT      raspHighConHandle)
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
		if( (pRaspDesc->descState == DESC_UNUSED) &&
			(pRaspDesc->raspHighConHandle == RASP_NULL_HANDLE)
		  )
		{
			pRaspDesc->connectionHandle		= connectionHandle;
			pRaspDesc->raspHighConHandle	= raspHighConHandle;
			pRaspDesc->descState			= DESC_UNSTARTED;
			pRaspDesc->eventsReceived		= 0;
			pRaspDesc->payloadsRequested	= 0;
			pRaspDesc->payloadsReceived		= 0;
			pRaspDesc->lastPacketNumber     = 0;
			pRaspDesc->lastTicks            = 0;
			XI64SetLong(&pRaspDesc->lastEventPacket, 0, 0);
#ifdef RASP_STUB_ES_PES_INDEXING			
			pRaspDesc->lastPayloadPacketNumber	= 0;
			XI64SetLong(&pRaspDesc->lastPayloadEventPacket, 0, 0);
			pRaspDesc->bUseHeaderQueue		= XFALSE;
			pRaspDesc->bUsePayloadQueue		= XFALSE;
#endif

			for (pPidFilter = &pRaspDesc->pidFilters[0];
				 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
				 pPidFilter++)
			{
				pPidFilter->pid = INVALID_PID;
			}
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
							 "allocRaspDesc: Allocated for context %#x xcon %u.",
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->connectionHandle);
			return(XSTATUS_OK);
		}
	}

	sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle,
							 "allocRaspDesc: Can't find a descriptor to allocate for XConnection %u Rasp con %#x.",
							 connectionHandle,
							 raspHighConHandle);

	/*
	  We can't find an unused RASP Descriptor, so return NULL to the caller.
	 */
	return(XSTATUS_ERROR);
}

/******************************************************************************
 *
 * releaseRaspDesc -- release a RASP Descriptor
 *
 *
 * INPUTS
 *		raspHighConHandle   Rasp High context handle
 *
 * OUTPUTS
 *		returns				XSTATUS_OK if descriptor opened,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS releaseRaspDesc	(RASP_HIGH_CONTEXT      raspHighConHandle)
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
		if(pRaspDesc->raspHighConHandle == raspHighConHandle)
		{
			for (pPidFilter = &pRaspDesc->pidFilters[0];
				 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
				 pPidFilter++)
			{
				if (pPidFilter->pid != INVALID_PID)
				{	
					sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle,
							 "releaseRaspDesc: filter with valid pid for context %#x !",
							 raspHighConHandle);

					pPidFilter->pid = INVALID_PID;
				}
			}
			
			pRaspDesc->raspHighConHandle	= RASP_NULL_HANDLE;
			pRaspDesc->descState			= DESC_UNUSED;

			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
							 "releaseRaspDesc: descriptor released for context %#x.",
							 raspHighConHandle);
			return(XSTATUS_OK);
		}
	}

	/*
	  We can't find a used Rasp descriptor for the specified context.
	 */
	return(XSTATUS_ERROR);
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
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS raspStart	(RASP_HIGH_CONTEXT		raspHighConHandle,
							 XULONG					eventMask)
{
	XSTATUS					xStatus;
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;
	RASP_ADDITIONAL_INFO_FOR_CALLBACK	extraInfo;

	/*
	  Get an RASP Descriptor for the XConnection.  If it's already started,
	  return an error.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		if (pRaspDesc->descState == DESC_STARTED)
		{
			sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, pRaspDesc->raspHighConHandle,
							 "raspStart: context %#x already started!",
							 pRaspDesc->raspHighConHandle);
			return(XSTATUS_ERROR);
		}
	}
	/*
	  If there's no RASP Descriptor for the XConnection, allocate one.
	 */
	else
	{		
		sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, raspHighConHandle,
						 "raspStart: a descriptor has to be already opened for context = %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
		
	}

	/*
	  We have an Unstarted Descriptor.  Reset the RASP and set the notification
	  functions.
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Reset(con=%#x).",
					 pRaspDesc->raspHighConHandle);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Reset(Xcon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_Reset(pRaspDesc->connectionHandle)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_Reset(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_Reset(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Reset");

	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_SetEventNotifyFunction(con=%#x).",
					 pRaspDesc->raspHighConHandle);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_SetEventNotifyFunction(Xcon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_SetEventNotifyFunction(pRaspDesc->connectionHandle,
												  RaspEventNotifyFunction)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_SetEventNotifyFunction(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_SetEventNotifyFunction(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_SetEventNotifyFunction");

#ifdef RASP_STUB_ES_PES_INDEXING
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
					"raspStart: RaspLowStubSetPayloadEventNotifyFunction(con=%#x).",
		pRaspDesc->raspHighConHandle);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
					"raspStart: RaspLowStubSetPayloadEventNotifyFunction(Xcon=%u).",
		pRaspDesc->connectionHandle);
	if ((xStatus = RaspLowStubSetPayloadEventNotifyFunction(pRaspDesc->connectionHandle,
														 RaspPayloadEventNotifyFunction)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
						"raspStart: RaspLowStubSetPayloadEventNotifyFunction(con=%#x, xcon=%u) returned status %u!",
			pRaspDesc->raspHighConHandle,
			pRaspDesc->connectionHandle,
			xStatus);
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle,
						"raspStart: RaspLowStubSetPayloadEventNotifyFunction(con=%#x, xcon=%u) returned status %u!",
			pRaspDesc->raspHighConHandle,
			pRaspDesc->connectionHandle,
			xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					"raspStart: RaspLowStubSetPayloadEventNotifyFunction");
#endif

	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_SetOverflowNotifyFunction(con=%#x).",
					 pRaspDesc->raspHighConHandle);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_SetOverflowNotifyFunction(xcon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_SetOverflowNotifyFunction(pRaspDesc->connectionHandle,
													 RaspOverflowNotifyFunction)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_SetOverflowNotifyFunction(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_SetOverflowNotifyFunction(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_SetOverflowNotifyFunction");

	/*
	  Configure the RASP to send us events every time that at least 1 is put
	  into the log, with the PID-independent events specified by the caller.
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Configure(con=%#x,tr=%u,ew=0,tw=0,msk=0x%08x)",
					 pRaspDesc->raspHighConHandle,
					 F_TRIGGER_BY_EVENT,
					 eventMask);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Configure(xcon=%u,tr=%u,ew=0,tw=0,msk=0x%08x)",
					 pRaspDesc->connectionHandle,
					 F_TRIGGER_BY_EVENT,
					 eventMask);
	if ((xStatus = RASPLDI_Configure(pRaspDesc->connectionHandle,
									 F_TRIGGER_BY_EVENT,
									 0, 0,
									 eventMask)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_Configure(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_Configure(con=%#x, xcon=%u, %u, 0, 0, %#x) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 F_TRIGGER_BY_EVENT,
						 eventMask,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Configure");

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
			if ((xStatus = setPidFilter(pRaspDesc, pPidFilter)) != XSTATUS_OK)
			{
				  sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle,
					  "raspFinishStart : Fail set PID filter on pid %d, mask, on con %#x, xcon=%u",
					  pPidFilter->pid,
					  pPidFilter->eventMask,
					  pRaspDesc->raspHighConHandle,
					  pRaspDesc->connectionHandle);
			}
		}
	}

	/*
	  Start the specified RASP!
	 */
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Start(con=%#x, xcon=%u).",
					 pRaspDesc->raspHighConHandle,
					 pRaspDesc->connectionHandle);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Start(xcon=%u).",
					 pRaspDesc->connectionHandle);
	if ((xStatus = RASPLDI_Start(pRaspDesc->connectionHandle)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_Start(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CHANGE, pRaspDesc->raspHighConHandle,
						 "raspStart: RASPLDI_Start(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					 "raspStart: RASPLDI_Start");

	/*
	  Finally, indicate that the RASP has been started, and return.
	 */
	pRaspDesc->descState = DESC_STARTED;

	extraInfo.bIsReorderingNeeded = XFALSE;

#ifdef RASP_STUB_ES_PES_INDEXING
	if (	(pRaspDesc->bUseHeaderQueue == XTRUE)
		&&	(pRaspDesc->bUsePayloadQueue == XTRUE)
		)
	{
		extraInfo.bIsReorderingNeeded = XTRUE;
	}
#endif

	/*
	  Send a notification that we're done, and reset the RASP.
	 */
	(*fnHighNotifyOther) (raspHighConHandle, RHI_STARTED_ID, 0, (void *)&extraInfo);

	return(XSTATUS_OK);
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
 *		returns				XSTATUS_OK if no errors encountered,
 *							otherwise failure status
 *
 ******************************************************************************/
static XSTATUS raspStop	(RASP_HIGH_CONTEXT		raspHighConHandle)
{
	XSTATUS					xStatus;
	XSTATUS					tempStatus;
	RASP_DESCRIPTOR		   *pRaspDesc;
		
	/*
	  Look for a RASP Descriptor with the specified context.  If none,
	  this is an error.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle,
						 "raspStop: No Descriptor for context %#x!",
						 raspHighConHandle);
		xStatus = XSTATUS_ERROR;
	}

	else
	{
		/*
		  We've got a RASP Descriptor with the specified context.  If it
		  isn't started, that's an error.
		 */
		if (pRaspDesc->descState != DESC_STARTED)
		{
			sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle,
							 "raspStop: context %u at state %#x!",
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState);
			xStatus = XSTATUS_ERROR;
		}

		else
		{
			xStatus = getLastEvent(pRaspDesc);
		}

		pRaspDesc->descState = DESC_STOPPED;
		
	}

	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle,
					 "raspStop: RASPLDI_Reset(con=%#x, xcon=%u).",
					 pRaspDesc->raspHighConHandle,
					 pRaspDesc->connectionHandle);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, raspHighConHandle,
					 "raspStop: RASPLDI_Reset(xcon=%u).",
					 pRaspDesc->connectionHandle);
	if ((tempStatus = RASPLDI_Reset(pRaspDesc->connectionHandle)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, raspHighConHandle,
						 "raspStop: RASPLDI_Reset(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 tempStatus);
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle,
						 "raspStop: RASPLDI_Reset(con=%#x, xcon=%u) returned status %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 tempStatus);
		xStatus = tempStatus;
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					 "raspStop: RASPLDI_Reset");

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
 *		returns			XSTATUS_OK if RASP started,
 *						failure status if not
 *
 ******************************************************************************/
static XSTATUS raspAddFilter	(RASP_HIGH_CONTEXT		raspHighConHandle,
								 XUSHORT				pid,
								 XULONG					eventMask)
{
	XSTATUS					xStatus;
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;
	XULONG					payloadMask;
	int						eventNum;

	/*
	  First look for an existing RASP Descriptor for the context.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		/*
		  Look for a previously defined filter for this PID.  If there is none,
		  look for an available slot.
		 */
		if ((pPidFilter = getPidFilter(pRaspDesc, pid)) == NULL)
		{
			if ((pPidFilter = getPidFilter(pRaspDesc, INVALID_PID)) == NULL)
			{
				sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, raspHighConHandle,
								 "raspAddFilter: No available filter for mask 0x%08x for pid %u!",
								 eventMask,
								 pid);
				return(XSTATUS_ERROR);
			}
		}
	}

	/*
	  If there's no existing RASP Descriptor for the context this is an error since 
	  raspOpenDesc has to be called before.
	 */
	else
	{
		sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, raspHighConHandle,
						 "raspAddFilter: a descriptor has to be already opened for context %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
	}

#ifdef RASP_STUB_ES_PES_INDEXING
	pRaspDesc->bUseHeaderQueue	= XTRUE;
#endif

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
	  Counting the total number of requested events.
	  An event that is added twice will be counted twice.
	 */
	getNumOfRaspEvents(eventMask, &eventNum);

	/*
	  Set the filter according to whether or not this is the first for the PID.
	 */
	if (pPidFilter->pid == INVALID_PID)
	{
		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
						 "raspAddFilter: PID %u (0x%06x,0x%06x)",
						 pid,
						 eventMask,
						 payloadMask);
		pPidFilter->pid			= pid;
		pPidFilter->eventMask	= eventMask;
		pPidFilter->payloadMask	= payloadMask;
		pPidFilter->eventCounter	= eventNum;
	}
	else
	{
		eventMask				|= pPidFilter->eventMask;
		payloadMask				|= pPidFilter->payloadMask;
		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
						 "raspAddFilter: PID %u (0x%06x,0x%06x) -> (0x%06x,0x%06x)",
						 pid,
						 pPidFilter->eventMask,
						 pPidFilter->payloadMask,
						 eventMask,
						 payloadMask);
		pPidFilter->eventMask	= eventMask;
		pPidFilter->payloadMask	= payloadMask;
		pPidFilter->eventCounter += eventNum;
	}

	/*
	  If this RASP already has been started, add this filter.
	 */
	if (pRaspDesc->descState == DESC_STARTED)
	{
		if ((xStatus = setPidFilter(pRaspDesc, pPidFilter)) != XSTATUS_OK)
		{
			return(xStatus);
		}
	}

	return(XSTATUS_OK);
}

/******************************************************************************
 *
 * raspRemoveFilter -- remove a filter PID for specified event(s)
 *
 * This function is called, by the RASP High Level task, to remove filtering of
 * a PID.
 *
 * 
 * INPUTS
 *		connectionHandle	XConnection
 *		pid					the PID to be filtered
 *		eventMask			bit mask of events to be removed from filtering
 *							
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if succeeded,
 *						failure status if not
 *
 ******************************************************************************/
static XSTATUS raspRemoveFilter	(RASP_HIGH_CONTEXT		raspHighConHandle,
								 XUSHORT				pid,
								 XULONG					eventMask)
{

	XSTATUS					xStatus;
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;
	int						eventNum;

	xStatus = XSTATUS_OK;

	/*
	  First check if there is an existing RASP Descriptor for the context.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle,
						 "raspRemoveFilter: No Descriptor for the context %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);

	}
	/*
	  Check if there is a filter for this PID
	 */
	if ((pPidFilter = getPidFilter(pRaspDesc, pid)) == NULL)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle,
						 "raspRemoveFilter: No filter for the PID %u!",
						 pid);
		return(XSTATUS_ERROR);
	}
	
	/*
	   Check that the event mask we want to remove from filtering is 
	   really set in this PID event list.
	   The RASP driver is NOT called in order to update the event mask.
	*/
	if(pPidFilter->eventMask & eventMask)
	{
		getNumOfRaspEvents(eventMask, &eventNum);
		if (pPidFilter->eventCounter - eventNum < 0)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle,
						 "raspRemoveFilter: Too many rasp events have been removed for the PID %u!",
						 pid);
			return(XSTATUS_ERROR);
		}

		pPidFilter->eventCounter -= eventNum;
		
		/* if the events counter is 0, deallocate this PID filter. */
		if(pPidFilter->eventCounter == 0)
		{
			pPidFilter->pid = INVALID_PID;
		}
	}
	else
	{
		sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle,
						 "raspRemoveFilter: This event mask isn't set in the filter for the PID %u!",
						 pid);
		return(XSTATUS_ERROR);

	}
	
	return(xStatus);


}

/******************************************************************************
 *
 * getLastEvent -- This function is called by raspRemoveFilter or raspStop to 
 *                get the last event before complete the close of a descritptor. 
 *
 * raspRemoveFilter will call to this function. In the case that the last 
 * raspRemoveFilter for the descriptor arrived before the raspStop or there 
 * isn't raspStop.
 * A case that there isn't raspStop but yet there is a need to that is, for 
 * example, that there is addStreamComponent (the Verifier begins a record )
 * and so meta_ver called to RaspAddPidFilter but the start record didn't arrive to 
 * the MDI (there were a problem and the record is cancelled) so there aren't 
 * stop record but there is remStreamComponent which calls to raspRemoveFilter, 
 * 
 * 
 * INPUTS
 *		pRaspDesc      -> to the descriptor we want to close.
 *							
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if succeeded,
 *						failure status if not
 *
 ******************************************************************************/
static XSTATUS getLastEvent	(RASP_DESCRIPTOR	   *pRaspDesc)
{

	XSTATUS					xStatus;
	COMMON_RASP_EVENT		dummyCommonRaspEvent;
#ifdef RASP_STUB_ES_PES_INDEXING
	COMMON_RASP_PAYLOAD_EVENT		dummyPayloadQueueEvent;
#endif
	META_PACKET_NUM			packetsSinceLast;
	RASP_EVENT				dummyRaspEvent;
	XBOOL                   lastEventFlag;


	/*
	  The RASP was started.  If no events were received for the
	  recording, that's an error.
	 */
	if (pRaspDesc->eventsReceived == 0)
	{
		sendMsgHighLevel(RHI_WARN_MSG, pRaspDesc->raspHighConHandle,
						 "getLastEvent: No events received on context %#x!",
						 pRaspDesc->raspHighConHandle);
		xStatus = XSTATUS_ERROR;
	}

	else
	{
		/*
		  Events were received for the recording.  Get the final Timer
		  and Packet Number, and send them as a final event.
		 */
		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
						 "getLastEvent: RASPLDI_GetTimerAndPacketNumber(con=%#x, xcon=%u).",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle);
		sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
						 "getLastEvent: RASPLDI_GetTimerAndPacketNumber(xcon=%u).",
						 pRaspDesc->connectionHandle);
		if ((xStatus = RASPLDI_GetTimerAndPacketNumber(pRaspDesc->connectionHandle,
													   &dummyRaspEvent.timer,
													   &dummyRaspEvent.packet_number)) != XSTATUS_OK)
		{
			sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
							 "getLastEvent: RASPLDI_GetTimerAndPacketNumber(con=%#x, xcon=%u) returned status %u!",
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->connectionHandle,
							 xStatus);
			sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle,
							 "getLastEvent: RASPLDI_GetTimerAndPacketNumber(con=%#x, xcon=%u) returned status %u!",
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->connectionHandle,
							 xStatus);
		}
		else
		{	
			sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
							 "getLastEvent: RASPLDI_GetTimerAndPacketNumber ticks=%u pkt=%u",
							 dummyRaspEvent.timer,
							 dummyRaspEvent.packet_number);

			dummyCommonRaspEvent.timer         = dummyRaspEvent.timer;
			dummyCommonRaspEvent.event_descriptor	   = 0;
			dummyCommonRaspEvent.PCR				   = 0;
			dummyCommonRaspEvent.pid				   = 0;
			
			XI64SetLong(&packetsSinceLast, 0, (dummyRaspEvent.packet_number - pRaspDesc->lastPacketNumber));
		    XI64Add(&pRaspDesc->lastEventPacket, &pRaspDesc->lastEventPacket, &packetsSinceLast);
			
			dummyCommonRaspEvent.packet_number = pRaspDesc->lastEventPacket;
			
			lastEventFlag                   = XTRUE;
#ifndef RASP_STUB_ES_PES_INDEXING
			(*fnHighNotifyEvent) (pRaspDesc->raspHighConHandle, &dummyCommonRaspEvent, NULL, 0, lastEventFlag);
#else
			if (pRaspDesc->bUseHeaderQueue == XTRUE)
			{
				/*	This is MPEG4 recording:
					The header queue is used - the last event notification should
					be on sent on header queue notification	*/
				(*fnHighNotifyEvent) (pRaspDesc->raspHighConHandle, &dummyCommonRaspEvent, NULL, 0, lastEventFlag);
			}
			else
			{
				/*	This is MPEG2 iframe Indexing recording:
					The header queue is NOT used - the last event notification
					should be on sent on payload queue notification	*/

			dummyPayloadQueueEvent.pesEventDescriptor	= 0;
			dummyPayloadQueueEvent.esEventDescriptor	= 0;
			dummyPayloadQueueEvent.pid					= 0;
			dummyPayloadQueueEvent.timer				= dummyRaspEvent.timer ;
			XI64SetLong(&dummyPayloadQueueEvent.pts, 0, 0);
			dummyPayloadQueueEvent.picType				= 0;

			XI64SetLong(&packetsSinceLast, 0, (dummyRaspEvent.packet_number - pRaspDesc->lastPayloadPacketNumber));
			XI64Add(&pRaspDesc->lastPayloadEventPacket, &pRaspDesc->lastPayloadEventPacket, &packetsSinceLast);

			dummyPayloadQueueEvent.packet_number = pRaspDesc->lastPayloadEventPacket;

				(*fnHighNotifyPayloadQueueEvent) (	pRaspDesc->raspHighConHandle,
													&dummyPayloadQueueEvent,
													lastEventFlag);
			}
#endif
		}
	}
	return(xStatus);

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
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS processEvent	(XCONNECTION	connectionHandle,
							 RASP_EVENT	   *pRaspEvent)
{
	XSTATUS						xStatus;
	RASP_DESCRIPTOR			   *pRaspDesc;
	RASP_PID_FILTER			   *pPidFilter;
	XUCHAR						packetPayload[TRANSPORT_PAYLOAD_LEN];
	unsigned int				payloadLength;
	META_PACKET_NUM				packetsSinceLast64;
	XULONG						packetsSinceLast;
	XULONG						ticksSinceLast;
	
	COMMON_RASP_EVENT           commonRaspEvent;

	XBOOL                       lastEventFlag;


	/*
	  Look for a Started RASP Descriptor with the specified context handle.
	  If not found, return an error.
	 */
	if (((pRaspDesc = getRaspDescByXcon(connectionHandle)) == NULL))
	{
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE,
						 "processEvent: No started descriptor for xCon %u!",
						 connectionHandle);
		return(XSTATUS_ERROR);
	}

	/*
	  If we haven't received an event since starting the RASP, this event should
	  have First Recorded Packet.  If not, just discard the event.
	 */
	if (pRaspDesc->eventsReceived == 0)
	{
		if (!(pRaspEvent->event_descriptor & COMMON_FIRST_RECORDED_PACKET))
		{
			sendMsgHighLevel(RHI_WARN_MSG, pRaspDesc->raspHighConHandle,
							 "processEvent(con=%#x): Discarding event before FIRST_RECORDED_PACKET!",
							 pRaspDesc->raspHighConHandle);
			return(XSTATUS_ERROR);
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
			sendMsgHighLevel(RHI_ABORT_DEVICE_ERROR, pRaspDesc->raspHighConHandle,
							 "processEvent(con=%#x): Additional event with FIRST_RECORDED_PACKET!",
							 pRaspDesc->raspHighConHandle);
			return(XSTATUS_ERROR);
		}

		/*
		  Compare the Event's packet number with that of the previous Event.
		  If the packets are out of order, return error.
		*/
		packetsSinceLast = pRaspEvent->packet_number - pRaspDesc->lastPacketNumber;

		/*
		  In case of out of order packet number, return error.
		*/
		if (packetsSinceLast > OUT_OF_ORDER_THRESHOLD)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle,
							 "processEvent(con=%#x) ignoring out of order packet: current 0x%08x last 0x%08x",
							 pRaspDesc->raspHighConHandle,
							 pRaspEvent->packet_number,
							 pRaspDesc->lastPacketNumber);
			return(XSTATUS_ERROR);
		}

		/*
		  If the ticks are out of order, return error.
		*/
		ticksSinceLast = pRaspEvent->timer - pRaspDesc->lastTicks;

		/*
		  In case of out of order ticks, aborting.
		*/
		if (ticksSinceLast > OUT_OF_ORDER_THRESHOLD)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle,
							 "processEvent(con=%#x) ignoring out of order time: current 0x%08x last 0x%08x",
							 pRaspDesc->raspHighConHandle,
							 pRaspEvent->timer,
							 pRaspDesc->lastTicks);
			return(XSTATUS_ERROR);
		}

		XI64SetLong(&packetsSinceLast64, 0, packetsSinceLast);
		XI64Add(&pRaspDesc->lastEventPacket, &pRaspDesc->lastEventPacket, &packetsSinceLast64);
	}

	pRaspDesc->lastPacketNumber = pRaspEvent->packet_number;
	pRaspDesc->lastTicks = pRaspEvent->timer;

	commonRaspEvent.packet_number	 = pRaspDesc->lastEventPacket;
	commonRaspEvent.event_descriptor = pRaspEvent->event_descriptor;
	commonRaspEvent.pid              = pRaspEvent->pid ;
	commonRaspEvent.timer			 = pRaspEvent->timer ;
	commonRaspEvent.PCR				 = pRaspEvent->PCR ;
	commonRaspEvent.event_type       = RASP_EVENT_TYPE;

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
			/* Since this function may be called many times, we only print on error */
			if ((xStatus = RASPLDI_GetTSPayload(pRaspDesc->connectionHandle,
									pRaspEvent->packet_number,
									packetPayload)) == XSTATUS_OK)
			{
				payloadLength = TRANSPORT_PAYLOAD_LEN;
				pRaspDesc->payloadsReceived++;
			}
			else
			{
				sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
							 "processEvent: RASPLDI_GetTSPayload(con=%#x, xcon=%u) returned status %u!",
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->connectionHandle,
							 xStatus);
			}
		}
	}

	/*
	  Update the event counter, send the event to the higher layer, and return
	  to the caller.
	 */
	pRaspDesc->eventsReceived++;
	
	lastEventFlag = XFALSE;
	
	(*fnHighNotifyEvent) (pRaspDesc->raspHighConHandle,
						  &commonRaspEvent,
						  (payloadLength) ? packetPayload : NULL,
						  payloadLength,
						  lastEventFlag);
	return(XSTATUS_OK);
}

#ifdef RASP_STUB_ES_PES_INDEXING
/******************************************************************************
 *
* processPayloadEvent -- process Payload Event received from RASP Low Level
*
* This function is called, by the RASP High Level task, to process a Payload Event
* that has been received from the RASP Low Level STUB.  After checking for
* error conditions and adjusting fields, it sends the Event to the higher layer
* software.
*
* INPUTS
*		connectionHandle		XConnection
*		pRaspPayloadEvent				-> payload event to be processed
*
* OUTPUTS
*		returns				XSTATUS_OK if RASP started,
*							failure status if not
*
******************************************************************************/
static XSTATUS processPayloadEvent	(XCONNECTION			connectionHandle,
									 COMMON_RASP_PAYLOAD_EVENT	*pRaspPayloadEvent)
{
	XSTATUS						xStatus;
	RASP_DESCRIPTOR			   *pRaspDesc;
	RASP_PID_FILTER			   *pPidFilter;
	XUCHAR						packetPayload[TRANSPORT_PAYLOAD_LEN];
	unsigned int				payloadLength;
	META_PACKET_NUM				packetsSinceLast64;
	XULONG						packetsSinceLast;
	XULONG						ticksSinceLast;
	COMMON_RASP_EVENT           commonRaspEvent;
	COMMON_RASP_PAYLOAD_EVENT		payloadQueueEvent;
	XBOOL                       lastEventFlag;
	XULONG						raspPayloadPktNum;
	long						tmpHigh;

	/*
	Look for a Started RASP Descriptor with the specified context handle.
	If not found, return an error.
	*/
	if (((pRaspDesc = getRaspDescByXcon(connectionHandle)) == NULL))
	{
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE,
						"processPayloadEvent: No started descriptor for xCon %u!",
						connectionHandle);
		return(XSTATUS_ERROR);
	}

	/*
		Sanity checks on FIRST_RASP_EVENT - for MPEG4 done as usual in ProcessEvent.
		If we haven't received an event since starting the RASP, this event should
		have First Recorded Packet.  If not, just discard the event.
	*/

	/*	No complex/additional check are done here - since we presume 
		that all events arrive from DB in the correct order */
	if (pRaspDesc->eventsReceived == 0)
	{
		/*	In MPEG2 iframe Indexing recording, ONLY payload queue is used
			and need to check FIRST_RECORDED_PACKET on pRaspPayloadEvent	*/
		if (	(pRaspDesc->bUsePayloadQueue == XTRUE)
			&&	(pRaspDesc->bUseHeaderQueue == XFALSE)
			)
		{
			/*	In this case need to check FIRST_RECORDED_PACKET on 
				pRaspPayloadEvent->pesEventDescriptor	*/
			if (!(pRaspPayloadEvent->pesEventDescriptor & COMMON_FIRST_RECORDED_PACKET))
			{
				sendMsgHighLevel(RHI_WARN_MSG, pRaspDesc->raspHighConHandle,
					"processPayloadEvent(con=%#x): Discarding event before FIRST_RECORDED_PACKET!",
					pRaspDesc->raspHighConHandle);
				return(XSTATUS_ERROR);
			}

			XI64SetLong(&pRaspDesc->lastPayloadEventPacket, 0, 0);
		}
	}
	/*
		If we have received other events since starting the RASP, this event
		should not have First Recorded Packet (in case it is MPEG2 iframeIndexing recording).  
		If it does, abort the recording.
	*/
	else
	{
		if (	(pRaspDesc->bUsePayloadQueue == XTRUE)
			&&	(pRaspDesc->bUseHeaderQueue == XFALSE)
			)
		{
			if (pRaspPayloadEvent->pesEventDescriptor & COMMON_FIRST_RECORDED_PACKET)
			{
				sendMsgHighLevel(RHI_ABORT_DEVICE_ERROR, pRaspDesc->raspHighConHandle,
					"processPayloadEvent(con=%#x): Additional event with FIRST_RECORDED_PACKET!",
					pRaspDesc->raspHighConHandle);
				return(XSTATUS_ERROR);
			}
		}

		/*
			Compare the Event's packet number with that of the previous Event.
			If the packets are out of order, return error.
		*/
		XI64GetLong(&pRaspPayloadEvent->packet_number, &tmpHigh, &raspPayloadPktNum);
		packetsSinceLast = raspPayloadPktNum - pRaspDesc->lastPayloadPacketNumber;

		/*
		In case of out of order packet number, return error.
		*/
		if (packetsSinceLast > OUT_OF_ORDER_THRESHOLD)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle,
				"processPayloadEvent(con=%#x) ignoring out of order packet: current 0x%08x last 0x%08x",
				pRaspDesc->raspHighConHandle,
				pRaspPayloadEvent->packet_number,
				pRaspDesc->lastPayloadPacketNumber);
			return(XSTATUS_ERROR);
		}

		/*
		If the ticks are out of order, return error.
		*/
		ticksSinceLast = pRaspPayloadEvent->timer - pRaspDesc->lastTicks;

		/*
		In case of out of order ticks, aborting.
		*/
		if (ticksSinceLast > OUT_OF_ORDER_THRESHOLD)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle,
				"processPayloadEvent(con=%#x) ignoring out of order time: current 0x%08x last 0x%08x",
				pRaspDesc->raspHighConHandle,
				pRaspPayloadEvent->timer,
				pRaspDesc->lastTicks);
			return(XSTATUS_ERROR);
		}

		XI64SetLong(&packetsSinceLast64, 0, packetsSinceLast);
		XI64Add(&pRaspDesc->lastPayloadEventPacket, &pRaspDesc->lastPayloadEventPacket, &packetsSinceLast64);
	}

	XI64GetLong(&pRaspPayloadEvent->packet_number, &tmpHigh, &raspPayloadPktNum);
	pRaspDesc->lastPayloadPacketNumber = raspPayloadPktNum;
	pRaspDesc->lastTicks = pRaspPayloadEvent->timer;

	payloadQueueEvent.esEventDescriptor		= pRaspPayloadEvent->esEventDescriptor;
	payloadQueueEvent.packet_number			= pRaspPayloadEvent->packet_number;
	payloadQueueEvent.pesEventDescriptor	= pRaspPayloadEvent->pesEventDescriptor;
	payloadQueueEvent.picType				= pRaspPayloadEvent->picType;
	payloadQueueEvent.pid					= pRaspPayloadEvent->pid;
	payloadQueueEvent.pts					= pRaspPayloadEvent->pts;
	payloadQueueEvent.timer					= pRaspPayloadEvent->timer;

	/*
		Update the event counter, send the event to the higher layer, and return
		to the caller.
	*/
	pRaspDesc->eventsReceived++;

	lastEventFlag = XFALSE;

	(*fnHighNotifyPayloadQueueEvent) (	pRaspDesc->raspHighConHandle,
										&payloadQueueEvent,
										lastEventFlag);


	return(XSTATUS_OK);
}
#endif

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
 *		returns				XSTATUS_OK if filter set successfully,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS setPidFilter	(const RASP_DESCRIPTOR	   *pRaspDesc,
							 const RASP_PID_FILTER	   *pPidFilter)
{
	XSTATUS					xStatus;
	XUCHAR					filterNum;

	filterNum = (XUCHAR) (pPidFilter - &pRaspDesc->pidFilters[0]);
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
					 "setPidFilter: RASPLDI_SetEventMask(con=%#x,f=%u,pid=%u): (0x%06x,0x%06x)",
					 pRaspDesc->raspHighConHandle,
					 filterNum,
					 pPidFilter->pid,
					 pPidFilter->eventMask,
					 pPidFilter->payloadMask);
	sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle,
					 "setPidFilter: RASPLDI_SetEventMask(xcon=%u,f=%u,pid=%u): (0x%06x,0x%06x)",
					 pRaspDesc->connectionHandle,
					 filterNum,
					 pPidFilter->pid,
					 pPidFilter->eventMask,
					 pPidFilter->payloadMask);
	if ((xStatus = RASPLDI_SetEventMask(pRaspDesc->connectionHandle,
										filterNum,
										pPidFilter->pid,
										pPidFilter->eventMask,
										pPidFilter->payloadMask)) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
						 "setPidFilter: RASPLDI_SetEventMask(con=%#x, xcon=%u) ret %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 xStatus);
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle,
						 "setPidFilter: RASPLDI_SetEventMask(con=%#x, xcon=%u,%u,%u,0x%06x,0x%06x) ret %u!",
						 pRaspDesc->raspHighConHandle,
						 pRaspDesc->connectionHandle,
						 filterNum,
						 pPidFilter->pid,
						 pPidFilter->eventMask,
						 pPidFilter->payloadMask,
						 xStatus);
		return(xStatus);
	}
	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
					 "setPidFilter: RASPLDI_SetEventMask");

	return(XSTATUS_OK);
}

/******************************************************************************
 *
 * getNumOfRaspEvents -- get the number of rasp events in the given event mask
 *
 * This function is called to get number of rasp events in the given event mask.
 * Payload is not taken into consideration.
 *
 * INPUTS
 *		eventMask			event mast
 *
 * OUTPUTS
 *		returns				XSTATUS_OK
 *		pNum				number of rasp events
 *
 ******************************************************************************/
static XSTATUS getNumOfRaspEvents	(const XULONG		 eventMask,
									 int				*pNum)
{
	XULONG	allEvents = (DVB_ONLY_RASP_EVENTS | DSS_ONLY_RASP_EVENTS | DVB_AND_DSS_RASP_EVENTS);
	XULONG	actualEvents;
	int		size;
	int		i;
	*pNum			= 0;
	actualEvents	= allEvents & eventMask;
	size			= sizeof(actualEvents)*8;

 	for(i=0; (i < size) && (actualEvents > 0); i++)
	{
		(*pNum) += (int)(actualEvents % 2);
		actualEvents = actualEvents >> 1;
	}
	return(XSTATUS_OK);
}

/******************************************************************************
 *
 * sendMessageToTask -- send a message to the task
 *
 * This function send a message, with caller-supplied parameters, to the task.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *      raspHighConHandle   Rasp High Context Handle
 *		msgId				message ID
 *		pRaspEvent			-> event to be sent in message,
 *							or NULL if not required for this ID
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/
static XSTATUS sendMessageToTask	(XCONNECTION			connectionHandle,
									 RASP_HIGH_CONTEXT		raspHighConHandle,
									 XUCHAR					msgId,
									 RASP_EVENT				*pRaspEvent,
									 COMMON_RASP_PAYLOAD_EVENT	*pRaspPayloadEvent)
{
	int						osStatus;
	RASP_MSG				raspMsg;

#ifndef RASP_STUB_ES_PES_INDEXING
	UNUSED_ARGUMENT(pRaspPayloadEvent);
#endif

	raspMsg.connectionHandle	= connectionHandle;
	raspMsg.raspHighConHandle   = raspHighConHandle;
	raspMsg.msgId				= msgId;
	if (pRaspEvent != NULL)
	{
		raspMsg.raspEvent		= *pRaspEvent;
	}
#ifdef RASP_STUB_ES_PES_INDEXING
	if (pRaspPayloadEvent != NULL)
	{
		raspMsg.raspPayloadEvent	= *pRaspPayloadEvent;
	}
#endif

	/* Since this function may be called many times, we only print on error */
	if ((osStatus = NDS_OS_Send_MessageEx(raspTaskProcessHandle, &raspMsg, sizeof(raspMsg))) != NDS_OS_STATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, raspHighConHandle,
						 "rsph_ldi sendMessageToTask: NDS_OS_Send_MessageEx returned status %d!",
						 osStatus);
		sendMsgHighLevel(RHI_ABORT_INTERNAL_ERROR, raspHighConHandle,
						 "rsph_ldi sendMessageToTask: NDS_OS_Send_MessageEx returned status %d!",
						 osStatus);
		return(XSTATUS_ERROR);
	}

	return(XSTATUS_OK);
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
 * getRaspDesc -- get RASP Descriptor according to the specified rasp con handle
 *
 * This function returns a pointer to the RASP Descriptor for a specified
 * Rasp Context Handle.
 *
 * INPUTS
 *		connectionHandle	raspHighConHandle
 *
 * OUTPUTS
 *		returns			-> RASP Descriptor,
 *						or NULL if not found
 *
 ******************************************************************************/
static RASP_DESCRIPTOR *getRaspDesc	(RASP_HIGH_CONTEXT		raspHighConHandle)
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
		if (pRaspDesc->raspHighConHandle == raspHighConHandle)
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
 * getRaspDescByXcon -- get RASP Descriptor according to the specified Xconnection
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
static RASP_DESCRIPTOR *getRaspDescByXcon (XCONNECTION		connectionHandle)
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
			(pRaspDesc->descState == DESC_STARTED))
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
 *		returns			XSTATUS_OK if message sent to High Level,
 *						failure status otherwise
 *
 ******************************************************************************/
static XSTATUS sendMsgHighLevel	(RHI_NOTIFY_ID			notifyId,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 const char			   *formatString, ...)
{
	XSTATUS					status;
	char					printBuffer[MAX_PRINT_BUFFER];
	va_list					list;

	status = XSTATUS_OK;

	va_start(list, formatString);

	if (vsprintf(printBuffer, formatString, list) < 0)
	{
		notifyId = RHI_ERROR_MSG;
		strcpy(printBuffer,"sendMsgHighLevel: vsprintf has been failed!!!");
		status = XSTATUS_ERROR;
	}

	va_end(list);

	(*fnHighNotifyOther) (raspHighConHandle, notifyId, printBuffer, NULL);
	return(status);
}

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
XSTATUS RaspHighStat	(RASP_HIGH_CONTEXT		raspHighConHandle,
						 int					fullStat)
{
	RASP_EVENT				raspEvent;

	raspEvent.event_descriptor = (XULONG) fullStat;
	return(sendMessageToTask(XCON_NOT_KNOWN, raspHighConHandle, RASP_STATUS_ID, &raspEvent, NULL));
}

/******************************************************************************
 *
 * printStat todo
 *
 * INPUTS
 *		raspHighConHandle
 *
 *
 * OUTPUTS
 *		returns			
 *
 ******************************************************************************/
static XSTATUS printStat	(XCONNECTION			raspHighConHandle)
{
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PID_FILTER		   *pPidFilter;

	printVersionString();
	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle, helloString);
	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle,
					 "rsph_ldi: %u units in RASP Driver, %u in RASP High.",
					 raspCapabilities.num_rasps,
					 MAX_RASP_UNITS);

	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		if (pRaspDesc->raspHighConHandle == raspHighConHandle)
		{
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
							 "          Con %#x (XCon %u) %s; %u events, %u/%u payloads.",
							 pRaspDesc->raspHighConHandle,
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
					sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
									 "          filter %u, PID %u (0x%08x,0x%08x)",
									 (pPidFilter - &pRaspDesc->pidFilters[0]),
									 pPidFilter->pid,
									 pPidFilter->eventMask,
									 pPidFilter->payloadMask);
				}
			}
		}
	}

	return(XSTATUS_OK);
}

/******************************************************************************
 *
 * printVersionString prints the version string till the limit of MAX_PRINT_BUFFER
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		none			
 *
 ******************************************************************************/
static void printVersionString (void)
{
	int		   size;
	char	   versionStr[MAX_PRINT_BUFFER];

	/* 
	  If the version string is too long we truncate it since sendMsgHighLevel
	  has maximal buffer of MAX_PRINT_BUFFER
	 */
	size = strlen(RASP_VersionString);
	if (size > (MAX_PRINT_BUFFER-1))
	{
		memcpy(versionStr, RASP_VersionString, MAX_PRINT_BUFFER-1);
		versionStr[MAX_PRINT_BUFFER-1] = '\0';
 		sendMsgHighLevel(RHI_WHAT_MSG, RASP_NULL_HANDLE, versionStr);
	}
	else
	{
		sendMsgHighLevel(RHI_WHAT_MSG, RASP_NULL_HANDLE, RASP_VersionString);
	}
}

