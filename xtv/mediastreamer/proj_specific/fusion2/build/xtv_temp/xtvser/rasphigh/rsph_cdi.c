/******************************************************************************
 *
 * rsph_cdi.c -- RASP High Level Component source file for CDI layer
 *
 * This file contains the RASP High Level Component, which provides an interface
 * between the (third-party) RASP Low Level Driver and higher layer software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 26-07-04 10:46 $
 *					 $Revision: 33 $
 *
 ******************************************************************************/



/*******************************************************************

  For the moment change MW_MAX_DEVICE_NAME_LEN by NDS_MAX_DEV_LENGTH

********************************************************************/


/*
  Define identification strings for the What utility, and for the Hello message.
*/

#define MODULE_NAME				"RASP High Level for CDI"
#define MODULE_NAME_NDSUK		"RaspHigh"
#define MODULE_VERSION			"XTV5.5.2.1"
/*
  Version labeling as per XT-P198A:
  3		-- major version number
  .nn	-- minor version number
  a		-- revision
*/
#define MODULE_VERSION_NDSUK	"5.02.01"
/*
  Same, but as per NDS-UK requirements.
*/

#define FILE_NAME				"rsph_cdi.c"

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
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

#ifndef STBS
#include <sys/ioctl.h>
#include <sys/poll.h>
#else
#include <stropts.h> /* ioctl */
#include <poll.h>
#endif

#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>


/* CDI include files */
#include "common.h"
#include "raspdemuxrasp.h"
#include "raspdemuxraspcontrol.h"
#include "raspdemuxraspindexer.h"

#include "rasp_com.h"
#include "porting.h"
#include "rasp_hil.h"
#include "rasp_mw.h"

/* TBD: Is this the proper way to treat DSS changes? */
#ifdef WITH_DSS
#include "dssdemuxcommon.h"
#include "dssdemuxrasp.h"
#else
#include "demuxcommon.h"
#endif


/*
  Define parameters for the task.  The priority must be coordinated with other
  clients of the Porting Layer; Aharon Rozenhauz currently is responsible.
*/
#define TASK_PRIORITY			NDS_OS_PRIORITY_10

#define MAX_RASP_UNITS			4
#define MAX_FILTERS_PER_RASP	16

#define RASP_MAX_READ_EVENTS	50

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
    RASP_INIT_ID,
    RASP_START_ID,
    RASP_STOP_ID,
    RASP_ADD_FILTER_ID,
    RASP_REMOVE_FILTER_ID,
    RASP_EVENTS_ID,
    RASP_LOG_OVERFLOW_ID,
    RASP_STATUS_ID,
    RASP_OWNERSHIP_SUCCESS_ID,
    RASP_OWNERSHIP_FAILURE_ID,
    RASP_INIT_FAILED_ID,
    RASP_INIT_SUCCEED_ID
} RASP_MSG_ID;

static char *DEVICE_TYPE[] =
{
    "REMUX",
    "RASP",
    "INDEXER"
};

/* define the several modes */
typedef enum
{
    UNDEF_MODE,
    RASP_EXCLUSIVE_MODE,
    INDEXER_EXCLUSIVE_MODE
} RASP_INDEXER_MODE;


static char *RASP_INDEXER_MODE_STR[] =
{
    "UNDEF_MODE",
    "RASP_EXCLUSIVE_MODE",
    "INDEXER_EXCLUSIVE_MODE"
};

static char *RASP_INDEXER_EVENT_TYPE_STR[] =
{
    "UNDEF_EVENT_TYPE",
    "RASP_EVENT_TYPE",
    "INDEXER_EVENT_TYPE"
};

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
    COMMON_RASP_EVENT	raspEvent;
    uint32_t            tsMode;
} RASP_MSG;

/*
  Define a descriptor containing the state of one of the RASP units in the STB.
*/
typedef enum
{
    DESC_CLOSED,
    DESC_OPENED,
    DESC_ATTACHED,
    DESC_CONFIGURED,
    DESC_RUNNING,
    DESC_STOPPED,
} RASP_DESC_STATE;

typedef struct 
{
    XULONG		tpid;
    XUSHORT		tpMaskID;
    XULONG     eventMask;
    XUSHORT		payloadMask;
    XBOOL		firstScrPolFilter;
} RASP_TPID_DESCRIPTOR;

typedef struct
{
    XCONNECTION				connectionHandle;
    int						deviceHandle;
    RASP_DESC_STATE			descState;
    RASP_TPID_DESCRIPTOR	pidFilters[MAX_FILTERS_PER_RASP];
    unsigned int			eventsReceived;
    unsigned int			payloadsRequested;
    unsigned int			payloadsReceived;
    XULONG                  independentPidEvents;
    char                    raspName[NDS_MAX_DEV_LENGTH];
    XULONG                  raspId;

    /* The mode of the Rasp will be according to the requested events from the MDI. */
    RASP_INDEXER_MODE       raspModeRequested; 
    uint32_t			    tsMode; 
} RASP_DESCRIPTOR;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static NDS_OS_MAIN_FUNCTION				raspHighTask;

static XSTATUS raspStart	(XCONNECTION			connectionHandle,
				 XULONG					eventMask,
				 RASP_INDEXER_EVENT_TYPE     eventType,
				 uint32_t                    tsMode);

static XSTATUS raspFinishStart	(XCONNECTION			connectionHandle);


static XSTATUS raspStop	(XCONNECTION			connectionHandle);

static XSTATUS raspAddFilter	(XCONNECTION			connectionHandle,
				 XUSHORT				pid,
				 XULONG					eventMask,
				 RASP_INDEXER_EVENT_TYPE     eventType);

static XSTATUS processRaspEvent	(XCONNECTION			connectionHandle,
				 COMMON_RASP_EVENT		*pRaspEvent,
				 DemuxRaspDataBlock     *pCdiRaspEvent);


static XSTATUS processIndexerEvent	(XCONNECTION			          connectionHandle,
					 COMMON_RASP_EVENT	              *pRaspEvent);


static XSTATUS convertPacketNumber(META_PACKET_NUM       *pPacketNum,
                                   uint8_t               cdiPacketNum[8]); 

static XSTATUS setPidFilter	(const RASP_DESCRIPTOR			*pRaspDesc,
				 const RASP_TPID_DESCRIPTOR		*pPidDesc);

static XSTATUS sendMessageToTask	(XCONNECTION			connectionHandle,
					 XUCHAR					msgId,
					 COMMON_RASP_EVENT	   *pRaspEvent,
					 uint32_t              *pTsMode);

static RASP_TPID_DESCRIPTOR *getPidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
						 XLONG				pid);

static RASP_DESCRIPTOR *getRaspDesc	(XCONNECTION			connectionHandle);

static RASP_DESCRIPTOR *allocRaspDesc	(XCONNECTION			connectionHandle);


static XSTATUS sendMsgHighLevel	(RHI_NOTIFY_ID			notifyId,
				 XCONNECTION			connectionHandle,
				 const char			   *formatString, ...);

static XSTATUS getDeviceOwnership (XCONNECTION           connectionHandle,
				   int                  device,
				   XULONG               deviceId);

static XSTATUS getDeviceInfo (XCONNECTION           connectionHandle,
			      int                   device,
			      XULONG                *pdeviceId,
			      char                  *pdeviceName);

static XSTATUS releaseDevice(XCONNECTION connectionHandle,
			     int                    device,
			     XULONG                 deviceId);


static XSTATUS printStat	(XCONNECTION			connectionHandle,
				 XULONG					fullStat);

static int METADATA_Pipe(_out_ int fds[]);


/******************** MODULE-LEVEL DATA ***************************************/

static unsigned long			raspTaskProcessHandle;
static void					   *processCreationSem;

static RHI_FN_NOTIFY_EVENT		fnHighNotifyEvent;
static RHI_FN_NOTIFY_OTHER		fnHighNotifyOther;

static COMMON_RASP_CAPS      	raspCapabilities;

static RASP_DESCRIPTOR			raspDescriptors[MAX_RASP_UNITS];

static int						pipeHandles[2]; /* an array to store the file descriptors of the pipe. */
static int                     *pPipeReadHandle;
static int                     *pPipeWriteHandle;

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

    DemuxRaspCaps          cdiRaspCaps;
    int                    raspHandle;
    int                    controlHandle;

    uint32_t               control_mode;
    uint32_t               tsMode;

    /*
      First save the notification functions and print ID messages.
    */
    if ((fnNotifyEvent == NULL) || (fnNotifyOther == NULL))
    {
	/*
	  Send a notification to the MDI that the init process failed.
	*/
	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);
		
	return(X_ERROR);
    }
    fnHighNotifyEvent	= fnNotifyEvent;
    fnHighNotifyOther	= fnNotifyOther;
    sendMsgHighLevel(RHI_WHAT_MSG, 0, whatString);
    sendMsgHighLevel(RHI_DEBUG_MSG, 0, helloString);

#ifndef NO_RASP_DEVICE

    /*
      Now get the RASP Low Level's capabilities, returning them to the caller if
      he wants them.
      For that, get the capabilities of a default rasp (demux0/rasp0) with the assumption
      that its capabilities are the same for all the rasp devices.
    */
    if((controlHandle = open("/dev/nds/demux0/rasp0/control", O_RDWR)) == -1)
    {

	sendMsgHighLevel(RHI_ABORT_CONNECTION, 0,
			 "RaspHighInit:  failed open the control device\n");

	/*
	  Send a notification to the MDI that the init process failed.
	*/
	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);

	return(X_ERROR);
    }

    control_mode = DEMUX_RASP_MODE_RASP_EXCLUSIVE;
    ioctl(controlHandle, DEMUX_RASP_CONTROL_SET_MODE, &control_mode );

    tsMode = DEMUX_TS_MODE_MPEG;
    ioctl(controlHandle, DEMUX_SET_TS_MODE, &tsMode );

    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
		     "RaspHighInit: GetCapabilities.");

    if((raspHandle = open("/dev/nds/demux0/rasp0/rasp",  O_RDWR)) == -1)
    {
	if(errno == ENODEV)
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, 0,
			     "RaspHighInit:failed open \"/dev/nds/demux0/rasp0/rasp\" , the instance doesn't exist : returned status %d\n", raspHandle);
	}
	else
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, 0,
			     "RaspHighInit:  failed open \"/dev/nds/demux0/rasp0/rasp\" , returned status =  %d\n", raspHandle);
	}

	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);

	return(X_ERROR);
    }

    /* Now that the Rasp Indexer is open, we can close the Control */
    if(close(controlHandle) == -1)
    {
	sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
			 "RaspHighInit: Failed to close the control device !");

	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);

	return(X_ERROR);

    }


    /* get caps */
    if ((ioctl (raspHandle, DEMUX_RASP_GET_CAPS, &cdiRaspCaps)) == -1)
    {
    	sendMsgHighLevel(RHI_ERROR_MSG, 0,
			 "RaspHighInit: ioctl failed getting capabilities.");
    	
	/* don't return without closing the device. */
	xStatus = X_ERROR;
    }

    /* close this rasp 
       return an error if close failed or if get capabilities (above) failed.	
    */
    if((close(raspHandle) == -1) || (xStatus == X_ERROR))
    {
	if(xStatus != X_ERROR)
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, 0,
			     "RaspHighInit: close(0x%x)failed!\n", raspHandle);
	}

	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);

	return(X_ERROR);
    }

    /* set static parameter */
    raspCapabilities.supported_events = cdiRaspCaps.raspEvents;
    raspCapabilities.event_timer_rate =  cdiRaspCaps.clockRate;
	
    raspCapabilities.max_event_num_in_fifo = cdiRaspCaps.numRaspDataBlocks;
    raspCapabilities.num_of_payload_buffers = cdiRaspCaps.numTPs;
	
    raspCapabilities.number_of_filters = cdiRaspCaps.numTPMasks;
    raspCapabilities.event_generation_every_slot_time =  cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_EVERY_SLOT_TIME;
	
    raspCapabilities.PCR_stamp = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_STREAM_CLOCK_STAMP;
    raspCapabilities.local_clock_stamp = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_LOCAL_CLOCK_STAMP;
	
    raspCapabilities.trigger_by_event = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_TRIGGER_BY_RASP_DATA;
    raspCapabilities.trigger_by_time = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_TRIGGER_BY_TIME;
	
    if (pRaspCapabilities != NULL)
    {
	*pRaspCapabilities = raspCapabilities;
    }
#else
    raspCapabilities.supported_events = 0x300FF0F;
    raspCapabilities.event_timer_rate =  100;
	
    raspCapabilities.max_event_num_in_fifo = 200;
    raspCapabilities.num_of_payload_buffers = 70;
	
    raspCapabilities.number_of_filters = 15;
    raspCapabilities.event_generation_every_slot_time =  XTRUE;
	
    raspCapabilities.PCR_stamp = 2;
    raspCapabilities.local_clock_stamp = 4;
	
    raspCapabilities.trigger_by_event = 8;
    raspCapabilities.trigger_by_time = 15;
	
    if (pRaspCapabilities != NULL)
    {
	*pRaspCapabilities = raspCapabilities;
    }

#endif

    /*
      Initialize the RASP Descriptors.
    */
    for (pRaspDesc = &raspDescriptors[0];
	 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
	 pRaspDesc++)
    {
	pRaspDesc->descState = DESC_CLOSED;
    }
	
    /*
      create a pipe to communicate with the internal task
    */

    if(METADATA_Pipe(pipeHandles) == -1)
    {
	sendMsgHighLevel(RHI_ERROR_MSG, 0,
			 "RaspHighInit:failed creating the internal communication pipe");
		
	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);
		
	return(X_ERROR);
    }

    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
		     "RaspHighInit: pipe created!\n");
    
    pPipeReadHandle  = &pipeHandles[0];
    pPipeWriteHandle = &pipeHandles[1];

    /*
      Then start up the Task that will receive messages from higher layer
      software and from the RASP Low Level Driver.  Use a semaphore to make sure
      that it doesn't try to receive a message before the queue is created.
    */
    if (NDS_OS_CreateSemaphore(&processCreationSem, 0) != NDS_OS_STATUS_OK)
    {
	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);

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
	(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);

	return(X_ERROR);
    }


    return(sendMessageToTask(0, RASP_INIT_ID, NULL,NULL));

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
			 RASP_TS_MODE                rspTsMode)
{
    COMMON_RASP_EVENT				raspEvent;
    uint32_t			            tsMode; 	
	
    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
		     "RaspStart: send start message to the task\n");

    raspEvent.event_descriptor	= eventMask;
    raspEvent.event_type = eventType;

    if(rspTsMode == RASP_TS_MODE_MPEG2)
    {
	tsMode = DEMUX_TS_MODE_MPEG;
    }
/* TBD: Is this the proper way to treat DSS changes? */
#ifdef WITH_DSS
    else
    {
	tsMode = DEMUX_TS_MODE_DSS;
    }
#endif

    return(sendMessageToTask(connectionHandle, RASP_START_ID, &raspEvent, &tsMode));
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
	
    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
		     "RaspStop: send stop message to the task\n");

    return(sendMessageToTask(connectionHandle, RASP_STOP_ID, NULL, NULL));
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
 *      eventType           the type of the requested event(s): rasp or indexer event 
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
    COMMON_RASP_EVENT				raspEvent;
	
    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
		     "RaspAddPidFilter: send AddPidFilter message to the task\n");

    raspEvent.pid				= esPid;
    raspEvent.event_descriptor	= eventMask;

    raspEvent.event_type = eventType;
    return(sendMessageToTask(connectionHandle, RASP_ADD_FILTER_ID, &raspEvent, NULL));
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

/******************************************************************************
 *
 * MwRaspReqOwnership -- 
 *
 * This function is called by the porting layer to inform the RASP high level
 * that it got or not ownership of the requested device.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		requestFlag			1 if it's OK , 0 if not.
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

XSTATUS MwRaspReqOwnership (XCONNECTION			connectionHandle,
			    int					device,
			    XULONG              allocatedDeviceId)

{
	
    RASP_DESCRIPTOR		     *pRaspDesc;

    if (allocatedDeviceId == -1)
    {
	return(sendMessageToTask(connectionHandle, RASP_OWNERSHIP_FAILURE_ID, NULL, NULL));
    }

    else if(device != DEVICE_DEMUX_RASP)
    {
	sendMsgHighLevel(RHI_ERROR_MSG, 0, "MwRaspReqOwnership : non desired device ownership. ");
	return(sendMessageToTask(connectionHandle, RASP_OWNERSHIP_FAILURE_ID, NULL, NULL));
    }

    else
    {
	if ((pRaspDesc = getRaspDesc(connectionHandle)) != NULL)
	{
	    if(pRaspDesc->raspId != allocatedDeviceId)
	    {
		sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
				 "MwRaspReqOwnership: rasp id conflict (XCon %u) !",
				 pRaspDesc->connectionHandle);

		return(X_ERROR);
	    }
	    return(sendMessageToTask(connectionHandle, RASP_OWNERSHIP_SUCCESS_ID, NULL, NULL));
	}
	else
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			     "MwRaspReqOwnership: Can't get the RASP Descriptor for XConnection %u!",
			     connectionHandle);

	    return(X_ERROR);

	}				
    }
}



/******************************************************************************
 *
 * MwRaspPrint -- 
 *
 * This function is called by the porting layer to use the function of 
 * the RASP high level for debug printing.
 *
 * INPUTS
 *      notifyId            notification ID, indicating the severity level
 *		connectionHandle	XConnection
 *		formatString		standard C formatting string
 *		...					arguments to be formatted
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/

XSTATUS MwRaspPrint(RHI_NOTIFY_ID               notifyId,
		    XCONNECTION                 connectionHandle,
		    const char			        *formatString, ...)
{
	
    char					printBuffer[200];
    va_list					list;

    va_start(list, formatString);
    if (vsprintf(printBuffer, formatString, list) < 0)
    {
	return(X_ERROR);
    }
	
    sendMsgHighLevel(notifyId, connectionHandle,printBuffer);

    return(X_OK);

}

/******************************************************************************
 *
 * MwRaspNotify -- 
 *
 * This function is called by one of the wrapper to the device manager if 
 * something occured. For the moment the only use is to notify if the init 
 * process succeed or not.
 *
 * INPUTS
 *    	connectionHandle	XConnection
 *		msg                 the notification 
 *
 * OUTPUTS
 *		returns			X_OK if message sent,
 *						failure status if not
 *
 ******************************************************************************/
XSTATUS MwRaspNotify(XCONNECTION			connectionHandle,
		     MW_NOTIFY_MSG			msg)
{
    XSTATUS xStatus = X_OK;           

    switch(msg)
    {
	case INIT_FAILED:
	{
	    return(sendMessageToTask(connectionHandle, RASP_INIT_FAILED_ID, NULL, NULL));

	    break;
	}
	case INIT_SUCCEED:
	{
	    return(sendMessageToTask(connectionHandle, RASP_INIT_SUCCEED_ID, NULL, NULL));

	    break;
	}
	default:
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, 0, "MwRaspNotify : unknown message. ");
	    xStatus = X_ERROR; 
	}
    }

    return(xStatus);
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

static void raspHighTask	(void		   *dummy)
{

    int						creationComplete;
    int                     raspUnits;
    int                     pollListLength;
    int                     continueReading;
    int                     i;
    int                     number_of_bytes_read;

    RASP_MSG				raspMsg;

    COMMON_RASP_EVENT       raspEventStruct;
    DemuxRaspDataBlock      cdiRaspEvent[RASP_MAX_READ_EVENTS];
    DemuxRaspDataBlock		*pCdiRaspEvent;
    DemuxRaspRead           cdiRaspRead;

    DemuxRaspIndexerDataBlock  cdiIndexerEvent;
    DemuxRaspIndexerRead       cdiIndexerRead;
    RASP_TPID_DESCRIPTOR   *pPidFilter;
    int						raspEventsProcessed;


    /*
      we need to do poll() on the messages from the rasp devices which are running
      and on our internal messages.
      The maximum number of rasp devices opened is MAX_RASP_UNITS. 
    */
    struct pollfd           pollList[MAX_RASP_UNITS + 1];
    /*
      pollUnitRaspID will save the order of the rasp units in the poll list
    */
    int                     pollUnitRaspID[MAX_RASP_UNITS];

    /*
      define the variable which will get rasp event(s).
      if we don't get rasp event its value is 0.
    */
    int                     raspEvent;  
	
    /*
      Wait for the process creation semaphore to be released, before starting.
    */
    creationComplete = (NDS_OS_RequestSemaphore(processCreationSem) == NDS_OS_STATUS_OK);

    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
		     "RASP High Level task starting ...");

    while (creationComplete)
    {
		
	/*
	  add running rasps handles to pollList	
	*/

	pollListLength = 0;

	for(raspUnits = 0; raspUnits<MAX_RASP_UNITS; raspUnits++)
	{
	    if(raspDescriptors[raspUnits].descState == DESC_RUNNING)
	    {
		pollList[pollListLength].fd = raspDescriptors[raspUnits].deviceHandle;
				
		pollList[pollListLength].events = POLLPRI;
				
		pollUnitRaspID[pollListLength] = raspUnits;
				
		pollListLength++;
	    }
	}

	/*
	  add internal pipe handle to pollList 
	*/
	
	pollList[pollListLength].fd = *pPipeReadHandle;
	pollList[pollListLength].events = POLLIN;
	pollListLength++;
		
	sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
			 "raspHighTask: device handles in the poll list: \n");
			
	for(i = 0; i < pollListLength-1 ; i++)
	{
	    sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
			     "raspHighTask: the device handle no %d in the poll list is :%d \n", i, pollList[i].fd);
	}
		
	sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
			 "raspHighTask: the internal pipe handle in the poll list is :%d \n",pollList[pollListLength-1].fd);

	/*
	  wait for an event.
	  if poll failed exit from the while
	*/

	sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
			 "RASP High Level task wait for message ...");
	
	if(poll(pollList,pollListLength,-1) == -1)
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, 0,
			     "RaspHighTask : poll function failed. ");

	    continue;
			
	}
		
	sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
			 "RASP High Level task got a message: the poll wakes up.");
	/*
	  check out if a rasp event arrived from one of the rasp devices	
	*/
	for(i = 0; i < pollListLength-1 ; i++)
	{
	    /*
	      If a rasp event arrived :
	    */
	    if (pollList[i].revents == POLLPRI)
	    {
		/* get rasp event */
		raspEvent = 0;
		if (ioctl (pollList[i].fd, DEMUX_RASP_GET_EVENTS, &raspEvent) == -1)
		{
		    sendMsgHighLevel(RHI_ERROR_MSG, 0,
				     "RaspHighTask : get Rasp events failed for device Handle fd = 0x%x. ",pollList[i].fd);
					
		}
		else
		{
		    sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
				     "RaspHighTask : get Rasp events fd = 0x%x for events %x",pollList[i].fd, raspEvent);
		}
				
		if (raspEvent & DEMUX_RASP_EVENT_OVERFLOW)
		{
					
		    raspUnits = pollUnitRaspID[i];
					
					
		    sendMsgHighLevel(RHI_ABORT_CONNECTION, raspDescriptors[raspUnits].connectionHandle,
				     "raspHighTask: RASP Low Level reported overflow on XConnection %u!",
				     raspDescriptors[raspUnits].connectionHandle);
										
		}
				
		/* If there is at least one event from the rasp */
		if (raspEvent & DEMUX_RASP_EVENT_THRESHOLD_REACHED)
		{
		    raspUnits = pollUnitRaspID[i];
		    if(raspDescriptors[raspUnits].raspModeRequested == RASP_EXCLUSIVE_MODE)
		    {
			/* read all events from rasp */
			{
			    /* read 1 event at a time */
			    cdiRaspRead.numDataBlocksToRead = RASP_MAX_READ_EVENTS;
			    cdiRaspRead.dataBlocks = &cdiRaspEvent;
							
			    if (ioctl (pollList[i].fd, DEMUX_RASP_READ, &cdiRaspRead) == -1)
			    {
				sendMsgHighLevel(RHI_ERROR_MSG, 0,
						 "RaspHighTask : read Rasp event failed for device Handle fd = 0x%x. ",pollList[i].fd);
								
				cdiRaspRead.numDataBlocksReturned = 0;
			    }

			    raspEventsProcessed = 0;
			    while (raspEventsProcessed < cdiRaspRead.numDataBlocksReturned)
			    {
				pCdiRaspEvent = &cdiRaspEvent[raspEventsProcessed];

				/* prepare the rasp event structure for the call back function */

				raspEventStruct.event_descriptor = pCdiRaspEvent->eventDescriptor;
				raspEventStruct.pid              = pCdiRaspEvent->tpid;
				raspEventStruct.timer            = pCdiRaspEvent->timer;
				raspEventStruct.PCR              = pCdiRaspEvent->streamClock;			
				raspEventStruct.event_type       = RASP_EVENT_TYPE;


				/* filter out first scr pol for *each* pid */
				if ((pCdiRaspEvent->tpid != INVALID_TPID) && 
				    (((pCdiRaspEvent->eventDescriptor) & 
				      (DEMUX_RASP_TPID_CHANGE_ES_TO_NOT_SCRAMBLED | 
				       DEMUX_RASP_TPID_CHANGE_ES_TO_EVEN_SCRAMBLED | 
				       DEMUX_RASP_TPID_CHANGE_ES_TO_ODD_SCRAMBLED)) != 0))
				{
				    pPidFilter = getPidFilter(&raspDescriptors[raspUnits], pCdiRaspEvent->tpid);

				    if (pPidFilter == NULL)
				    {
					sendMsgHighLevel(RHI_ERROR_MSG, 0,
							 "RaspHighTask : failed to find pid Filter raspUnits=%d tpid=%d. ",raspUnits, pCdiRaspEvent->tpid);
				    }
				    else
				    {
					if (pPidFilter->firstScrPolFilter == XFALSE)
					{

					    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
							     "RASP High Level task: filter scl pol event=%d on tpid=%d", pCdiRaspEvent->eventDescriptor, pCdiRaspEvent->tpid);

					    pCdiRaspEvent->eventDescriptor = pCdiRaspEvent->eventDescriptor & 
						~(DEMUX_RASP_TPID_CHANGE_ES_TO_NOT_SCRAMBLED | 
						  DEMUX_RASP_TPID_CHANGE_ES_TO_EVEN_SCRAMBLED | 
						  DEMUX_RASP_TPID_CHANGE_ES_TO_ODD_SCRAMBLED);

					    pPidFilter->firstScrPolFilter = XTRUE;

					    /* even if no other events left in bitmask, report it anyway for indexing purposes */
					}
				    }
				}

				/* prepare the rasp event structure for the call back function */
								
				raspEventStruct.event_descriptor = pCdiRaspEvent->eventDescriptor;
				raspEventStruct.pid              = pCdiRaspEvent->tpid;
				raspEventStruct.timer            = pCdiRaspEvent->timer;
				raspEventStruct.PCR              = pCdiRaspEvent->streamClock;						
								
				if(raspEventStruct.event_descriptor & COMMON_F_RASP_EV_TIME_CODE)
				{
				    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
						     "raspHighTask: the CDI TC Packet : pid %d event(s) %x pktNum %x %x %x %x %x %x %x %x",
						     pCdiRaspEvent->tpid,
						     pCdiRaspEvent->eventDescriptor,
						     pCdiRaspEvent->packetNumber[0],
						     pCdiRaspEvent->packetNumber[1],
						     pCdiRaspEvent->packetNumber[2],
						     pCdiRaspEvent->packetNumber[3],
						     pCdiRaspEvent->packetNumber[4],
						     pCdiRaspEvent->packetNumber[5],
						     pCdiRaspEvent->packetNumber[6],
						     pCdiRaspEvent->packetNumber[7]);
				}	

				convertPacketNumber(&(raspEventStruct.packet_number),pCdiRaspEvent->packetNumber);	

				processRaspEvent(raspDescriptors[raspUnits].connectionHandle, &raspEventStruct,pCdiRaspEvent);
								
				raspEventsProcessed++;
			    }
			}
		    }/* end of if */
		    else /* Indexer mode */
		    {
			/* read all events from rasp */
			continueReading = 1;

			while (continueReading)
			{
			    /* read 1 event at a time */
			    cdiIndexerRead.numDataBlocksToRead = 1;
			    cdiIndexerRead.dataBlocks = &cdiIndexerEvent;

			    if (ioctl (pollList[i].fd, DEMUX_RASP_INDEXER_READ, &cdiIndexerRead) == -1)
			    {
				sendMsgHighLevel(RHI_ERROR_MSG, 0,
						 "RaspHighTask : read Indexer event failed for device Handle fd = 0x%x. ",pollList[i].fd);

				cdiIndexerRead.numDataBlocksReturned = 0;
			    }
			    if ( cdiIndexerRead.numDataBlocksReturned > 0)
			    {
				/* prepare the rasp event structure for the call back function */
				raspEventStruct.event_descriptor = cdiIndexerEvent.eventDescriptor;
				raspEventStruct.pid              = cdiIndexerEvent.tpid;
				raspEventStruct.timer            = cdiIndexerEvent.timer;
				raspEventStruct.PCR				 = 0;
				raspEventStruct.event_type			 = INDEXER_EVENT_TYPE;

				convertPacketNumber(&(raspEventStruct.packet_number),cdiIndexerEvent.packetNumber);	

				processIndexerEvent(raspDescriptors[raspUnits].connectionHandle, &raspEventStruct);							
			    }
			    else
			    {
				continueReading = 0;
			    }
			}/* end of while */ 
		    } /* end of else*/
		}/* end of if */ 
	    }/* end of if */ 
	}/*end of for*/
		
	/* If there is a message in the internal pipe .
	   Read it!
	*/
	if (pollList[pollListLength-1].revents == POLLIN)
	{
	    /* read file to reset */
	    number_of_bytes_read = read(*pPipeReadHandle, &raspMsg, sizeof(raspMsg));
	    if(number_of_bytes_read != sizeof(raspMsg))
	    {
		sendMsgHighLevel(RHI_ERROR_MSG, 0,
				 "RaspHighTask : failed read internal event from the internal pipe. %u read / %u requested",
				 number_of_bytes_read,
				 sizeof(raspMsg));
	    }

	    switch (raspMsg.msgId)
	    {

		case RASP_INIT_ID:

		    if (RaspMwInit() != X_OK)
		    {
			/*
			  Send a notification to the MDI that the init process failed.
			*/
			(*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);
		    }
		    break;

		case RASP_START_ID:
		    raspStart(raspMsg.connectionHandle, raspMsg.raspEvent.event_descriptor, raspMsg.raspEvent.event_type, raspMsg.tsMode);
		    break;
		case RASP_STOP_ID:
				
		    raspStop(raspMsg.connectionHandle);
		    break;
		case RASP_ADD_FILTER_ID:
				
		    raspAddFilter(raspMsg.connectionHandle, raspMsg.raspEvent.pid, raspMsg.raspEvent.event_descriptor,
				  raspMsg.raspEvent.event_type);
		    break;
		case RASP_STATUS_ID:
		    printStat(raspMsg.connectionHandle, raspMsg.raspEvent.event_descriptor);

		    break;
		case RASP_OWNERSHIP_SUCCESS_ID:
				
		    raspFinishStart	(raspMsg.connectionHandle);
		    break;
		case RASP_OWNERSHIP_FAILURE_ID:
		    sendMsgHighLevel(RHI_ABORT_CONNECTION, raspMsg.connectionHandle,
				     "raspHighTask: Failed get ownership for XConnection %u!",
				
				     raspMsg.connectionHandle);

		    break;	
		case RASP_INIT_FAILED_ID:
		    /*
		      Send a notification to the MDI that the init process failed.
		    */
		    (*fnHighNotifyOther) (0, RHI_INIT_FAILED, 0);
		    break;
		case RASP_INIT_SUCCEED_ID:
		    /*
		      Send a notification to the MDI that the init process succeed.
		    */
		    (*fnHighNotifyOther) (0, RHI_INIT_SUCCEED, 0);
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
				 XULONG					eventMask,
				 RASP_INDEXER_EVENT_TYPE     eventType,
				 uint32_t                    tsMode)
{
	
    RASP_DESCRIPTOR		     *pRaspDesc;
			
	
    /*
      Get an RASP Descriptor for the XConnection.  If it's already started,
      return an error.
    */
    if ((pRaspDesc = getRaspDesc(connectionHandle)) != NULL)
    {
	if (pRaspDesc->descState == DESC_RUNNING)
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			     "raspStart: XConnection %u already start!",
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
      set the TS_MODE
    */
    pRaspDesc->tsMode = tsMode;

    /* set the mode or check it if it was already set */
    if(pRaspDesc->raspModeRequested == UNDEF_MODE)
    {
	if(eventType == RASP_EVENT_TYPE)
	{
	    pRaspDesc->raspModeRequested = RASP_EXCLUSIVE_MODE;
	}
	else if(eventType == INDEXER_EVENT_TYPE)
	{
	    pRaspDesc->raspModeRequested = INDEXER_EXCLUSIVE_MODE;
	}
	else
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			     "raspAddFilter: Unknown event type: %d ",
			     eventType);
	    return(X_ERROR);
	}
    }
    else
    {
	if((pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE && eventType == INDEXER_EVENT_TYPE) || 
	   (pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE && eventType == RASP_EVENT_TYPE) )
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
			     "raspAddFilter: The event type requested (%s) doesn't match to the previous requested (%s)",
			     RASP_INDEXER_EVENT_TYPE_STR[eventType],
			     RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested]);
	    return(X_ERROR);
	}
    }

    /* Set the independent pid events */
    pRaspDesc->independentPidEvents = eventMask;

    if(getDeviceInfo(pRaspDesc->connectionHandle, DEVICE_DEMUX_RASP , &(pRaspDesc->raspId), pRaspDesc->raspName) != X_OK)
    {
	return(X_ERROR);
    }

    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
		     "raspStart: getDeviceInfo about the RASP for XConnection %u : Id = %d , Name = %s!",
		     pRaspDesc->connectionHandle,
		     pRaspDesc->raspId,
		     pRaspDesc->raspName);
	

    if(getDeviceOwnership(connectionHandle, DEVICE_DEMUX_RASP, pRaspDesc->raspId) != X_OK)
    {
		
	return(X_ERROR);
    }
	
    return(X_OK);
	
}


/******************************************************************************
 *
 * raspFinishStart -- finish to start a RASP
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

static XSTATUS raspFinishStart	(XCONNECTION			connectionHandle)
{

    RASP_DESCRIPTOR		     *pRaspDesc;
    RASP_TPID_DESCRIPTOR     *pPidFilter;
    DemuxRaspConfiguration   configureParams;
    int						 raspHandle;
    int                      controlHandle;
    XULONG                   remuxId;
    char                     remuxName[NDS_MAX_DEV_LENGTH];
    char                     controlDeviceName[NDS_MAX_DEV_LENGTH];
    uint32_t                 modes;
    uint32_t			control_mode;

    XSTATUS                  xStatus;

    /*
      Get an RASP Descriptor for the XConnection.  If it's already started,
      return an error.
    */
    if ((pRaspDesc = getRaspDesc(connectionHandle)) != NULL)
    {
	if (pRaspDesc->descState == DESC_RUNNING)
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			     "raspFinishStart: XConnection %u already start!",
			     pRaspDesc->connectionHandle);
	    return(X_ERROR);
	}
    }

    /* Open the control device and get its capabilities */
	
    strcpy(controlDeviceName,pRaspDesc->raspName);
    strcat(controlDeviceName,"/control");

    if((controlHandle = open(controlDeviceName, O_RDWR)) == -1)
    {
	
	sendMsgHighLevel(RHI_ABORT_CONNECTION, 0,
			 "raspFinishStart:  failed open %s , returned status =  %d\n",controlDeviceName,controlHandle);

	return(X_ERROR);
    }

    ioctl(controlHandle, DEMUX_RASP_CONTROL_GET_CAPS, &modes);
	
    /* Set the mode: rasp or indexer */
    if(pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE)
    {
	if ((modes & DEMUX_RASP_MODE_DUAL) || (modes & DEMUX_RASP_MODE_RASP_EXCLUSIVE))
	{
	    control_mode = DEMUX_RASP_MODE_RASP_EXCLUSIVE;
	    /* Set Control mode */
	    ioctl(controlHandle, DEMUX_RASP_CONTROL_SET_MODE, &control_mode );
	}
	else
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, 0,
			     "raspFinishStart:  The requested mode (%s) doesn't match the capabilities of the control device (%d)",
			     RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested],
			     modes);

	    return(X_ERROR);
	}
    }
    else if(pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE)
    {
	if ((modes & DEMUX_RASP_MODE_DUAL) || (modes & DEMUX_RASP_MODE_INDEXER_EXCLUSIVE))
	{
	    control_mode = DEMUX_RASP_MODE_INDEXER_EXCLUSIVE;
	    /* Set Control mode */
	    ioctl(controlHandle, DEMUX_RASP_CONTROL_SET_MODE, &control_mode );
	}
	else
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, 0,
			     "raspFinishStart:  The requested mode (%s) doesn't match the capabilities of the control device (%d)",
			     RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested],
			     modes);

	    return(X_ERROR);
	}
    } 
    else
    {
	sendMsgHighLevel(RHI_ABORT_CONNECTION, 0,
			 "raspFinishStart:  The requested mode is unknown (%d). Impossible to set it.",
			 pRaspDesc->raspModeRequested);

	return(X_ERROR);
    }

    /* set TS mode */
    ioctl(controlHandle, DEMUX_SET_TS_MODE, &pRaspDesc->tsMode );

    if(pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE)
    {
	strcat(pRaspDesc->raspName,"/rasp");
    }
    else if(pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE)
    {
	strcat(pRaspDesc->raspName,"/indexer");
    }
    else
    {
	sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			 "raspFinishStart:  The requested mode is unknown (%d). Impossible to open the appropriate device.",
			 pRaspDesc->raspModeRequested);
	return(X_ERROR);
    }

    if((raspHandle = open(pRaspDesc->raspName,  O_RDWR)) == -1)
    {
	sendMsgHighLevel(RHI_ABORT_CONNECTION, 0,
			 "raspStart:  failed open %s , returned status =  %d\n",pRaspDesc->raspName,raspHandle);
	return(X_ERROR);
    }
	
    pRaspDesc->deviceHandle = raspHandle;	

    /* Now that the Rasp / Indexer is open, we can close the Control */
    if(close(controlHandle) == -1)
    {
	sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
			 "raspFinishStart: Failed to close the control device(fd = %u ,XCon %u) !",
			 controlHandle,
			 pRaspDesc->connectionHandle);
	return(X_ERROR);
    }

    /*
      We have an Unstarted Descriptor. attached the rasp to a remux.
      First of all , find the remuxID and then attache it.	 
    */
		
    if (getDeviceInfo(pRaspDesc->connectionHandle, DEVICE_DEMUX_REMUX , &remuxId,remuxName) != X_OK)
    {
	return(X_ERROR);
    }

    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
		     "raspFinishStart: getDeviceInfo about the REMUX for XConnection %u : Id = %d , Name = %s!",
		     pRaspDesc->connectionHandle,
		     remuxId,
		     remuxName);
	
    if( ioctl( pRaspDesc->deviceHandle, DEMUX_RASP_ATTACH_REMUX, remuxId) == -1)
    {
	sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			 "raspStart: Failed attach RASP(fd = %d) to REMUX(Id = %d)for XConnection %u!",
			 pRaspDesc->deviceHandle,
			 remuxId,
			 pRaspDesc->connectionHandle);

	return(X_ERROR);
    }
	
    pRaspDesc->descState = DESC_ATTACHED;

    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
		     "raspStart: Attached RASP(fd = %d) to REMUX(Id = %d)for XConnection %u!",
		     pRaspDesc->deviceHandle,
		     remuxId,
		     pRaspDesc->connectionHandle);



    /*
      Configure the RASP to send us events every time that at least 1 is put
      into the log, with the PID-independent events specified by the caller.
    */
	
    configureParams.thresholdType         = DEMUX_RASP_TRIGGER_BY_RASP_DATA;
    configureParams.raspDataThreshold     = 0;
    configureParams.timeThreshold         = 0;
    configureParams.tpidIndependentEvents = pRaspDesc->independentPidEvents;

    if (ioctl(pRaspDesc->deviceHandle, DEMUX_RASP_CONFIGURE, &configureParams) == -1)
    {
    	sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			 "raspStart: Failed configure the RASP(fd = %d) for XConnection %u!",
			 pRaspDesc->deviceHandle,
			 pRaspDesc->connectionHandle);

	return(X_ERROR);
    }
	
    pRaspDesc->descState = DESC_CONFIGURED;

    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
		     "raspStart: Configure the RASP(fd = %d) (xCon=%u,tr=%u,ew=0,tw=0,msk=0x%08x)",
		     pRaspDesc->deviceHandle,
		     pRaspDesc->connectionHandle,
		     DEMUX_RASP_TRIGGER_BY_RASP_DATA,
		     pRaspDesc->independentPidEvents);
	
    /*
      subscribe for events
    */
	
    if (ioctl (pRaspDesc->deviceHandle, DEMUX_RASP_SUBSCRIBE_EVENTS, DEMUX_RASP_EVENT_THRESHOLD_REACHED | DEMUX_RASP_EVENT_OVERFLOW) == -1)
    {
        sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			 "raspStart: Failed subscribe for events on RASP(fd = %d) for XConnection %u!",
			 pRaspDesc->deviceHandle,
			 pRaspDesc->connectionHandle);

	return(X_ERROR);
    }

	
    /*
      Now set the RASP to filter the PIDs as specified by preceding calls to
      raspAddFilter.
    */
    for (pPidFilter = &pRaspDesc->pidFilters[0];
	 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
	 pPidFilter++)
    {
	if (pPidFilter->tpid != INVALID_TPID)
	{
	    pPidFilter->tpMaskID = (uint32_t) (pPidFilter - &pRaspDesc->pidFilters[0]);
			
	    if ((xStatus = setPidFilter(pRaspDesc, pPidFilter)) != X_OK)
	    {
		sendMsgHighLevel(RHI_ERROR_MSG, 0,"raspStart : Fail set PID filter");
		return(xStatus);
	    }
	}
    }
	

    /*
      Start the specified RASP!
    */
	
    if(ioctl(pRaspDesc->deviceHandle, DEMUX_RASP_START) == -1)
    {
	sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			 "raspStart: Start Rasp (fd = %d , Xcon = %u) failed!",
			 pRaspDesc->deviceHandle,
			 pRaspDesc->connectionHandle);
	return(X_ERROR);
    }	
	
    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
		     "raspStart: Start Rasp (fd = %d , Xcon = %u) Succeeded!",
		     pRaspDesc->deviceHandle,
		     pRaspDesc->connectionHandle);

	
    /*
      Finally, indicate that the RASP has been started, and return.
    */
	
    pRaspDesc->descState = DESC_RUNNING;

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
    XSTATUS					xStatus = X_OK;

    RASP_DESCRIPTOR		   *pRaspDesc;
    COMMON_RASP_EVENT       raspEventStruct;
    COMMON_RASP_EVENT		dummyRaspEvent;

    DemuxRaspDataBlock           cdiRaspEvent;
    DemuxRaspRead           cdiRaspRead;	
	
    DemuxRaspIndexerDataBlock  cdiIndexerEvent;
    DemuxRaspIndexerRead       cdiIndexerRead;

    DemuxRaspTimerTPNumber  lastEvent; 

    int                     continueReading;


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
	  isn't running or stopped, close it.
	*/
	if ((pRaspDesc->descState != DESC_RUNNING) && (pRaspDesc->descState != DESC_STOPPED))
	{
			
	    if(close(pRaspDesc->deviceHandle) == -1)
	    {
		sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
				 "raspStop: Failed to close the RASP(fd = %u ,XCon %u) in state = %u!",
				 pRaspDesc->deviceHandle,
				 pRaspDesc->connectionHandle,
				 pRaspDesc->descState);

		return(X_ERROR);
	    }
			
	    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
			     "raspStop: RASP(fd = %u ,XCon %u) in state = %u was closed!",
			     pRaspDesc->deviceHandle,
			     pRaspDesc->connectionHandle,
			     pRaspDesc->descState);

	    pRaspDesc->descState = DESC_CLOSED;
			
	}
	/*
	  If the RASP device in in the Stopped or Running state.
	*/
	else
	{

	    if (pRaspDesc->descState == DESC_RUNNING)
	    {
		if(ioctl(pRaspDesc->deviceHandle,DEMUX_RASP_STOP) == -1)
		{
		    sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
				     "raspStop: Failed to stop the RASP(fd = %u ,XCon %u) in state = %u",
				     pRaspDesc->deviceHandle,
				     pRaspDesc->connectionHandle,
				     pRaspDesc->descState);
		}

		pRaspDesc->descState = DESC_STOPPED;
	    }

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
	    /*
	      Events were received for the recording.
	    */
	    else
	    {
				
		/*
				  
		1) Once the RASP is stopped, check out if there is remaining data in its buffer. 
		In this case read it to remove it and send it to the MetaData.
		2) Get the final Timer and Packet Number.
		3) Finally close it.
		*/

		continueReading = 1;

		if(pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE)
		{
		    while (continueReading)
		    {
			/* read 1 event at a time */
			cdiRaspRead.numDataBlocksToRead = 1;
			cdiRaspRead.dataBlocks = &cdiRaspEvent;
					
			if (ioctl (pRaspDesc->deviceHandle, DEMUX_RASP_READ, &cdiRaspRead) == -1)
			{
			    sendMsgHighLevel(RHI_ERROR_MSG, 0,
					     "raspStop : read Rasp event failed for device Handle fd = 0x%x. ",pRaspDesc->deviceHandle);
						
			    cdiRaspRead.numDataBlocksReturned = 0;
			}

			if ( cdiRaspRead.numDataBlocksReturned > 0)
			{
			    /* prepare the rasp event structure for the call back function */
			    raspEventStruct.event_descriptor = cdiRaspEvent.eventDescriptor;
			    raspEventStruct.pid              = cdiRaspEvent.tpid;
			    raspEventStruct.timer            = cdiRaspEvent.timer;
			    raspEventStruct.PCR              = cdiRaspEvent.streamClock;
			    raspEventStruct.event_type = RASP_EVENT_TYPE;

			    sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
					     "raspStop: the CDI Packet : pid %d event(s) %x pktNum %x %x %x %x %x %x %x %x timer %d",
					     cdiRaspEvent.tpid,
					     cdiRaspEvent.eventDescriptor,
					     cdiRaspEvent.packetNumber[0],
					     cdiRaspEvent.packetNumber[1],
					     cdiRaspEvent.packetNumber[2],
					     cdiRaspEvent.packetNumber[3],
					     cdiRaspEvent.packetNumber[4],
					     cdiRaspEvent.packetNumber[5],
					     cdiRaspEvent.packetNumber[6],
					     cdiRaspEvent.packetNumber[7],
					     cdiRaspEvent.timer);

			    convertPacketNumber(&(raspEventStruct.packet_number),cdiRaspEvent.packetNumber);
						
			    processRaspEvent(pRaspDesc->connectionHandle,&raspEventStruct,&cdiRaspEvent);
			}

			/* If there isn't data to read exit from the loop */
			else
			{
			    continueReading = 0;
			}

		    } /* end of while */
		} /*end of if */
		else /*(pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE)*/
		{
		    while (continueReading)
		    {
			/* read 1 event at a time */
			cdiIndexerRead.numDataBlocksToRead = 1;
			cdiIndexerRead.dataBlocks = &cdiIndexerEvent;
			if (ioctl (pRaspDesc->deviceHandle, DEMUX_RASP_INDEXER_READ, &cdiIndexerRead) == -1)
			{
			    sendMsgHighLevel(RHI_ERROR_MSG, 0,
					     "raspStop : read Rasp event failed for device Handle fd = 0x%x. ",pRaspDesc->deviceHandle);
			    cdiIndexerRead.numDataBlocksReturned = 0;
			}
			if ( cdiIndexerRead.numDataBlocksReturned > 0)
			{
			    /* prepare the rasp event structure for the call back function */
			    raspEventStruct.event_descriptor = cdiIndexerEvent.eventDescriptor;
			    raspEventStruct.pid              = cdiIndexerEvent.tpid;
			    raspEventStruct.timer            = cdiIndexerEvent.timer;
			    raspEventStruct.PCR              = 0;
			    raspEventStruct.event_type			 = INDEXER_EVENT_TYPE;

			    sendMsgHighLevel(RHI_DEBUG_ALL_MSG, 0,
					     "raspStop: the CDI Indexer Packet : pid %d event(s) %x pktNum %x %x %x %x %x %x %x %x timer %d",
					     cdiIndexerEvent.tpid,
					     cdiIndexerEvent.eventDescriptor,
					     cdiIndexerEvent.packetNumber[0],
					     cdiIndexerEvent.packetNumber[1],
					     cdiIndexerEvent.packetNumber[2],
					     cdiIndexerEvent.packetNumber[3],
					     cdiIndexerEvent.packetNumber[4],
					     cdiIndexerEvent.packetNumber[5],
					     cdiIndexerEvent.packetNumber[6],
					     cdiIndexerEvent.packetNumber[7],
					     cdiIndexerEvent.timer);

			    convertPacketNumber(&(raspEventStruct.packet_number),cdiIndexerEvent.packetNumber);
			    processIndexerEvent(pRaspDesc->connectionHandle,&raspEventStruct);
			}

			/* If there isn't data to read exit from the loop */
			else
			{
			    continueReading = 0;
			}
		    } /* end of while */
		} /*end of else */

		/*
		  Get the final Timer and Packet Number, and send them as a final event.
		*/
				
		if (ioctl(pRaspDesc->deviceHandle, DEMUX_RASP_GET_TIMER_AND_TP_NUMBER, &lastEvent) == -1)
		{
		    sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
				     "raspStop: Failed Getting Timer And PacketNumber( fd = %u, Xcon = %u, state = %u )!",
				     pRaspDesc->deviceHandle,
				     pRaspDesc->connectionHandle,
				     pRaspDesc->descState);
		}
		else
		{
		    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
				     "raspStop: Get Timer And PacketNumber( fd = %u, Xcon = %u, state = %u )! ",
				     pRaspDesc->deviceHandle,
				     pRaspDesc->connectionHandle,
				     pRaspDesc->descState);

		    dummyRaspEvent.timer            = lastEvent.time;
		    dummyRaspEvent.event_descriptor	= 0;
		    dummyRaspEvent.PCR				= 0;
		    dummyRaspEvent.pid				= 0;
					
		    sendMsgHighLevel(RHI_DEBUG_MSG, 0,
				     "raspStop: the CDI Packet : GetTimerAndTpNumber pktNum %x %x %x %x %x %x %x %x",
				     lastEvent.packetNumber[0],
				     lastEvent.packetNumber[1],
				     lastEvent.packetNumber[2],
				     lastEvent.packetNumber[3],
				     lastEvent.packetNumber[4],
				     lastEvent.packetNumber[5],
				     lastEvent.packetNumber[6],
				     lastEvent.packetNumber[7]);

		    convertPacketNumber(&(dummyRaspEvent.packet_number),lastEvent.packetNumber);
					
					
		    (*fnHighNotifyEvent) (pRaspDesc->connectionHandle, &dummyRaspEvent, NULL, 0);
		}
	    }
			
			
			
	    pRaspDesc->descState = DESC_CLOSED;

			
	    if(close(pRaspDesc->deviceHandle) == -1)
	    {
		sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->connectionHandle,
				 "raspStop: Failed to close the RASP(fd = %u ,XCon %u) in state = %u!",
				 pRaspDesc->deviceHandle,
				 pRaspDesc->connectionHandle,
				 pRaspDesc->descState);

		xStatus = X_ERROR;
	    }

			

	}
		
	if(releaseDevice(pRaspDesc->connectionHandle, DEVICE_DEMUX_RASP, pRaspDesc->raspId) != X_OK)
	{
			
	    return(X_ERROR);
	}	
		
    }

    /*
      Send a notification that we're done, and reset the RASP.
    */
    (*fnHighNotifyOther) (connectionHandle, RHI_STOPPED_ID, 0);
	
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
				 XULONG					eventMask,
				 RASP_INDEXER_EVENT_TYPE     eventType)
{
    XSTATUS					xStatus = X_OK;
    RASP_DESCRIPTOR		   *pRaspDesc;
    RASP_TPID_DESCRIPTOR   *pPidFilter;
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
	    if ((pPidFilter = getPidFilter(pRaspDesc, INVALID_TPID)) == NULL)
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
    
    /* set the mode or check it if it was already set */
    if(pRaspDesc->raspModeRequested == UNDEF_MODE)
    {
	if(eventType == RASP_EVENT_TYPE)
	{
	    pRaspDesc->raspModeRequested = RASP_EXCLUSIVE_MODE;
	}
	else if(eventType == INDEXER_EVENT_TYPE)
	{
	    pRaspDesc->raspModeRequested = INDEXER_EXCLUSIVE_MODE;
	}
	else
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			     "raspAddFilter: Unknown event type: %d ",
			     eventType);
	    return(X_ERROR);
	}
    }
    else
    {
	if((pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE && eventType == INDEXER_EVENT_TYPE) || 
	   (pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE && eventType == RASP_EVENT_TYPE) )
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
			     "raspAddFilter: The event type requested (%s) doesn't match to the previous requested (%s)",
			     RASP_INDEXER_EVENT_TYPE_STR[eventType],
			     RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested]);
	    return(X_ERROR);
	}
    }

    /*
      Set the payload mask according to whether packet payload has been
      requested for the event(s).

      In indexer exclusive mode, it's impossible to get a payload. 
      So we have to check it.	 
	
    */
    if (eventMask & EVENT_MASK_PAYLOAD)

    {
	if(pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE)
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			     "raspAddFilter: Impossible to request payload in %s ",
			     RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested]);
	    eventMask = eventMask & ~EVENT_MASK_PAYLOAD;
	    payloadMask = 0;
	}
	else
	{
	    payloadMask	= eventMask & ~EVENT_MASK_PAYLOAD;
	    eventMask	= payloadMask;
	}
    }

    else
    {
	payloadMask	= 0;
    }

    /*
      Set the filter according to whether or not this is the first for the PID.
    */
    if (pPidFilter->tpid == INVALID_TPID)
    {
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
			 "raspAddFilter: PID %u (0x%06x,0x%06x)",
			 pid,
			 eventMask,
			 payloadMask);
	pPidFilter->tpid		= pid;
	pPidFilter->eventMask	= eventMask;
	pPidFilter->payloadMask	= payloadMask;
	pPidFilter->firstScrPolFilter = XFALSE;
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

    /* Add table number to the new PID filter */
    pPidFilter->tpMaskID = (uint32_t) (pPidFilter - &pRaspDesc->pidFilters[0]);

    /*
      If this RASP already has been started, add this filter.
    */
    if ((pRaspDesc->descState == DESC_RUNNING) ||
	(pRaspDesc->descState == DESC_STOPPED) ||
	(pRaspDesc->descState == DESC_CONFIGURED))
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
 * processRaspEvent -- process Event received from RASP Low Level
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

static XSTATUS processRaspEvent	(XCONNECTION			connectionHandle,
				 COMMON_RASP_EVENT	   *pRaspEvent,
				 DemuxRaspDataBlock                 *pCdiRaspEvent)
{

    RASP_DESCRIPTOR			   *pRaspDesc;
    RASP_TPID_DESCRIPTOR	   *pPidFilter;
    DemuxRaspTP                tsPayload;  

    XUCHAR						packetPayload[TRANSPORT_PAYLOAD_LEN];
    unsigned int				payloadLength;
	
    /*
      Look for a Started RASP Descriptor with the specified XConnection.
      If not found, return an error.
    */
    if (((pRaspDesc = getRaspDesc(connectionHandle)) == NULL) ||
	((pRaspDesc->descState != DESC_RUNNING) && (pRaspDesc->descState != DESC_STOPPED)) )
    {
	sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			 "processRaspEvent: No Descriptor for Started XConnection %u!",
			 connectionHandle);
	return(X_ERROR);
    }

    /*
      If we haven't received an event since starting the RASP, this event should
      have First Recorded Packet.  If not, just discard the event.
    */
    if (pRaspDesc->eventsReceived == 0)
    {
	if (!(pRaspEvent->event_descriptor & DEMUX_RASP_GENERAL_FIRST_PACKET))
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			     "processRaspEvent(xCon=%u , fd = %u): Discarding event before FIRST_RECORDED_PACKET!",
			     connectionHandle,
			     pRaspDesc->deviceHandle);
	    return(X_ERROR);
	}
    }

    /*
      If we have received other events since starting the RASP, this event
      should not have First Recorded Packet.  If it does, abort the recording.
    */
    else
    {
	if (pRaspEvent->event_descriptor & DEMUX_RASP_GENERAL_FIRST_PACKET)
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
			     "processRaspEvent(xCon=%u, fd = %u): Additional event with FIRST_RECORDED_PACKET!",
			     connectionHandle,
			     pRaspDesc->deviceHandle);
	    return(X_ERROR);
	}
    }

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
			
	    memcpy(tsPayload.packetNumber,pCdiRaspEvent->packetNumber,8*sizeof(uint8_t));
			
	    tsPayload.bufferLength = TRANSPORT_PAYLOAD_LEN;
	    tsPayload.buffer       = packetPayload;

	    if (ioctl(pRaspDesc->deviceHandle, DEMUX_RASP_GET_TP, &tsPayload) == -1)
	    {
		sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
				 "processRaspEvent(xCon=%u, fd = %u, ev_des = %u): Failed Getting payload!",
				 connectionHandle,
				 pRaspDesc->deviceHandle,
				 pRaspEvent->event_descriptor);
	    }
	    else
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
			  pRaspEvent,
			  ((payloadLength != 0) ? (tsPayload.buffer) : (NULL)),
			  payloadLength);
    return(X_OK);

}

/******************************************************************************
 *
 * processIndexerEvent -- process Event received from the Indexer .
 *
 * This function is called, by the RASP High Level task, to process an Event
 * that has been received from the Indexer.  After checking for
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
 ******************************************************************************/
static XSTATUS processIndexerEvent	(XCONNECTION			          connectionHandle,
					 COMMON_RASP_EVENT	              *pRaspEvent)
{
    RASP_DESCRIPTOR			   *pRaspDesc;

    /*
      Look for a Started RASP Descriptor with the specified XConnection.
      If not found, return an error.
    */

    if (((pRaspDesc = getRaspDesc(connectionHandle)) == NULL) ||
	((pRaspDesc->descState != DESC_RUNNING) && (pRaspDesc->descState != DESC_STOPPED)) )
    {
	sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			 "processIndexerEvent: No Descriptor for Started XConnection %u!",
			 connectionHandle);
	return(X_ERROR);
    }

    /*
      If we haven't received an event since starting the RASP, this event should
      have First Recorded Packet.  If not, just discard the event.
    */

    if (pRaspDesc->eventsReceived == 0)
    {
	if (!(pRaspEvent->event_descriptor & DEMUX_RASP_GENERAL_FIRST_PACKET))
	{
	    sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			     "processIndexerEvent(xCon=%u , fd = %u): Discarding event before FIRST_RECORDED_PACKET!",
			     connectionHandle,
			     pRaspDesc->deviceHandle);
	    return(X_ERROR);
	}
    }

    /*
      If we have received other events since starting the RASP, this event
      should not have First Recorded Packet.  If it does, abort the recording.
    */
    else
    {
	if (pRaspEvent->event_descriptor & DEMUX_RASP_GENERAL_FIRST_PACKET)
	{
	    sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
			     "processIndexerEvent(xCon=%u, fd = %u): Additional event with FIRST_RECORDED_PACKET!",
			     connectionHandle,
			     pRaspDesc->deviceHandle);
	    return(X_ERROR);
	}
    }

    /*
      Update the event counter, send the event to the higher layer, and return
      to the caller.
    */

    sendMsgHighLevel(RHI_DEBUG_MSG, connectionHandle,
		     "processIndexerEvent: event sent to the MDI: %u, type: %s ",
		     pRaspEvent->event_descriptor,
		     RASP_INDEXER_EVENT_TYPE_STR[pRaspEvent->event_type]);
    pRaspDesc->eventsReceived++;

    (*fnHighNotifyEvent) (connectionHandle,
			  pRaspEvent,
			  NULL,
			  0);
    return(X_OK);
}

/******************************************************************************
 *
 * convertPacketNumber -- convert packet number received from RASP Low Level to
 *                        the High level format.
 *
 * This function is called, by the RASP High Level task, to convert an Event
 * that has been received from the RASP Low Level Driver to the HighLevel format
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

static XSTATUS convertPacketNumber(META_PACKET_NUM       *pPacketNum,
                                   uint8_t               cdiPacketNum[8])
{	
    XLONG     highPart;
    XULONG    lowPart; 

		
    highPart = (XLONG) cdiPacketNum[0];
    highPart = (highPart << 8) + (XLONG) cdiPacketNum[1];
    highPart = (highPart << 8) + (XLONG) cdiPacketNum[2];
    highPart = (highPart << 8) + (XLONG) cdiPacketNum[3];

    lowPart = (XULONG) cdiPacketNum[4];
    lowPart = (lowPart << 8) + (XULONG) cdiPacketNum[5];
    lowPart = (lowPart << 8) + (XULONG) cdiPacketNum[6];
    lowPart = (lowPart << 8) + (XULONG) cdiPacketNum[7];


    XI64SetLong(pPacketNum, highPart, lowPart);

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

static XSTATUS setPidFilter	(const RASP_DESCRIPTOR	    *pRaspDesc,
				 const RASP_TPID_DESCRIPTOR *pPidDesc)
{

	
    DemuxRaspTPMask     pidFilter;

    pidFilter.tpid =			pPidDesc->tpid;
    pidFilter.tpMaskID =		pPidDesc->tpMaskID;
    pidFilter.eventMask =		pPidDesc->eventMask;
    pidFilter.payloadMask =		pPidDesc->payloadMask;

    if(ioctl(pRaspDesc->deviceHandle, DEMUX_RASP_SET_TP_MASK, &pidFilter) == -1)
    {
	sendMsgHighLevel(RHI_ABORT_CONNECTION, pRaspDesc->connectionHandle,
			 "setPidFilter: failed1 (Xcon = %u , filterNum = %u , pid = %u , em = 0x%06x , pm = 0x%06x)!",
			 pRaspDesc->connectionHandle,
			 pidFilter.tpMaskID,
			 pidFilter.tpid,
			 pidFilter.eventMask,
			 pidFilter.payloadMask
	    );
	return(X_ERROR);
    }
	
    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
		     "setPidFilter: (Xcon = %u , filterNum = %u , pid = %u , em = 0x%06x , pm = 0x%06x)!",
		     pRaspDesc->connectionHandle,
		     pidFilter.tpMaskID,
		     pidFilter.tpid,
		     pidFilter.eventMask,
		     pidFilter.payloadMask
	);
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
					 COMMON_RASP_EVENT	   *pRaspEvent,
					 uint32_t              *pTsMode)
{

    RASP_MSG				raspMsg;
    int                     number_of_bytes_written;
	
    raspMsg.connectionHandle	= connectionHandle;
    raspMsg.msgId				= msgId;
	
    if (pRaspEvent != NULL)
    {
	raspMsg.raspEvent		= *pRaspEvent;
    }
    if (pTsMode != NULL)
    {
	raspMsg.tsMode = *pTsMode;
    }

    number_of_bytes_written = write(*pPipeWriteHandle, &raspMsg, sizeof(raspMsg));

    if (number_of_bytes_written != sizeof(raspMsg))
    {
	sendMsgHighLevel(RHI_ERROR_MSG, 0,
			 "sendMessageToTask: write event message failed .(Xcon = %u): %u written / %u requested ",
			 connectionHandle,
			 number_of_bytes_written,
			 sizeof(raspMsg));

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

static RASP_TPID_DESCRIPTOR *getPidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
						 XLONG				pid)
{
    RASP_TPID_DESCRIPTOR   *pPidFilter;

    /*
      Search the RASP Descriptor's filter structures for one with this PID.
      If found, return it to the caller.
    */
    for (pPidFilter = &pRaspDesc->pidFilters[0];
	 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
	 pPidFilter++)
    {
	if (pPidFilter->tpid == pid)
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
	    (pRaspDesc->descState != DESC_CLOSED))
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
    RASP_TPID_DESCRIPTOR   *pPidFilter;
	
	
    /*
      Look for an unused RASP Descriptor.  If found, initialize it and
      return it to the caller.
    */
    for (pRaspDesc = &raspDescriptors[0];
	 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
	 pRaspDesc++)
    {
	if (pRaspDesc->descState == DESC_CLOSED)
	{
			
	    pRaspDesc->connectionHandle		= connectionHandle;
	    pRaspDesc->descState			= DESC_OPENED;
	    pRaspDesc->eventsReceived		= 0;
	    pRaspDesc->payloadsRequested	= 0;
	    pRaspDesc->payloadsReceived		= 0;
	    pRaspDesc->raspModeRequested    = UNDEF_MODE;

	    for (pPidFilter = &pRaspDesc->pidFilters[0];
		 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
		 pPidFilter++)
	    {
		pPidFilter->tpid = INVALID_TPID;
	    }
	    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
			     "allocRaspDesc: RASP(fd = %u) Allocated for XConnection %u.",
			     pRaspDesc->deviceHandle,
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

/********************************************************************************
 *
 * getDeviceOwnership -- get the  ownership on a specific device 
 *
 * 
 * INPUTS
 *		
 *		connectionHandle	XConnection 
 *		device              the device required
 *      deviceId            the device ID of the requested device 
 *		
 *
 * OUTPUTS
 *		returns		    X_OK if succeed
 *						    failure status otherwise
 *
 ********************************************************************************/

static XSTATUS getDeviceOwnership (XCONNECTION           connectionHandle,
				   int                    device,
				   XULONG                 deviceId)
{

	
    if(RaspMwGetDeviceOwnership(connectionHandle,device,deviceId) != X_OK)
    {
	sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			 "getDeviceOwnership(xCon=%u, device = %d,): Failed Getting device ownership!",
			 connectionHandle,
			 DEVICE_TYPE[device]);
	return(X_ERROR);
    }
    return(X_OK);

}


/********************************************************************************
 *
 * releaseDevice -- release the ownership on a specific device 
 *
 * 
 * INPUTS
 *		
 *		connectionHandle	XConnection 
 *		device              the device type
 *      deviceId            the device ID of the specified device 
 *		
 *
 * OUTPUTS
 *		 returns		    X_OK if succeed
 *						    failure status otherwise
 *
 ********************************************************************************/

static XSTATUS releaseDevice(XCONNECTION connectionHandle,
			     int                    device,
			     XULONG                 deviceId)
{
    if(RaspMwReleaseDevice(connectionHandle,device,deviceId) != X_OK)
    {
	sendMsgHighLevel(RHI_ERROR_MSG, connectionHandle,
			 "releaseDevice(xCon=%u, device = %d,): Failed release the device!",
			 connectionHandle,
			 DEVICE_TYPE[device]);
	return(X_ERROR);
    }
    return(X_OK);

}

/********************************************************************************
 *
 * getDeviceInfo -- get the device ID and device name required for a specific Xconnection
 *
 * 
 * INPUTS
 *		
 *		connectionHandle	XConnection 
 *		device              the device required
 *		
 *
 * OUTPUTS
 *		 deviceId           the ID of the required device.
 *       devicename         the name of the required device. 
 *       returns		    X_OK if succeed
 *						    failure status otherwise
 *
 ********************************************************************************/

static XSTATUS getDeviceInfo (XCONNECTION           connectionHandle,
			      int                   device,
			      XULONG                *pdeviceId,
			      char                  *pdeviceName)
{

    if (RaspMwGetDeviceInfo(connectionHandle,device,pdeviceId,pdeviceName) != X_OK)
    {
	sendMsgHighLevel(RHI_ABORT_CONNECTION, connectionHandle,
			 "getDeviceInfo(xCon=%u, device = %s,): Failed Getting device info!",
			 connectionHandle,
			 DEVICE_TYPE[device]);
	return(X_ERROR);
    }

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
    COMMON_RASP_EVENT				raspEvent;

    raspEvent.event_descriptor = (XULONG) fullStat;
    return(sendMessageToTask(connectionHandle, RASP_STATUS_ID, &raspEvent, NULL));
}


static XSTATUS printStat	(XCONNECTION			connectionHandle,
				 XULONG					fullStat)
{
    RASP_DESCRIPTOR		   *pRaspDesc;
    RASP_TPID_DESCRIPTOR   *pPidFilter;

    sendMsgHighLevel(RHI_DEBUG_MSG, 0, whatString);
    sendMsgHighLevel(RHI_DEBUG_MSG, 0, helloString);

    for (pRaspDesc = &raspDescriptors[0];
	 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
	 pRaspDesc++)
    {
	if ((pRaspDesc->connectionHandle == connectionHandle) &&
	    (pRaspDesc->descState != DESC_CLOSED))
	{
	    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
			     "          XCon %u %u; mode: %s; %u events, %u/%u payloads.",
			     pRaspDesc->connectionHandle,
			     pRaspDesc->descState,
			     RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested],	
			     pRaspDesc->eventsReceived,
			     pRaspDesc->payloadsReceived,
			     pRaspDesc->payloadsRequested);
	    for (pPidFilter = &pRaspDesc->pidFilters[0];
		 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
		 pPidFilter++)
	    {
		if (pPidFilter->tpid != INVALID_TPID)
		{
		    sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->connectionHandle,
				     "          filter %u, PID %u (0x%08x,0x%08x)",
				     (pPidFilter - &pRaspDesc->pidFilters[0]),
				     pPidFilter->tpid,
				     pPidFilter->eventMask,
				     pPidFilter->payloadMask);
		}
	    }
	}
    }
    return(X_OK);

}


/*===========================================================================*/
static int METADATA_Pipe(_out_ int fds[])
{
    int uniq_id = 0;    
    int res;
    char file_name[32] = "/fifo/ms_fifo";
    
    /* create fifo */
    while ((res = mkfifo(file_name, S_IRWXU) < 0) 
	   && (errno == EEXIST))  /* while it fails because of existing file */
    {
	
	uniq_id++;
	/* create new file name */
	res = sprintf(file_name, "%s%d", "/fifo/ms_fifo", uniq_id);
	if (res < 0)
	{	
	    return -1;
	}
    }
    
    if (res < 0)   /* if have an error other than EEXIST */
    {
	return -1;
    }
    
    fds[0] = open(file_name, O_RDONLY | O_NONBLOCK);
    if (fds[0] == -1)
    {
	printf("fifo open for read failed: %s", strerror(errno));
	return -1;
    }
    res = fcntl(fds[0], F_SETFL, O_RDONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
	printf("changing fifo read to blocking failed: %s", strerror(errno));
	return -1;
    }
    
    fds[1] = open(file_name, O_WRONLY | O_NONBLOCK);
    if (fds[1] == -1)
    {
	printf("fifo open for write failed: %s", strerror(errno));
	return -1;
    }
    res = fcntl(fds[1], F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
	printf("changing fifo write to blocking failed: %s", strerror(errno));
	return -1;
    }

    /* unlink the file */
    res = unlink(file_name);
    if (res < 0)
    {
	return -1;
    }

    return 0;
}
