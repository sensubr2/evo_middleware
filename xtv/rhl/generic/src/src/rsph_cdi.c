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

#define FILE_NAME				"rsph_cdi.c"

#define FILE_DATE				__DATE__" " __TIME__
#define FILE_DATE_NDSUK			__DATE__


/*
  Get macros values from XTV Services, or specify default values.
 */
#ifdef RASP_BUILD_INC_XTVSERV
#include "xtvser_common.h"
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
#include <stdio.h>		/* to call sprintf() */
#include <string.h>		/* to call strcpy() */
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#ifdef MOCK_RASP_DEFINED
#include "rasp_mock.h"		/* this must be before rsph_inc.h */
#endif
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
#include "rasp_com_int.h"/*
 For android platform the headerfile defining OS interfaces are not linked
 following code should be removed once the appropriate header is linked 
*/
/* Added ENABLE_VSTB_PROFILE to solve the linking error for vSTB profile compilation.
   Similar change is there in mdi/proj_specific/legacy/inc/porting.h file, Line No 48 */

#if defined(XTVSER_ENABLE_ANDROID_PLATFORM) || defined(ENABLE_VSTB_PROFILE)

#define NDS_OS_CreateProcess    X_NDS_OS_CreateProcess 
#define NDS_OS_Send_Message     X_NDS_OS_Send_Message
#define NDS_OS_Get_Message      X_NDS_OS_Get_Message
#define NDS_OS_Send_MessageEx   X_NDS_OS_Send_MessageEx
#define NDS_OS_Get_MessageEx    X_NDS_OS_Get_MessageEx
#define NDS_OS_CreateSemaphore  X_NDS_OS_CreateSemaphore
#define NDS_OS_DestroySemaphore X_NDS_OS_DestroySemaphore
#define NDS_OS_ReleaseSemaphore X_NDS_OS_ReleaseSemaphore
#define NDS_OS_RequestSemaphore X_NDS_OS_RequestSemaphore
#define NDS_OS_Enter_Critical   X_NDS_OS_Enter_Critical
#define NDS_OS_Exit_Critical    X_NDS_OS_Exit_Critical
#define NDS_OS_Time_Tick_Per_Sec X_NDS_OS_Time_Tick_Per_Sec
#define NDS_OS_Time_Delay        X_NDS_OS_Time_Delay
#define NDS_OS_Get_Time_In_Ticks X_NDS_OS_Get_Time_In_Ticks
#endif
/*
  Define parameters for the task.  The priority must be coordinated with other
  clients of the Porting Layer; Aharon Rozenhauz currently is responsible.
 */
#define TASK_PRIORITY			NDS_OS_PRIORITY_10

/*	TBD - what is the correct max number of demuxes?
	Needed For ST, in which demux0 does not have rasp */
#define RASP_MAX_NUM_DEMUXES	10

#define MAX_FILTERS_PER_RASP	16

/* BEGIN_IRIS_PES_LEVEL_SCRAMBLING */
/* PURPOSE: When PES level scrambling is enabled, RASP buffer overflows because of
 * every new PES start scrambling polarity changes 3 times due to PES header
 * alone as clear. So reading more number of rasp events will avoid rasp buffer
 * overflow */
#ifndef XTVSER_FEATURE_PES_LEVEL_SCRAMBLING
#define RASP_MAX_READ_EVENTS	5
#else
#define RASP_MAX_READ_EVENTS   50
#define ADDIONAL_STACK_SIZE_FOR_PES_SCRAMBLING   4000
#endif
/* END_IRIS_PES_LEVEL_SCRAMBLING */

/*
  Define the maximum length of the packet payload, for any transport.
 */
#define	TRANSPORT_PAYLOAD_LEN	188

/*
   define a constant to use when a function needs to get Xconnection according to 
   its prototype but the Xconnection is unknown.
*/
#define XCON_NOT_KNOWN          0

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
	RASP_ADD_TP_PAYLOAD_FILTER_ID,
	RASP_REMOVE_FILTER_ID,
	RASP_REMOVE_TP_PAYLOAD_FILTER_ID,
	RASP_EVENTS_ID,
	RASP_LOG_OVERFLOW_ID,
	RASP_STATUS_ID,
	RASP_OWNERSHIP_SUCCESS_ID,
	RASP_OWNERSHIP_FAILURE_ID,
	RASP_INIT_FAILED_ID,
	RASP_INIT_SUCCEED_ID,
	RASP_OPEN_DESC_ID,
	RASP_CLOSE_DESC_ID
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
	RASP_HIGH_CONTEXT	raspHighConHandle;
	XUCHAR				msgId;
	XULONG					pid;
	COMMON_F_RASP_EV_MASK	event_descriptor;	
	XULONG					pesEventDescriptor;
	XULONG					esEventDescriptor;
	RASP_INDEXER_EVENT_TYPE event_type;
	uint32_t            tsMode;
	RASP_ENCODING_STREAM_TYPE	encType;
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
	DESC_STOPPED
} RASP_DESC_STATE;

typedef struct
{
    XULONG		tpid;
    XULONG		tpMaskID;
	XUSHORT		eventCounter;
    XULONG		eventMask;
    XULONG		payloadMask;
} RASP_TPID_DESCRIPTOR;

typedef struct
{
    XULONG		tpid;
    XULONG		tpMaskID;
	XUSHORT		pesEventCounter;
	XUSHORT		esEventCounter;
    XULONG		pesEventMask;
    XULONG		esEventMask;
} RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR;


typedef struct
{
	XCONNECTION				connectionHandle;
	RASP_HIGH_CONTEXT	    raspHighConHandle;
	int						deviceHandle;
	int						controlHandle;
	RASP_DESC_STATE			descState;
	RASP_TPID_DESCRIPTOR	pidFilters[MAX_FILTERS_PER_RASP];
	RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR	tpPayloadPidFilters[MAX_FILTERS_PER_RASP];
	unsigned int			eventsReceived;
	unsigned int			tpPayloadEventsReceived;
	unsigned int			payloadsRequested;
	unsigned int			payloadsReceived;
	XULONG                  independentPidEvents;
    char                    raspName[NDS_MAX_DEV_LENGTH];
	XULONG                  raspId;
	/* The mode of the Rasp will be according to the requested events from the MDI. */
	RASP_INDEXER_MODE       raspModeRequested;
	uint32_t			    tsMode;
	RASP_ENCODING_STREAM_TYPE	encType;
	XULONG					lastTicks;
	XULONG					lastTpPayloadTicks;
	META_PACKET_NUM			lastEventPacket;
	META_PACKET_NUM			lastTpPayloadEventPacket;
	XBOOL					bUseHeaderQueue;
	XBOOL					bUsePayloadQueue;

} RASP_DESCRIPTOR;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static NDS_OS_MAIN_FUNCTION				raspHighTask;

static XSTATUS raspStart	(RASP_HIGH_CONTEXT	         raspHighConHandle,
							 XULONG					     eventMask,
							 RASP_INDEXER_EVENT_TYPE     eventType,
							 uint32_t						tsMode,
							 RASP_ENCODING_STREAM_TYPE		encType);

static XSTATUS raspFinishStart	(RASP_HIGH_CONTEXT	     raspHighConHandle);


static XSTATUS raspStop	(RASP_HIGH_CONTEXT	         raspHighConHandle);

static void sendRemainingRaspEventsBeforeStop(RASP_DESCRIPTOR		*pRaspDesc);

static void sendRemainingRaspPayloadEventsBeforeStop(RASP_DESCRIPTOR		*pRaspDesc);

static void sendRemainingRaspIndexerEventsBeforeStop(RASP_DESCRIPTOR		*pRaspDesc);

static XSTATUS raspAddFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
								 XUSHORT					pid,
								 XULONG						eventMask,
								 RASP_INDEXER_EVENT_TYPE    eventType);


static XSTATUS raspAddTpPayloadFilter	(XCONNECTION				raspHighConHandle,
								 XULONG						pid,
								XULONG					   pesEventMask,
								XULONG					   esEventMask);

static XSTATUS raspRemoveFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
								 XUSHORT					pid,
								 XULONG						eventMask,
								 RASP_INDEXER_EVENT_TYPE    eventType);

static XSTATUS raspRemoveTpPayloadFilter	(XCONNECTION				raspHighConHandle,
								 XULONG						pid,
								 XULONG						pesEventMask,
								 XULONG    					esEventMask);

static XSTATUS processRaspEvent	(RASP_HIGH_CONTEXT	     raspHighConHandle,
								 COMMON_RASP_EVENT		*pRaspEvent,
								 DemuxRaspDataBlock     *pCdiRaspEvent);

static XSTATUS processRaspTpPayloadEvent(
								RASP_HIGH_CONTEXT			raspHighConHandle,
								COMMON_RASP_PAYLOAD_EVENT	*pRaspPayloadQueueEvent);

static XSTATUS processIndexerEvent	(RASP_HIGH_CONTEXT	               raspHighConHandle,
									COMMON_RASP_EVENT	              *pRaspEvent);

static void checkWhichQueuesToUse(RASP_DESCRIPTOR	    *pRaspDesc,
										XBOOL						*pBUseHeaderQueue, 
										XBOOL						*pBUsePayloadQueue);

static XSTATUS convertPacketNumber(uint8_t               cdiPacketNum[8],
								   META_PACKET_NUM       *pPacketNum);

static XSTATUS setPidFilter	(const RASP_DESCRIPTOR			*pRaspDesc,
							 const RASP_TPID_DESCRIPTOR		*pPidDesc);

static XSTATUS setTpPayloadPidFilter	(const RASP_DESCRIPTOR	    *pRaspDesc,
							 const RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR *pPayloadQueuePidFilter);

static XSTATUS getNumOfRaspEvents	(const XULONG		 eventMask,
									 int				*pNum);

static XSTATUS getNumOfRaspTpPayloadPesEvents	(const XULONG		 eventMask,
									 int				*pNum);

static XSTATUS getNumOfRaspTpPayloadEsEvents	(const XULONG		 eventMask,
									 int				*pNum);

static XSTATUS getNumOfSetBits	(XULONG		 eventMask,
									 int				*pNum);

static XSTATUS sendMessageToTask	(XCONNECTION			connectionHandle,
									 RASP_HIGH_CONTEXT	    raspHighConHandle,
									 XUCHAR					msgId,
									 XULONG 				 pid,
									 COMMON_F_RASP_EV_MASK	 event_descriptor,
									 XULONG 				 pesEventDescriptor,
									 XULONG 				 esEventDescriptor,
									 RASP_INDEXER_EVENT_TYPE event_type,
									 uint32_t					tsMode,
									 RASP_ENCODING_STREAM_TYPE	encType);


static RASP_TPID_DESCRIPTOR *getPidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
											XUSHORT				pid);

static RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR *getPayloadQueuePidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
											XUSHORT				pid);

static RASP_DESCRIPTOR *getRaspDesc	(RASP_HIGH_CONTEXT	        raspHighConHandle);

static XSTATUS allocRaspDesc	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT	    raspHighConHandle);

static void initializeRaspDesc	(RASP_DESCRIPTOR		   *pRaspDesc);

static XSTATUS initializePidFilterDesc	(RASP_DESCRIPTOR		   *pRaspDesc);

static XSTATUS releaseRaspDesc	(RASP_HIGH_CONTEXT	    raspHighConHandle);

static XSTATUS getDeviceOwnership (XCONNECTION          connectionHandle,
								   RASP_HIGH_CONTEXT	raspHighConHandle, 	 
								   int                  device,
								   XULONG               deviceId);

static XSTATUS getDeviceInfo (XCONNECTION           connectionHandle,
							  RASP_HIGH_CONTEXT	    raspHighConHandle,
							  int                   device,
							  XULONG                *pdeviceId,
							  char                  *pdeviceName);

static XSTATUS releaseDevice(XCONNECTION connectionHandle,
							 RASP_HIGH_CONTEXT	    raspHighConHandle,
							 int                    device,
							 XULONG                 deviceId);

static XSTATUS printStat	(RASP_HIGH_CONTEXT	    raspHighConHandle,
							 XULONG					fullStat);

static XSTATUS getRaspCapsNewVersion (int raspHandle, int cdiRaspCapsVersion);

static XSTATUS getRaspCapsOldVersion (int raspHandle);

static XSTATUS raspHighPipe(_out_ int fds[]);

static XSTATUS errorRecover (XCONNECTION			connectionHandle);

static void printVersionString (void);

/******************** MODULE-LEVEL DATA ***************************************/

static unsigned long			raspTaskProcessHandle;
static void					   *processCreationSem;

static RHI_FN_NOTIFY_EVENT		fnHighNotifyEvent;
static RHI_FN_NOTIFY_PAYLOAD_QUEUE_EVENT	fnHighNotifyPayloadQueueEvent;

static RHI_FN_NOTIFY_OTHER		fnHighNotifyOther;

static COMMON_RASP_CAPS      				RaspCapabilities;
static COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS	RaspPayloadQueueCapabilities;

static RASP_DESCRIPTOR			raspDescriptors[MAX_RASP_UNITS];

static int						pipeHandles[2]; /* an array to store the file descriptors of the pipe. */
static int                     *pPipeReadHandle;
static int                     *pPipeWriteHandle;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
XSTATUS RaspHighInit	(unsigned int				maxBufferedEvents,
						 unsigned int				taskStackSize,
						RHI_FN_NOTIFY_EVENT 	   fnNotifyEvent,
						RHI_FN_NOTIFY_PAYLOAD_QUEUE_EVENT 	   fnNotifyPayloadQueueEvent,
						 RHI_FN_NOTIFY_OTHER		fnNotifyOther,
						 COMMON_RASP_CAPS		   *pRaspCapabilities,
						COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS	*pRaspPayloadQueueCapabilities)
{
	XSTATUS                xStatus = XSTATUS_OK;

	RASP_DESCRIPTOR		   *pRaspDesc;
    char				   *temp;
	
	int                    raspHandle;
	int                    controlHandle;

	uint32_t               control_mode;
    uint32_t               tsMode;

	uint32_t               cdiRaspCapsVersion;

	uint32_t				demuxId;
	char					raspPath[NDS_MAX_DEV_LENGTH];
	char					controlDevicePath[NDS_MAX_DEV_LENGTH];
	char					raspDevicePath[NDS_MAX_DEV_LENGTH];
	XBOOL					bControlDeviceOpen;


	pRaspDesc = NULL;
	temp	  = (char *)RcsId; /* for compilers that may optimize away variables that are not used */

	/*
	  First save the notification functions and print ID messages.
	 */
	if ((fnNotifyEvent == NULL) || (fnNotifyOther == NULL))
	{

		return(XSTATUS_ERROR);
	}
	
	fnHighNotifyEvent				= fnNotifyEvent;
	fnHighNotifyPayloadQueueEvent	= fnNotifyPayloadQueueEvent;
	fnHighNotifyOther				= fnNotifyOther;
	printVersionString();
	sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE,  helloString);

	/*
	  Now get the RASP Low Level's capabilities, returning them to the caller if
	  he wants them.
	  For that, go through all demuxes and get the capabilities of the 
	  first rasp we managed to open (demuxX/rasp0) with the assumption
	  that its capabilities are the same for all the rasp devices.
	 */
	sendMsgHighLevel(
		RHI_EXTBEFORE_MSG, 
		RASP_NULL_HANDLE, 
		"RaspHighInit: Before calling open control.");

	bControlDeviceOpen = XFALSE;
	for(demuxId = 0U ; (demuxId < RASP_MAX_NUM_DEMUXES) && (bControlDeviceOpen == XFALSE); demuxId++)
	{
		sprintf(raspPath, "/dev/nds/demux%d/rasp0", demuxId);
		strcpy(controlDevicePath,raspPath);
		strcat(controlDevicePath,"/control");

		if((controlHandle = open(controlDevicePath, O_RDWR)) != -1)
		{
			bControlDeviceOpen = XTRUE;
			sendMsgHighLevel(
				RHI_DEBUG_MSG, 
				RASP_NULL_HANDLE,
				"RaspHighInit: for getCaps - opened %s rasp control device",
				controlDevicePath);
		}
	}

	if (bControlDeviceOpen == XFALSE)
	{
		sendMsgHighLevel(
			RHI_EXTAFTER_MSG, 
			RASP_NULL_HANDLE,
			"RaspHighInit:  failed to open all rasp control devices");
		sendMsgHighLevel(
			RHI_FATAL_MSG, 
			RASP_NULL_HANDLE,
			"RaspHighInit:  failed to open all rasp control devices");

		/*
		Send a notification to the MDI that the init process failed.
		*/
		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}

	control_mode = DEMUX_RASP_MODE_RASP_EXCLUSIVE;
	
	if (RHL_IOCTL1(controlHandle, DEMUX_RASP_CONTROL_SET_MODE, &control_mode ) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE, 
			"RaspHighInit:  ioctl(%d, DEMUX_RASP_CONTROL_SET_MODE, %#x (=%#x mode)) returned -1 with errno %d",
			controlHandle,
			&control_mode,
			control_mode,
			errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE, RASP_NULL_HANDLE, 
			"RaspHighInit:  ioctl(%d, DEMUX_RASP_CONTROL_SET_MODE, %#x (=%#x mode)) returned -1 with errno %d",
			controlHandle,
			&control_mode,
			control_mode,
			errno);

		/*
		Send a notification to the MDI that the init process failed.
		*/
		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}

	tsMode = DEMUX_TS_MODE_MPEG;

	/* set TS mode */
	if (RHL_IOCTL1(controlHandle, DEMUX_SET_TS_MODE, &tsMode) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE, 
			"RaspHighInit: ioctl(%d, DEMUX_SET_TS_MODE, %#x (=%#x)) failed with errno = %d.",
			controlHandle,
			&tsMode,
			tsMode,
			errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE, RASP_NULL_HANDLE, 
			"RaspHighInit: ioctl(%d, DEMUX_SET_TS_MODE, %#x (=%#x)) failed with errno = %d.",
			controlHandle,
			&tsMode,
			tsMode,
			errno);

		/*
		Send a notification to the MDI that the init process failed.
		*/
		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}

	sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE, 
					 "RaspHighInit: GetCapabilities.");

	sendMsgHighLevel(
		        RHI_EXTBEFORE_MSG, 
		        RASP_NULL_HANDLE,
		        "RaspHighInit: Before calling open rasp.");

	/*	Using the same raspPath we used above to open the controlHandle	*/
	strcpy(raspDevicePath,raspPath);
	strcat(raspDevicePath,"/rasp");
	if((raspHandle = open(raspDevicePath,  O_RDWR)) == -1)
	{
		if(errno == ENODEV)
		{
			sendMsgHighLevel(
				RHI_EXTAFTER_MSG, 
				RASP_NULL_HANDLE, 
				"RaspHighInit:failed to open %s , the instance doesn't exist : returned status %d",
				raspDevicePath,
				raspHandle);
			sendMsgHighLevel(
				RHI_FATAL_MSG, 
				RASP_NULL_HANDLE, 
				"RaspHighInit:  failed to open %s , returned status =  %d",
				raspDevicePath,
				raspHandle);
		}
		else
		{
			sendMsgHighLevel(
				RHI_EXTAFTER_MSG, 
				RASP_NULL_HANDLE, 
				"RaspHighInit:  failed open \"/dev/nds/demux0/rasp0/rasp\" , returned status =  %d", 
				raspHandle);
			sendMsgHighLevel(
				RHI_FATAL_MSG, 
				RASP_NULL_HANDLE, 
				"RaspHighInit:  failed open \"/dev/nds/demux0/rasp0/rasp\" , returned status =  %d", 
				raspHandle);
		}

		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}

	/* Now that the Rasp Indexer is open, we can close the Control */
	if(RHL_CLOSE(controlHandle) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE, 
					 "RaspHighInit: Failed to close the control device !");
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
					 "RaspHighInit: Failed to close the control device !");

		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}
	/*Now the controlHandle is closed*/
	sendMsgHighLevel(
		RHI_EXTAFTER_MSG, 
		RASP_NULL_HANDLE, 
		"RaspHighInit: After closing control.");

	/* 
		get the capabilities structure version.
		Currently, 3 different structure are defined DemuxRaspCaps, V0 and V1
	*/
	sendMsgHighLevel(
		RHI_EXTBEFORE_MSG, 
		RASP_NULL_HANDLE, 
		"RaspHighInit: Before calling to get capabilities, DEMUX_RASP_GET_CAPS_EX_VERSIONS etc.");
	if ((RHL_IOCTL1 (raspHandle, DEMUX_RASP_GET_CAPS_EX_VERSIONS, &cdiRaspCapsVersion)) == -1)
    {
		sendMsgHighLevel(
			RHI_EXTAFTER_MSG, 
			RASP_NULL_HANDLE, 
			"RaspHighInit: ioctl failed getting capabilities version, perhaps we"
			" need to use the old style - DEMUX_RASP_GET_CAPS.");
		sendMsgHighLevel(
			RHI_WARN_MSG, 
			RASP_NULL_HANDLE, 
			"RaspHighInit: ioctl failed getting capabilities version, perhaps we"
			" need to use the old style - DEMUX_RASP_GET_CAPS.");
	
		/* close is called in getRaspCapsOldVersion */
		xStatus = getRaspCapsOldVersion(raspHandle);
		if (xStatus != XSTATUS_OK)
		{
			return xStatus;
	    }
    }
	else /* DEMUX_RASP_GET_CAPS_EX_VERSIONS has succeeded */
	{
		/* close is called in getRaspCapsNewVersion */
		xStatus = getRaspCapsNewVersion (raspHandle, cdiRaspCapsVersion);
		if (xStatus != XSTATUS_OK)
		{
			return (xStatus);
		}
	}

	sendMsgHighLevel(
		RHI_EXTAFTER_MSG, 
		RASP_NULL_HANDLE, 
		"Some of the rasp capabilities are: supported_events: %#x, clock rate: %#x",
		RaspCapabilities.supported_events,
		RaspCapabilities.event_timer_rate);
	sendMsgHighLevel(
		RHI_DEBUG_MSG, 
		RASP_NULL_HANDLE, 
		"Some of the rasp capabilities are: supported_events: %#x, clock rate: %#x",
		RaspCapabilities.supported_events,
		RaspCapabilities.event_timer_rate);

	if (pRaspCapabilities != NULL)
	{
		*pRaspCapabilities = RaspCapabilities;
	}
	if (pRaspPayloadQueueCapabilities != NULL)
	{
		*pRaspPayloadQueueCapabilities = RaspPayloadQueueCapabilities;
	}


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
	sendMsgHighLevel(
		RHI_EXTBEFORE_MSG, 
		RASP_NULL_HANDLE, 
		"RaspHighInit: Before calling to create pipe");
    if(raspHighPipe(pipeHandles) != XSTATUS_OK)
	{
		sendMsgHighLevel(
			RHI_FATAL_MSG, 
			RASP_NULL_HANDLE, 
			"RaspHighInit:failed creating the internal communication pipe");
		sendMsgHighLevel(
			RHI_FATAL_MSG, 
			RASP_NULL_HANDLE, 
			"RaspHighInit:failed creating the internal communication pipe");

		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}

	sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE, 
					 "RaspHighInit: pipe created!");
	sendMsgHighLevel(RHI_DEBUG_MSG, RASP_NULL_HANDLE, 
					 "RaspHighInit: pipe created!");

	pPipeReadHandle  = &pipeHandles[0];
	pPipeWriteHandle = &pipeHandles[1];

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

/* BEGIN_IRIS_PES_LEVEL_SCRAMBLING */
/* PURPOSE: To support PES level scrambling, increased number of rasp event
 * 5 to 50 to avoid rasp overflow. This will increase raskHigh stack
 * size by 2500 bytes. So increase stack size by 4000 byte when
 * PES scrambling is enabled */
#ifdef XTVSER_FEATURE_PES_LEVEL_SCRAMBLING
    taskStackSize += ADDIONAL_STACK_SIZE_FOR_PES_SCRAMBLING;
#endif
/* END_IRIS_PES_LEVEL_SCRAMBLING */
	if (NDS_OS_CreateProcess("raspHigh",
							 raspHighTask,
							 TASK_PRIORITY,
							 (unsigned long) taskStackSize,
							 (unsigned long) maxBufferedEvents,
							 sizeof(RASP_MSG),
                             &raspTaskProcessHandle) != NDS_OS_STATUS_OK)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE, 
					 "RaspHighInit: NDS_OS_CreateProcess failed with status %u");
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

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							RASP_NULL_HANDLE, 
							RASP_INIT_ID, 
							0,
							0,
							0,
							0,
							0,
							0,
							0));

}

/*===========================================================================*/
XSTATUS RaspOpenDesc (XCONNECTION			connectionHandle,
					  RASP_HIGH_CONTEXT			raspHighConHandle)
{
	return(sendMessageToTask(connectionHandle, 
							raspHighConHandle, 
							RASP_OPEN_DESC_ID, 
							0,
							0,
							0,
							0,
							0,
							0,
							0));
}

/*===========================================================================*/
XSTATUS RaspCloseDesc (RASP_HIGH_CONTEXT			raspHighConHandle)
{
	return(sendMessageToTask(XCON_NOT_KNOWN,  
							raspHighConHandle, 
							RASP_CLOSE_DESC_ID, 
							0,	
							0,
							0,
							0,
							0,
							0,
							0));
}

/*===========================================================================*/
XSTATUS RaspStart	(RASP_HIGH_CONTEXT	         raspHighConHandle,
					 XULONG					     eventMask,
					 RASP_INDEXER_EVENT_TYPE     eventType,
					 RASP_TS_MODE					rspTsMode,
					 RASP_ENCODING_STREAM_TYPE		encType)

{
	uint32_t			            tsMode;

	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle, 
					 "RaspStart: send start message to the task");
	
	tsMode = DEMUX_TS_MODE_MPEG;
	if(rspTsMode == RASP_TS_MODE_MPEG2)
	{
		tsMode = DEMUX_TS_MODE_MPEG;
	}
	else
	{
#ifdef META_SUPPORT_DSS_SYSTEM
		tsMode = DEMUX_TS_MODE_DSS;
#endif
	}

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_START_ID, 
							0,
							eventMask,
							0,
							0,
							eventType,
							tsMode,
							encType));
}


/*===========================================================================*/
XSTATUS RaspStop	(RASP_HIGH_CONTEXT	         raspHighConHandle)
{

	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle, 
					 "RaspStop: send stop message to the task");

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_STOP_ID, 
							0,
							0,
							0,
							0,
							0,
							0,
							0));
}

/*===========================================================================*/
XSTATUS RaspAddPidFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
							 XUSHORT					esPid,
							 XULONG						eventMask,
							 RASP_INDEXER_EVENT_TYPE    eventType)
{
	COMMON_RASP_EVENT				raspEvent;

	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle, 
					 "RaspAddPidFilter: send AddPidFilter message to the task");

	raspEvent.pid				= esPid;
	raspEvent.event_descriptor	= eventMask;

	raspEvent.event_type = eventType;

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_ADD_FILTER_ID, 
							esPid,
							eventMask,
							0,
							0,
							eventType,
							0,
							0));
}

/*===========================================================================*/
XSTATUS RaspAddTpPayloadPidFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
									 	XULONG						esPid,
										XULONG					   pesEventMask,
										XULONG					   esEventMask)
{
	COMMON_RASP_PAYLOAD_EVENT				raspPayloadQueueEvent;

	sendMsgHighLevel (RHI_DEBUG_MSG, raspHighConHandle, 
						"RaspAddTpPayloadPidFilter: send AddTpPayloadPidFilter message to the task");

	raspPayloadQueueEvent.pid = esPid;
	raspPayloadQueueEvent.pesEventDescriptor	= pesEventMask;
	raspPayloadQueueEvent.esEventDescriptor		= esEventMask;

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_ADD_TP_PAYLOAD_FILTER_ID, 
							esPid,
							0,
							pesEventMask,
							esEventMask,
							RASP_EVENT_TYPE,
							0,
							0));
}

/*===========================================================================*/
XSTATUS RaspRemovePidFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
							 XUSHORT					esPid,
							 XULONG						eventMask,
							 RASP_INDEXER_EVENT_TYPE    eventType)
{
	COMMON_RASP_EVENT			raspEvent;

	raspEvent.pid				= esPid;
	raspEvent.event_descriptor	= eventMask;
	raspEvent.event_type		= eventType;

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_REMOVE_FILTER_ID, 
							esPid,
							eventMask,
							0,
							0,
							eventType,
							0,
							0));
}

/*===========================================================================*/
XSTATUS RaspRemoveTpPayloadPidFilter	(RASP_HIGH_CONTEXT	        raspHighConHandle,
							 				XULONG						esPid,
											XULONG					   	pesEventMask,
											XULONG					   	esEventMask)

{
	COMMON_RASP_PAYLOAD_EVENT				raspPayloadQueueEvent;

	raspPayloadQueueEvent.pid					= esPid;
	raspPayloadQueueEvent.pesEventDescriptor	= pesEventMask;
	raspPayloadQueueEvent.esEventDescriptor		= esEventMask;

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_REMOVE_TP_PAYLOAD_FILTER_ID, 
							esPid,
							0,
							pesEventMask,
							esEventMask,
							0,
							0,
							0));
}

/*===========================================================================*/
XSTATUS MwRaspReqOwnership (RASP_HIGH_CONTEXT	raspHighConHandle,
							int					device,
							XULONG              allocatedDeviceId)

{

	RASP_DESCRIPTOR		   *pRaspDesc;
	XSTATUS					status;
		
	pRaspDesc = NULL;
	status = XSTATUS_OK;

	if (allocatedDeviceId == -1)
	{
		status = XSTATUS_ERROR;
	}

	else if(device != DEVICE_DEMUX_RASP)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle,  "MwRaspReqOwnership : non desired device ownership. ");
		status = XSTATUS_ERROR;
	}

	else
	{
		if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
		{
		if(pRaspDesc->raspId != allocatedDeviceId)
		{
				sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
									"MwRaspReqOwnership: rasp id conflict (Rasp Con %u) !",
									raspHighConHandle);

				status = XSTATUS_ERROR;
			}

		}
		else
		{
			sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
							"MwRaspReqOwnership: Can't get the RASP Descriptor for XConnection %u!",
							 raspHighConHandle);

			status = XSTATUS_ERROR;

		}
	}
	if (NULL != pRaspDesc)
	{
		sendMessageToTask(pRaspDesc->connectionHandle, 
							raspHighConHandle, 
							(status == XSTATUS_ERROR)? RASP_OWNERSHIP_FAILURE_ID : RASP_OWNERSHIP_SUCCESS_ID, 
							0,
							0,
							0,
							0,
							0,
							0,
							0);
	}
	else
	{
		sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_OWNERSHIP_FAILURE_ID, 
							0,
							0,
							0,
							0,
							0,
							0,
							0);
	}
	return status;
}

/*===========================================================================*/
XSTATUS MwRaspPrint(RHI_NOTIFY_ID               notifyId,
					RASP_HIGH_CONTEXT			raspHighConHandle,
					const char			        *formatString, ...)
{
	XSTATUS					status;
	char					printBuffer[MAX_PRINT_BUFFER];
	va_list					list;

	status = XSTATUS_OK;

	va_start(list, formatString);
	if (vsprintf(printBuffer, formatString, list) < 0)
	{
		notifyId = RHI_ERROR_MSG;
		strcpy(printBuffer,"MwRaspPrint: vsprintf has been failed!!!");
		status = XSTATUS_ERROR;
	}
	
	va_end(list);
	
	sendMsgHighLevel(notifyId, raspHighConHandle,  printBuffer);

	return(status);
}
		
/*===========================================================================*/
XSTATUS MwRaspNotify(RASP_HIGH_CONTEXT		raspHighConHandle,
					 MW_NOTIFY_MSG			msg)
{
        XSTATUS xStatus = XSTATUS_OK;

	switch(msg)
	{
		case INIT_FAILED:
		{
			return(sendMessageToTask(XCON_NOT_KNOWN, 
									raspHighConHandle, 
									RASP_INIT_FAILED_ID, 
									0,
									0,
									0,
									0,
									0,
									0,
									0));
			break;
		}
		case INIT_SUCCEED:
		{
			return(sendMessageToTask(XCON_NOT_KNOWN, 
									raspHighConHandle, 
									RASP_INIT_SUCCEED_ID, 
									0,
									0,
									0,
									0,
									0,
									0,
									0));
			break;
		}
		default:
		{
			sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle,  "MwRaspNotify : unknown message. ");
                        xStatus = XSTATUS_ERROR;
		}
	}

	return(xStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
* errorRecover -- RASP High Level Component task
*
* This function will be called in case of a FATAL error (i.e.: messages RHI_ABORT_DEVICE_FATAL_ERROR,
* RHI_ABORT_INTERNAL_FATAL_ERROR, RHI_ABORT_CANNOT_OPEN, RHI_ABORT_CANNOT_CLOSE will be sent).
* The function will close all the open devices associated with the xconnection, and release all
* the resources allocated to it.
*
* INPUTS
*		connectionHandle - failing xconnection
*
* OUTPUTS
*		XSTATUS_OK if recovered,
*		XSTATUS_ERROR if errors were encountered during recovery
*
******************************************************************************/

static XSTATUS errorRecover (RASP_HIGH_CONTEXT	        raspHighConHandle)
{

	RASP_DESCRIPTOR *pRaspDesc;
	XSTATUS status = XSTATUS_OK;

	if((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		if (pRaspDesc->controlHandle != -1)
		{
			if (RHL_CLOSE(pRaspDesc->controlHandle) == -1)
			{
				sendMsgHighLevel(RHI_ABORT_CANNOT_CLOSE, pRaspDesc->connectionHandle, 
					"errorRecovery: failed to close control device %d", pRaspDesc->controlHandle);
				status = XSTATUS_ERROR;
			}
			pRaspDesc->controlHandle = -1;
		}

		if (pRaspDesc->deviceHandle != -1)
		{
			if (RHL_CLOSE(pRaspDesc->deviceHandle) == -1)
			{
				sendMsgHighLevel(RHI_ABORT_CANNOT_CLOSE, pRaspDesc->connectionHandle, 
					"errorRecovery: failed to close rasp device %d", pRaspDesc->deviceHandle);
				status = XSTATUS_ERROR;
			}
			pRaspDesc->deviceHandle = -1;
		}

		if (pRaspDesc->raspId != -1)
		{
            if (releaseDevice(pRaspDesc->connectionHandle, pRaspDesc->raspHighConHandle, DEVICE_DEMUX_RASP, pRaspDesc->raspId) != XSTATUS_OK)
			{
				sendMsgHighLevel(RHI_ABORT_CANNOT_CLOSE, pRaspDesc->connectionHandle, 
					"errorRecovery: failed to release rasp %d", pRaspDesc->raspId);
				status = XSTATUS_ERROR;
			}
			pRaspDesc->raspId = -1;
		}
		pRaspDesc->descState = DESC_CLOSED;
	}
	return status;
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
static void raspHighTask	(void		   *dummy)
{
	int						creationComplete;
	int                     raspUnits;
	int                     pollListLength;
	int                     continueReading;
	int                     i;
	int                     number_of_bytes_read;
	int						status;
	int						saveErrno;
	RASP_MSG				raspMsg;
	COMMON_RASP_EVENT       raspEventStruct;
	COMMON_RASP_PAYLOAD_EVENT	raspPayloadQueueEventStruct;
	DemuxRaspDataBlock      cdiRaspEvent[RASP_MAX_READ_EVENTS];
	DemuxRaspTPPayloadDataBlockV0	cdiRaspTpPayloadEvent[RASP_MAX_READ_EVENTS];
	DemuxRaspDataBlock		*pCdiRaspEvent;
	DemuxRaspTPPayloadDataBlockV0		*pCdiRaspTpPayloadEvent;
	DemuxRaspRead           cdiRaspRead;
	DemuxRaspTPPayloadRead  cdiRaspTpPayloadRead;
	DemuxRaspIndexerDataBlock  cdiIndexerEvent;
	DemuxRaspIndexerRead       cdiIndexerRead;
	unsigned int			raspEventsProcessed;
	unsigned int			raspTpPayloadEventsProcessed;

	XBOOL					bMoreHeaderEventsToRead;
	XBOOL					bMorePayloadEventsToRead;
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

		sendMsgHighLevel(RHI_DEBUG_ALL_MSG, RASP_NULL_HANDLE, 
						"raspHighTask: device handles in the poll list: ");

		for(i = 0; i < pollListLength-1 ; i++)
		{
			sendMsgHighLevel(
				RHI_DEBUG_ALL_MSG, 
				RASP_NULL_HANDLE, 
				"raspHighTask: the device handle no %d in the poll list is :%d",
				i, 
				pollList[i].fd);
		}

		sendMsgHighLevel(
			RHI_DEBUG_ALL_MSG, 
			RASP_NULL_HANDLE, 
			"raspHighTask: the internal pipe handle in the poll list is :%d",
			pollList[pollListLength-1].fd);

		/*
		  wait for an event.
		  if poll failed exit from the while
		*/

		sendMsgHighLevel(RHI_DEBUG_ALL_MSG, RASP_NULL_HANDLE, 
					 "RASP High Level task wait for message ...");

		if(RHL_POLL(pollList,pollListLength,-1) == -1)
		{
			saveErrno = errno;
 
			if (saveErrno == EINTR)
			{
				continue;
			}
			
			sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
					"RaspHighTask : poll function failed. errno %d", saveErrno);

			if (saveErrno == EBADF) /* the only thing we can handle */
			{
				/* iterate through all the file descriptors and look for the bad ones.
					Abort the recordings with bad file descriptors */
				for (i=0; i< pollListLength-1; i++)
				{
					if (pollList[i].revents & POLLNVAL) /* bad one */
					{
						raspUnits = pollUnitRaspID[i];

						sendMsgHighLevel(RHI_ABORT_IO_ERROR, raspDescriptors[raspUnits].raspHighConHandle, 
							"raspHighTask: RASP Low Level poll failed - BAD file descriptor %d on Rasp Con %#x!",
							pollList[i].fd,
							raspDescriptors[raspUnits].raspHighConHandle);
#ifdef META_SPECIAL
						MetaDebug(raspDescriptors[raspUnits].connectionHandle, E_DSN_RASP_POLL_FAILED, NULL, pollList[i].fd);
#endif

						/* delete the current info from the poll list */
						pollList[i] = pollList[pollListLength - 1];
						pollListLength--;

						/*
						  Invalidate the device handle of the RASP.
						  We shouldn't use it, not even close it.
						*/
						raspDescriptors[raspUnits].deviceHandle = -1;
					}

				}
			}
			NDS_OS_Time_Delay(NDS_OS_Time_Tick_Per_Sec()/10); /* give a chance for a context switch */
			continue;

		}

		sendMsgHighLevel(RHI_DEBUG_ALL_MSG, RASP_NULL_HANDLE, 
					 "RASP High Level task got a message: the poll wakes up.");
		/*
		  check out if a rasp event arrived from one of the rasp devices
		*/
		for(i = 0; i < pollListLength-1 ; i++)
		{
			/* get the current rasp context index */
			raspUnits = pollUnitRaspID[i];

			/*
			  Check for error conditions.
			  revents can be POLLNVAL only if poll returns EBADF.
			*/
			if (pollList[i].revents & (POLLERR | POLLHUP))
			{
				sendMsgHighLevel(RHI_ABORT_IO_ERROR, raspDescriptors[raspUnits].raspHighConHandle, 
					"raspHighTask: RASP Low Level poll failed with error events %#x on fd %d and Rasp Con %#x!",
					pollList[i].revents,
					pollList[i].fd,
					raspDescriptors[raspUnits].raspHighConHandle);
#ifdef META_SPECIAL
				MetaDebug(raspDescriptors[raspUnits].connectionHandle, E_DSN_RASP_POLL_FAILED, NULL, pollList[i].fd);
#endif
			}
			/*  If a rasp event arrived */
			else if (pollList[i].revents == POLLPRI)
			{
				/* get rasp event */
				raspEvent = 0;
				if (RHL_IOCTL1 (pollList[i].fd, DEMUX_RASP_GET_EVENTS, &raspEvent) == -1)
    			{
					sendMsgHighLevel(RHI_FATAL_MSG, raspDescriptors[raspUnits].raspHighConHandle, 
						"RaspHighTask : get Rasp events failed for device Handle fd = %#x. ",pollList[i].fd);

    			}
				else
				{
        			sendMsgHighLevel(RHI_DEBUG_ALL_MSG, raspDescriptors[raspUnits].raspHighConHandle, 
						"RaspHighTask : get Rasp events fd = %#x for events %#x",pollList[i].fd, raspEvent);
				}

				if (	(raspEvent & DEMUX_RASP_EVENT_OVERFLOW)
					|| 	(raspEvent & DEMUX_RASP_EVENT_TP_PAYLOAD_OVERFLOW)
					)
				{
					sendMsgHighLevel(RHI_OVERFLOW, raspDescriptors[raspUnits].raspHighConHandle, 
									 "raspHighTask: RASP Low Level reported overflow on %s queue on  XConnection %u (Rasp Con %#x)!",
									(raspEvent & DEMUX_RASP_EVENT_OVERFLOW)?((raspEvent & DEMUX_RASP_EVENT_TP_PAYLOAD_OVERFLOW)?"both":"Header"):"payload",
									 raspDescriptors[raspUnits].connectionHandle,
									 raspDescriptors[raspUnits].raspHighConHandle);
#ifdef META_SPECIAL
					MetaDebug(raspDescriptors[raspUnits].connectionHandle, E_DSN_RASP_OVERFLOW, NULL, raspDescriptors[raspUnits].raspId);
#endif
				}
				/* read few events from each queue, till both (header and payload) queues are empty
					read alternately from the queue in order to give the queues (at meta_rsp) the option to get empty, 
					since getting data in one queue helps releasing events from the other queue at meta_rsp */
				bMoreHeaderEventsToRead		= XTRUE;
				bMorePayloadEventsToRead	= XTRUE;
				do
				{
					/* If there is at least one event from the rasp on the Header queue */
					if ((bMoreHeaderEventsToRead == XTRUE) && (raspEvent & DEMUX_RASP_EVENT_THRESHOLD_REACHED))
				    {
					    if(raspDescriptors[raspUnits].raspModeRequested == RASP_EXCLUSIVE_MODE)
					    {
						    cdiRaspRead.numDataBlocksToRead = RASP_MAX_READ_EVENTS;
						    cdiRaspRead.dataBlocks = (DemuxRaspDataBlock *)(&cdiRaspEvent);/*the casting is for compilers that warn about incompatible types*/
    
						    if (RHL_IOCTL1 (pollList[i].fd, DEMUX_RASP_READ, &cdiRaspRead) == -1)
						    {
							    sendMsgHighLevel(RHI_FATAL_MSG, raspDescriptors[raspUnits].raspHighConHandle, 
								    "RaspHighTask : read Rasp event failed for device Handle fd = %#x. ",pollList[i].fd);
    
							    cdiRaspRead.numDataBlocksReturned = 0;
    #ifdef META_SPECIAL
							    MetaDebug(raspDescriptors[raspUnits].connectionHandle, E_DSN_RASP_DEMUX_READ_FAILED, NULL, pollList[i].fd);
    #endif
						    }
    
						    if (cdiRaspRead.numDataBlocksReturned < RASP_MAX_READ_EVENTS)
						    {
							    bMoreHeaderEventsToRead = XFALSE;
						    }
							    
						    raspEventsProcessed = 0;
						    while (raspEventsProcessed < cdiRaspRead.numDataBlocksReturned)
						    {
							    pCdiRaspEvent = &cdiRaspEvent[raspEventsProcessed];
    
							    /* prepare the rasp event structure for the call back function */
    
							    raspEventStruct.event_descriptor = pCdiRaspEvent->eventDescriptor;
							    raspEventStruct.pid              = (XUSHORT)pCdiRaspEvent->tpid;
							    raspEventStruct.timer            = pCdiRaspEvent->timer;
    						    raspEventStruct.PCR              = pCdiRaspEvent->streamClock;
							    raspEventStruct.event_type       = RASP_EVENT_TYPE;
    
							    convertPacketNumber(pCdiRaspEvent->packetNumber, &(raspEventStruct.packet_number));
    
							    processRaspEvent(raspDescriptors[raspUnits].raspHighConHandle, &raspEventStruct,pCdiRaspEvent);
    
							    raspEventsProcessed++;
						    }
					    }
					    else /* Indexer mode */
					    {
						    /* read all events from rasp */
						    continueReading = 1;
						    raspUnits = pollUnitRaspID[i];
						    while (continueReading)
						    {
							    /* read 1 event at a time */
							    cdiIndexerRead.numDataBlocksToRead = 1;
							    cdiIndexerRead.dataBlocks = &cdiIndexerEvent;
    
							    if (RHL_IOCTL1 (pollList[i].fd, DEMUX_RASP_INDEXER_READ, &cdiIndexerRead) == -1)
    						    {
								    sendMsgHighLevel(RHI_FATAL_MSG, raspDescriptors[raspUnits].raspHighConHandle, 
									    "RaspHighTask : read Indexer event failed for device Handle fd = %#x. ",pollList[i].fd);
    
								    cdiIndexerRead.numDataBlocksReturned = 0;
    						    }
							    if ( cdiIndexerRead.numDataBlocksReturned > 0)
							    {
								    /* prepare the rasp event structure for the call back function */
								    raspEventStruct.event_descriptor = cdiIndexerEvent.eventDescriptor;
								    raspEventStruct.pid              = (XUSHORT)cdiIndexerEvent.tpid;
    							    raspEventStruct.timer            = cdiIndexerEvent.timer;
    							    raspEventStruct.PCR				 = 0;
								    raspEventStruct.event_type			 = INDEXER_EVENT_TYPE;
    
								    convertPacketNumber(cdiIndexerEvent.packetNumber, &(raspEventStruct.packet_number));
    
								    processIndexerEvent(raspDescriptors[raspUnits].raspHighConHandle, &raspEventStruct);
							    }
							    else
							    {
								    continueReading = 0;
							    }
						    }/* end of while */
					    } /* end of else*/
				    }
					else
					{
						bMoreHeaderEventsToRead = XFALSE;
					}
    
				    /* If there is at least one event from the rasp on the Payload queue */
				    if ((bMorePayloadEventsToRead==XTRUE) && (raspEvent & DEMUX_RASP_EVENT_TP_PAYLOAD_THRESHOLD_REACHED))
				    {
					    sendMsgHighLevel (RHI_DEBUG_ALL_MSG, raspDescriptors[raspUnits].raspHighConHandle, 
						    "RaspHighTask : poll got DEMUX_RASP_EVENT_TP_PAYLOAD_THRESHOLD_REACHED");
					    /* No need to check if it is RASP_EXCLUSIVE mode, as that is the only working mode with payload queue */
					    cdiRaspTpPayloadRead.numDataBlocksToRead = RASP_MAX_READ_EVENTS;
					    cdiRaspTpPayloadRead.dataBlocks = (DemuxRaspTPPayloadDataBlockV0 *)(&cdiRaspTpPayloadEvent);/*the casting is for compilers that warn about incompatible types*/
    
					    if (RHL_IOCTL1 (pollList[i].fd, DEMUX_RASP_TP_PAYLOAD_READ, &cdiRaspTpPayloadRead) == -1)
					    {
						    sendMsgHighLevel  (RHI_FATAL_MSG, raspDescriptors[raspUnits].raspHighConHandle, 
							    "RaspHighTask : read Rasp tp payload event failed for device Handle fd = %#x. ",pollList[i].fd);
    
						    cdiRaspTpPayloadRead.numDataBlocksReturned = 0;
    #ifdef META_SPECIAL
						    MetaDebug(raspDescriptors[raspUnits].connectionHandle, E_DSN_RASP_DEMUX_READ_FAILED, NULL, pollList[i].fd);
    #endif
					    }
    
					    if (cdiRaspTpPayloadRead.numDataBlocksReturned < RASP_MAX_READ_EVENTS)
					    {
						    bMorePayloadEventsToRead = XFALSE;
					    }
    
					    raspTpPayloadEventsProcessed = 0;
					    sendMsgHighLevel  (RHI_DEBUG_ALL_MSG, raspDescriptors[raspUnits].raspHighConHandle, 
						    "RaspHighTask : poll got %d data blocks returned", 
						    cdiRaspTpPayloadRead.numDataBlocksReturned);
					    while (raspTpPayloadEventsProcessed < cdiRaspTpPayloadRead.numDataBlocksReturned)
					    {
						    pCdiRaspTpPayloadEvent = &cdiRaspTpPayloadEvent[raspTpPayloadEventsProcessed];
    
						    /* prepare the rasp event structure for the call back function */
    
						    raspPayloadQueueEventStruct.pesEventDescriptor 	= pCdiRaspTpPayloadEvent->pesEventDescriptor;
						    raspPayloadQueueEventStruct.esEventDescriptor 	= pCdiRaspTpPayloadEvent->esEventDescriptor;
						    raspPayloadQueueEventStruct.pid			 		= pCdiRaspTpPayloadEvent->tpid;
						    raspPayloadQueueEventStruct.timer 			 	= pCdiRaspTpPayloadEvent->timer;
						    XI64SetLong(&(raspPayloadQueueEventStruct.pts), (XLONG)(pCdiRaspTpPayloadEvent->pts.high), pCdiRaspTpPayloadEvent->pts.low);
						    raspPayloadQueueEventStruct.picType		 		= pCdiRaspTpPayloadEvent->pictureType;
    
						    convertPacketNumber(pCdiRaspTpPayloadEvent->packetNumber, &(raspPayloadQueueEventStruct.packet_number));
    
						    processRaspTpPayloadEvent(raspDescriptors[raspUnits].raspHighConHandle, &raspPayloadQueueEventStruct);
    
						    raspTpPayloadEventsProcessed++;
					    }
				    }/* end of if */
					else
					{
						bMorePayloadEventsToRead = XFALSE;
					}
				} while ((bMorePayloadEventsToRead == XTRUE) || (bMoreHeaderEventsToRead == XTRUE));
			}/* end of if */
		} /* end of for */

		/* If there is a message in the internal pipe .
		   Read it!
		*/
		if (pollList[pollListLength-1].revents == POLLIN)
		{
			/* read file to reset */
			number_of_bytes_read = read(*pPipeReadHandle, &raspMsg, sizeof(raspMsg));
			if(number_of_bytes_read != sizeof(raspMsg))
			{
				sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
								"RaspHighTask : failed read internal event from the internal pipe. %u read / %u requested",
								number_of_bytes_read,
								sizeof(raspMsg));
			}

			switch (raspMsg.msgId)
			{
			case RASP_INIT_ID:
				RHL_INIT();
				if (RaspMwInit() != XSTATUS_OK)
				{
					/*
					Send a notification to the MDI that the init process failed.
					*/
					(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);
				}
				break;
			case RASP_OPEN_DESC_ID:
				allocRaspDesc(raspMsg.connectionHandle, raspMsg.raspHighConHandle);
				break;
			case RASP_CLOSE_DESC_ID:
				releaseRaspDesc(raspMsg.raspHighConHandle);
				break;
			case RASP_START_ID:

				if (raspStart(raspMsg.raspHighConHandle, 
								raspMsg.event_descriptor, 
								raspMsg.event_type, 
								raspMsg.tsMode,
								raspMsg.encType) != XSTATUS_OK)
				{
					errorRecover(raspMsg.connectionHandle);
				}
				break;
			case RASP_STOP_ID:

				status = raspStop(raspMsg.raspHighConHandle);
/*
				Send a notification that we're done, and reset the RASP.
*/
				
				if (status == XSTATUS_OK)
				{
					(*fnHighNotifyOther) (raspMsg.connectionHandle, RHI_STOPPED_ID, 0, NULL);
				}
				else
				{
					(*fnHighNotifyOther) (raspMsg.connectionHandle, RHI_CANNOT_STOP, 0, NULL);
				}
				break;
			case RASP_ADD_FILTER_ID:
				raspAddFilter(raspMsg.raspHighConHandle, raspMsg.pid, raspMsg.event_descriptor,
					          raspMsg.event_type);
				break;
			case RASP_ADD_TP_PAYLOAD_FILTER_ID:
				raspAddTpPayloadFilter(raspMsg.raspHighConHandle, raspMsg.pid, raspMsg.pesEventDescriptor,
							  raspMsg.esEventDescriptor);
				break;
			case RASP_REMOVE_FILTER_ID:
				raspRemoveFilter(raspMsg.raspHighConHandle, raspMsg.pid, raspMsg.event_descriptor,
								 raspMsg.event_type);
				break;
			case RASP_REMOVE_TP_PAYLOAD_FILTER_ID:
				raspRemoveTpPayloadFilter(raspMsg.raspHighConHandle, raspMsg.pid,  raspMsg.pesEventDescriptor,
							  raspMsg.esEventDescriptor);
			break;
			case RASP_STATUS_ID:

				printStat(raspMsg.raspHighConHandle, raspMsg.event_descriptor);
				break;
			case RASP_OWNERSHIP_SUCCESS_ID:
				if (raspFinishStart	(raspMsg.raspHighConHandle) != XSTATUS_OK)
				{
					errorRecover(raspMsg.connectionHandle);
				}
				break;
			case RASP_OWNERSHIP_FAILURE_ID:
				sendMsgHighLevel(RHI_ABORT_CANNOT_OWN, raspMsg.connectionHandle, 
							 "raspHighTask: Failed get ownership for XConnection %u!",
							  raspMsg.connectionHandle);
				/* deallocate descriptor, if was allocated */
				errorRecover(raspMsg.connectionHandle);
				break;
			case RASP_INIT_FAILED_ID:
				/*
				Send a notification to the MDI that the init process failed.
				*/
				(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);
				break;
			case RASP_INIT_SUCCEED_ID:
				/*
				Send a notification to the MDI that the init process succeed.
				*/
				(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_SUCCEED, 0, NULL);
				break;
			default:
				sendMsgHighLevel(RHI_FATAL_MSG, raspMsg.raspHighConHandle, 
								 "raspHighTask: invalid message id=%u; xcon=%u, rasp con=%#x, pid=%u, mask=%#x!",
								 raspMsg.msgId,
								 raspMsg.connectionHandle,
								 raspMsg.raspHighConHandle,
								 raspMsg.pid,
								 raspMsg.event_descriptor);
				break;
			} /* switch */
		}/*if (pollList[pollListLength-1].revents == POLLIN)*/
	}/* while creationComplete*/
	/*
	  An error occurred, and we can't continue.  Just wait forever.
	 */
	while (1)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
						 "raspHighTask: Aborting main loop!");
#ifdef META_SPECIAL
		MetaDebug(MDI_XCONNECTION_INVALID, E_DSN_RASP_TASK_FAILED, NULL, 0);
#endif
		NDS_OS_Time_Delay(0xFFFFFFFF);	/* this is 2^32-1, the max value of unsigned long (decimal: 4294967295) */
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
 *		raspHighConHandle		the rasp high context handle
 *		eventMask				bit mask of PID-independent events to be filtered
 *
 * OUTPUTS
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS raspStart	(XCONNECTION			     raspHighConHandle,
							 XULONG					     eventMask,
							 RASP_INDEXER_EVENT_TYPE     eventType,
							 uint32_t						tsMode,
							 RASP_ENCODING_STREAM_TYPE		encType)
{

	RASP_DESCRIPTOR		     *pRaspDesc;


	/*
	  Get an RASP Descriptor for the specified Rasp high context handle.  
	  If it's already started, return an error.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		if (pRaspDesc->descState == DESC_RUNNING)
		{
			sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
							 "raspStart: Rasp con %#x already start!",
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
						 "raspStart: a descriptor has to be already opened for Rasp context %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
	}

	/*
		set the TS_MODE
	*/
	pRaspDesc->tsMode = tsMode;
	pRaspDesc->encType = encType;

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
			sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle, 
					 "raspAddFilter: Unknown event type: %d ",
					  eventType);
			return(XSTATUS_ERROR);
		}
	}
	else
	{
		if((pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE && eventType == INDEXER_EVENT_TYPE) ||
		   (pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE && eventType == RASP_EVENT_TYPE) )
		{
			sendMsgHighLevel(RHI_ABORT_INTERNAL_ERROR, raspHighConHandle, 
							 "raspAddFilter: The event type requested (%s) doesn't match to the previous requested (%s)",
							 RASP_INDEXER_EVENT_TYPE_STR[eventType],
							 RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested]);
			return(XSTATUS_ERROR);
		}
	}

    /* Set the independent pid events */
	pRaspDesc->independentPidEvents = eventMask;

	if(getDeviceInfo(pRaspDesc->connectionHandle, raspHighConHandle, DEVICE_DEMUX_RASP , &(pRaspDesc->raspId), pRaspDesc->raspName) != XSTATUS_OK)
	{
        sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->connectionHandle, 
			"raspStart: getDeviceInfo(xcon %d, DEVICE_DEMUX_RASP) returned FAILURE.",
			pRaspDesc->connectionHandle);
		return(XSTATUS_ERROR);
	}

	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStart: getDeviceInfo about the RASP for XConnection %u, Rasp con %#x : Id = %d , Name = %s!",
							  pRaspDesc->connectionHandle,
							  pRaspDesc->raspHighConHandle,
							  pRaspDesc->raspId,
							  pRaspDesc->raspName);


	if(getDeviceOwnership(pRaspDesc->connectionHandle, raspHighConHandle, DEVICE_DEMUX_RASP, pRaspDesc->raspId) != XSTATUS_OK)
	{
        sendMsgHighLevel(RHI_ABORT_CANNOT_OWN, pRaspDesc->raspHighConHandle, 
			"raspStart: getDeviceOwnership(%d, DEVICE_DEMIX_RASP, %d) returned FAILURE.",
			pRaspDesc->connectionHandle,
			pRaspDesc->raspId);
		return(XSTATUS_ERROR);
	}

	return(XSTATUS_OK);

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
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS raspFinishStart	(XCONNECTION			raspHighConHandle)
{

	RASP_DESCRIPTOR		     *pRaspDesc;
	RASP_TPID_DESCRIPTOR     *pPidFilter;
	RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR	*pPayloadQueuePidFilter;
	DemuxRaspConfiguration   configureParams;
	DemuxRaspTPPayloadConfiguration configurePayloadQueueParams;
	int						 raspHandle;

    XULONG                   remuxId;
	char                     remuxName[NDS_MAX_DEV_LENGTH];
	char                     controlDeviceName[NDS_MAX_DEV_LENGTH];
    uint32_t                 modes;
    uint32_t				 control_mode;

	XSTATUS                  xStatus;
	XULONG					eventsToSubscribe;

	RASP_ADDITIONAL_INFO_FOR_CALLBACK extraInfo;

	eventsToSubscribe = 0;
	remuxName[0] = 0;
	/*
	  Get an RASP Descriptor for the specified Rasp context.  If it's already started,
	  return an error.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		if (pRaspDesc->descState == DESC_RUNNING)
		{
			sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
							 "raspFinishStart: XConnection %u, Rasp con %#x already start!",
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle);
			return(XSTATUS_ERROR);
		}
	}
	else
	{
			sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
							 "raspFinishStart: a descriptor has to be already opened for Rasp context %#x!",
							 pRaspDesc->raspHighConHandle);
			return(XSTATUS_ERROR);
	}

	/* Open the control device and get its capabilities */

	strcpy(controlDeviceName,pRaspDesc->raspName);
	strcat(controlDeviceName,"/control");

	sendMsgHighLevel(
		RHI_EXTBEFORE_MSG, 
		RASP_NULL_HANDLE, 
		"raspFinishStart: Before calling to open control.");
	if((pRaspDesc->controlHandle = RHL_OPEN(controlDeviceName, O_RDWR)) == -1)
	{

		sendMsgHighLevel(
			RHI_EXTAFTER_MSG, 
			pRaspDesc->raspHighConHandle, 
			"raspFinishStart:  failed open %s , returned status =  %d",
			controlDeviceName,pRaspDesc->controlHandle);
		sendMsgHighLevel(
			RHI_ABORT_DEVICE_FATAL_ERROR, 
			pRaspDesc->raspHighConHandle, 
			"raspFinishStart:  failed open %s , returned status =  %d",
			controlDeviceName,pRaspDesc->controlHandle);

		return(XSTATUS_ERROR);
	}

	RHL_IOCTL1(pRaspDesc->controlHandle, DEMUX_RASP_CONTROL_GET_CAPS, &modes);

	/* Set the mode: rasp or indexer */
	if(pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE)
	{
		if ((modes & DEMUX_RASP_MODE_DUAL) || (modes & DEMUX_RASP_MODE_RASP_EXCLUSIVE))
		{
			control_mode = DEMUX_RASP_MODE_RASP_EXCLUSIVE;
			/* Set Control mode */
			if (RHL_IOCTL1(pRaspDesc->controlHandle, DEMUX_RASP_CONTROL_SET_MODE, &control_mode ) == -1)
			{
				sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->connectionHandle, 
					"raspFinishStart:  ioctl(%d, DEMUX_RASP_CONTROL_SET_MODE, %#x (=%#x mode)) returned -1 with errno %d",
					pRaspDesc->controlHandle,
					&control_mode,
					control_mode,
					errno);
				sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE, pRaspDesc->connectionHandle, 
					"raspFinishStart:  ioctl(%d, DEMUX_RASP_CONTROL_SET_MODE, %#x (=%#x mode)) returned -1 with errno %d",
					pRaspDesc->controlHandle,
					&control_mode,
					control_mode,
					errno);

				return(XSTATUS_ERROR);
			}
		}
		else
		{
			sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
							"raspFinishStart:  The requested mode (%s) doesn't match the capabilities of the control device (%d)",
							 RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested],
							 modes);

			return(XSTATUS_ERROR);
		}
	}
	else if(pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE)
	{
		if ((modes & DEMUX_RASP_MODE_DUAL) || (modes & DEMUX_RASP_MODE_INDEXER_EXCLUSIVE))
		{
			control_mode = DEMUX_RASP_MODE_INDEXER_EXCLUSIVE;
			/* Set Control mode */
			if (RHL_IOCTL1(pRaspDesc->controlHandle, DEMUX_RASP_CONTROL_SET_MODE, &control_mode ) == -1)
			{
				sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->connectionHandle, 
					"raspFinishStart:  ioctl(%d, DEMUX_RASP_CONTROL_SET_MODE, %#x (=%#x mode)) returned -1 with errno %d",
						pRaspDesc->controlHandle,
						&control_mode,
						control_mode,
						errno);
				sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE, pRaspDesc->connectionHandle, 
					"raspFinishStart:  ioctl(%d, DEMUX_RASP_CONTROL_SET_MODE, %#x (=%#x mode)) returned -1 with errno %d",
						pRaspDesc->controlHandle,
						&control_mode,
						control_mode,
						errno);

				return(XSTATUS_ERROR);
			}
		}
		else
		{
			sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
							"raspFinishStart:  The requested mode (%s) doesn't match the capabilities of the control device (%d)",
							 RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested],
							 modes);

			return(XSTATUS_ERROR);
		}
	}
	else
	{
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
						"raspFinishStart:  The requested mode is unknown (%d). Impossible to set it.",
						 pRaspDesc->raspModeRequested);

		return(XSTATUS_ERROR);
	}

	/* set TS mode */
	if (RHL_IOCTL1(pRaspDesc->controlHandle, DEMUX_SET_TS_MODE, &pRaspDesc->tsMode ) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->connectionHandle, 
			"raspFinishStart: ioctl(%d, DEMUX_SET_TS_MODE, %#x (=%#x)) failed with errno = %d.",
			pRaspDesc->controlHandle,
			&pRaspDesc->tsMode,
			pRaspDesc->tsMode,
			errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE, pRaspDesc->connectionHandle, 
			"raspFinishStart: ioctl(%d, DEMUX_SET_TS_MODE, %#x (=%#x)) failed with errno = %d.",
			pRaspDesc->controlHandle,
			&pRaspDesc->tsMode,
			pRaspDesc->tsMode,
			errno);

		return(XSTATUS_ERROR);
	}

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
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
						"raspFinishStart:  The requested mode is unknown (%d). Impossible to open the appropriate device.",
						 pRaspDesc->raspModeRequested);
		return(XSTATUS_ERROR);
	}

	if((raspHandle = RHL_OPEN(pRaspDesc->raspName,  O_RDWR)) == -1)
	{
		sendMsgHighLevel(
			RHI_ABORT_CANNOT_OPEN, 
			pRaspDesc->raspHighConHandle, 
			"raspFinishStart:  failed open %s , errno =  %d",
			pRaspDesc->raspName, 
			errno);
		sendMsgHighLevel(
			RHI_EXTAFTER_MSG, 
			pRaspDesc->raspHighConHandle, 
			"raspFinishStart:  failed open %s , errno =  %d",
			pRaspDesc->raspName, 
			errno);
		return(XSTATUS_ERROR);
	}

	pRaspDesc->deviceHandle = raspHandle;

	/* Now that the Rasp / Indexer is open, we can close the Control */
	if(RHL_CLOSE(pRaspDesc->controlHandle) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
					 "raspFinishStart: Failed to close the control device(fd = %u ,XCon %u) errno = %d !",
					 pRaspDesc->controlHandle,
					 pRaspDesc->connectionHandle,
					 errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CLOSE, pRaspDesc->raspHighConHandle, 
					 "raspFinishStart: Failed to close the control device(fd = %u ,XCon %u) errno = %d !",
					 pRaspDesc->controlHandle,
					 pRaspDesc->connectionHandle,
					 errno);
		return(XSTATUS_ERROR);
	}

    pRaspDesc->controlHandle = -1;

	/*
	  We have an Unstarted Descriptor. attached the rasp to a remux.
	  First of all , find the remuxID and then attache it.
	*/

	if (getDeviceInfo(pRaspDesc->connectionHandle, pRaspDesc->raspHighConHandle,  DEVICE_DEMUX_REMUX , &remuxId,remuxName) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->connectionHandle, 
			"raspFinishStart: getDeviceInfo(%d, DEVICE_DEMUX_REMUX) failed !",
			pRaspDesc->connectionHandle);
		return(XSTATUS_ERROR);
	}

	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
							 "raspFinishStart: getDeviceInfo about the REMUX for XConnection %u (Rasp con %#x) : Id = %d , Name = %s!",
							  pRaspDesc->connectionHandle,
							  pRaspDesc->raspHighConHandle,
							  remuxId,
							  remuxName);

	if( RHL_IOCTL1I( pRaspDesc->deviceHandle, DEMUX_RASP_ATTACH_REMUX, remuxId) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
			"raspFinishStart: Failed attach RASP(fd = %d) to REMUX(Id = %d)for XConnection %u, errno : %d!",
			 pRaspDesc->deviceHandle,
			 remuxId,
			 pRaspDesc->connectionHandle,
			 errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_ATTACH, pRaspDesc->raspHighConHandle, 
			"raspFinishStart: Failed attach RASP(fd = %d) to REMUX(Id = %d)for XConnection %u, errno : %d!",
			 pRaspDesc->deviceHandle,
			 remuxId,
			 pRaspDesc->connectionHandle,
			 errno);

		return(XSTATUS_ERROR);
	}

	pRaspDesc->descState = DESC_ATTACHED;

	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
							 "raspFinishStart: Attached RASP(fd = %d) to REMUX(Id = %d)for XConnection %u (Rasp Con %#x)!",
							 pRaspDesc->deviceHandle,
							 remuxId,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle);

#ifdef META_SPECIAL
	MetaDebug(pRaspDesc->connectionHandle, E_DSN_RASP_ATTACHED, NULL, remuxId);
#endif


	/*
		If one queue is being used, only that queue should be configured (and the
		independent events should be configured for that queue).
		If both queues are being used, the header queue must be configured first
		(and the independent events configured on that queue) and only after that the payload queue.
		At this point, all clients who want events have already called addPidFilter (for
		the proper queue from which they want events).
		So here, to know whether to configure one or both queues, check pRaspDesc->pidFilters 
		and pRaspDesc->tpPayloadPidFilters	
	*/
	sendMsgHighLevel  (RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
							 "raspFinishStart: checking which queues to use");
	
	checkWhichQueuesToUse(pRaspDesc, &(pRaspDesc->bUseHeaderQueue), &(pRaspDesc->bUsePayloadQueue));

	sendMsgHighLevel  (RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
							 "bUseHeaderQueue=%s, bUsePayloadQueue=%s",
							(pRaspDesc->bUseHeaderQueue==XTRUE)?"TRUE":"FALSE",
							(pRaspDesc->bUsePayloadQueue==XTRUE)?"TRUE":"FALSE");

	/*
		if checkWhichQueuesToUse returns that both queues are not used,
		that means that nobody registered for pid-specific events.  The general
		(pid-independent) events should be registered on the header queue
	*/
	if (	(pRaspDesc->bUseHeaderQueue == XFALSE)
		&&	(pRaspDesc->bUsePayloadQueue == XFALSE)
		)
	{
		pRaspDesc->bUseHeaderQueue = XTRUE;
	}

	if (pRaspDesc->bUseHeaderQueue == XTRUE)
	{
	/*
	  Configure the RASP to send us events every time that at least 1 is put
	  into the log, with the PID-independent events specified by the caller.
	 */

	configureParams.thresholdType         = DEMUX_RASP_TRIGGER_BY_RASP_DATA;
  	configureParams.raspDataThreshold     = 0;
  	configureParams.timeThreshold         = 0;
  	configureParams.tpidIndependentEvents = pRaspDesc->independentPidEvents;

	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
					 "raspFinishStart: calling DEMUX_RASP_CONFIGURE "
					 "for XConnection %u, with: ",
					 pRaspDesc->connectionHandle);
	
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
					"raspFinishStart: thresholdType=%d, raspDataThreshold=%d, "
					"timeThreshold=%d, tpidIndependentEvents=%#x",
					configureParams.thresholdType,
					configureParams.raspDataThreshold,
					configureParams.timeThreshold,
					configureParams.tpidIndependentEvents);

	if (RHL_IOCTL1(pRaspDesc->deviceHandle, DEMUX_RASP_CONFIGURE, &configureParams) == -1)
    {
    	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
						 "raspFinishStart: Failed configure the RASP(fd = %d) for XConnection %u, errno = %d!",
						 pRaspDesc->deviceHandle,
						 pRaspDesc->connectionHandle,
						 errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE, pRaspDesc->raspHighConHandle, 
						 "raspFinishStart: Failed configure the RASP(fd = %d) for XConnection %u, errno = %d!",
						 pRaspDesc->deviceHandle,
						 pRaspDesc->connectionHandle,
						 errno);

		return(XSTATUS_ERROR);
    }

		eventsToSubscribe = DEMUX_RASP_EVENT_THRESHOLD_REACHED | DEMUX_RASP_EVENT_OVERFLOW ;
	}

	if (pRaspDesc->bUsePayloadQueue == XTRUE)
	{

		/*
		  Configure the RASP to send us events every time that at least 1 is put
		  into the log.
		  If the header queue is not being used, configure this queue with the 
		  PID-independent events specified by the caller.
		 */

		configurePayloadQueueParams.thresholdType         = DEMUX_RASP_TRIGGER_BY_RASP_DATA;
	  	configurePayloadQueueParams.raspDataThreshold     = 0;
	  	configurePayloadQueueParams.timeThreshold         = 0;
	  	configurePayloadQueueParams.tpidIndependentEvents = (pRaspDesc->bUseHeaderQueue == XTRUE)?0:pRaspDesc->independentPidEvents;

		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
						"raspFinishStart: calling DEMUX_RASP_TP_PAYLOAD_CONFIGURE "
						"for XConnection %u, with: ",
						pRaspDesc->connectionHandle);

		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
						"raspFinishStart: thresholdType=%d, raspDataThreshold=%d, "
						"timeThreshold=%d, tpidIndependentEvents=%#x",
						configurePayloadQueueParams.thresholdType,
						configurePayloadQueueParams.raspDataThreshold,
						configurePayloadQueueParams.timeThreshold,
						configurePayloadQueueParams.tpidIndependentEvents);

		if (RHL_IOCTL1(pRaspDesc->deviceHandle, DEMUX_RASP_TP_PAYLOAD_CONFIGURE, &configurePayloadQueueParams) == -1)
	    {
	    	sendMsgHighLevel(RHI_ABORT_CANNOT_CONFIGURE,
							 pRaspDesc->raspHighConHandle, 
								 "raspFinishPrepare: Failed configure the Payload queue of the RASP(fd = %d) for XConnection %u Rasp con %#x, errno = %d!",
								 pRaspDesc->deviceHandle,
								 pRaspDesc->connectionHandle,
								 pRaspDesc->raspHighConHandle,
								 errno);

			return(XSTATUS_ERROR);
	    }

		eventsToSubscribe |= DEMUX_RASP_EVENT_TP_PAYLOAD_THRESHOLD_REACHED | DEMUX_RASP_EVENT_TP_PAYLOAD_OVERFLOW;

	}

	pRaspDesc->descState = DESC_CONFIGURED;

	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
					 "raspFinishStart: Configure the RASP(fd = %d) (xCon=%u,raspCon=%#x,tr=%u,ew=0,tw=0,msk=0x%08x)",
					 pRaspDesc->deviceHandle,
					 pRaspDesc->connectionHandle,
					 pRaspDesc->raspHighConHandle,
					 DEMUX_RASP_TRIGGER_BY_RASP_DATA,
					 pRaspDesc->independentPidEvents);

	/*
	  subscribe for events
	*/

	if (RHL_IOCTL1I (pRaspDesc->deviceHandle, DEMUX_RASP_SUBSCRIBE_EVENTS, eventsToSubscribe) == -1)
    {
        sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
							 "raspFinishStart: Failed subscribe for events on RASP(fd = %d) for XConnection %u, errno = %d!",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CHANGE, pRaspDesc->raspHighConHandle, 
							 "raspFinishStart: Failed subscribe for events on RASP(fd = %d) for XConnection %u, errno = %d!",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 errno);

		return(XSTATUS_ERROR);
    }


	/*
	  Now set the RASP to filter the PIDs as specified by preceding calls to
	  raspAddFilter.
	  First for header queue.
	 */
	for (pPidFilter = &pRaspDesc->pidFilters[0];
		 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
		 pPidFilter++)
	{
		if (pPidFilter->tpid != (XUSHORT)INVALID_TPID)
		{
			pPidFilter->tpMaskID = (uint32_t) (pPidFilter - &pRaspDesc->pidFilters[0]);

			if ((xStatus = setPidFilter(pRaspDesc, pPidFilter)) != XSTATUS_OK)
			{
				sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle, 
					  "raspFinishStart : Fail set PID filter on pid %d, mask, on xconn %d",
					  pPidFilter->tpid,
					  pPidFilter->eventMask,
					  pRaspDesc->connectionHandle);
			}
		}
	}

	/*
	  Now for payload queue.
	 */
	for (pPayloadQueuePidFilter = &pRaspDesc->tpPayloadPidFilters[0];
		 pPayloadQueuePidFilter < &pRaspDesc->tpPayloadPidFilters[MAX_FILTERS_PER_RASP];
		 pPayloadQueuePidFilter++)
	{
		if (pPayloadQueuePidFilter->tpid != (XUSHORT)INVALID_TPID)
		{
			pPayloadQueuePidFilter->tpMaskID = (XULONG) (pPayloadQueuePidFilter - &pRaspDesc->tpPayloadPidFilters[0]);

			if ((xStatus = setTpPayloadPidFilter(pRaspDesc, pPayloadQueuePidFilter)) != XSTATUS_OK)
			{
			       	sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle, "raspFinishPrepare : Fail set PID filter for payload queue");
				return(xStatus);
			}
		}
	}

	if (	(pRaspDesc->bUseHeaderQueue == XTRUE)
		 &&	(pRaspDesc->bUsePayloadQueue == XTRUE)
	   )
	{
		extraInfo.bIsReorderingNeeded = XTRUE;
	}
	else	
	{
		extraInfo.bIsReorderingNeeded = XFALSE;
	}

	sendMsgHighLevel(RHI_DEBUG_MSG,
						pRaspDesc->raspHighConHandle,
						(void *)(&extraInfo), 
						"raspFinishPrepare succeeded");

	/*
	  Start the specified RASP!
	 */

	if(RHL_IOCTL0(pRaspDesc->deviceHandle, DEMUX_RASP_START) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
						 "raspFinishStart: Start Rasp (fd = %d , Xcon = %u) failed, errno = %d!",
						 pRaspDesc->deviceHandle,
						 pRaspDesc->connectionHandle,
						 errno);
		sendMsgHighLevel(RHI_ABORT_CANNOT_CHANGE, pRaspDesc->raspHighConHandle, 
						 "raspFinishStart: Start Rasp (fd = %d , Xcon = %u) failed, errno = %d!",
						 pRaspDesc->deviceHandle,
						 pRaspDesc->connectionHandle,
						 errno);
		return(XSTATUS_ERROR);
	}

	sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
					 "raspFinishStart: Start Rasp (fd = %d , Xcon = %u, Rasp Con = %#x) Succeeded!",
					 pRaspDesc->deviceHandle,
					 pRaspDesc->connectionHandle,
					 pRaspDesc->raspHighConHandle);
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
					 "raspFinishStart: Start Rasp (fd = %d , Xcon = %u, Rasp Con = %#x) Succeeded!",
					 pRaspDesc->deviceHandle,
					 pRaspDesc->connectionHandle,
					 pRaspDesc->raspHighConHandle);


	/*
	  Finally, indicate that the RASP has been started, and return.
	 */

	pRaspDesc->descState = DESC_RUNNING;
#ifdef META_SPECIAL
	MetaDebug(connectionHandle, E_DSN_RASP_RUNNING, NULL, pRaspDesc->raspId);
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
static XSTATUS raspStop	(XCONNECTION			raspHighConHandle)
{
	XSTATUS						xStatus = XSTATUS_OK;
	RASP_DESCRIPTOR			   *pRaspDesc;
	COMMON_RASP_EVENT			dummyRaspEvent;
	COMMON_RASP_PAYLOAD_EVENT	dummyRaspPayloadQueueEvent;
	DemuxRaspTimerTPNumber		lastEvent;
	XBOOL						lastEventFlag;
	XI64                        lastEventTime64;
	XI64                        raspCapsTickRate64;
	XI64                        milli64;
	XI64						dummyRaspEventTimer64;
	XLONG                       tmpHigh;
	XLONG						tmpRaspEventTimer;

	/*
	  Look for a RASP Descriptor with the specified XConnection.  If none,
	  that's an error.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
						 "raspStop: No Descriptor for Rasp Con %#x!",
						 raspHighConHandle);
		xStatus = XSTATUS_ERROR;
	}

	else
	{

		sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle, 
						 "raspStop: start stopping");
		/*
		  We've got a RASP Descriptor with the specified rasp high context.  If it
		  isn't running or stopped, stop it.
		 */
		if ((pRaspDesc->descState != DESC_RUNNING) && (pRaspDesc->descState != DESC_STOPPED))
		{

			if (pRaspDesc->descState >= DESC_ATTACHED)
			{
				if(RHL_CLOSE(pRaspDesc->deviceHandle) == -1)
				{
					sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
								 "raspStop: Failed to close the RASP(fd = %u ,XCon %u, Rasp Con %#x) in state = %u!",
								 pRaspDesc->deviceHandle,
								 pRaspDesc->connectionHandle,
								 pRaspDesc->raspHighConHandle,
								 pRaspDesc->descState);
					sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
								 "raspStop: Failed to close the RASP(fd = %u ,XCon %u, Rasp Con %#x) in state = %u!",
								 pRaspDesc->deviceHandle,
								 pRaspDesc->connectionHandle,
								 pRaspDesc->raspHighConHandle,
								 pRaspDesc->descState);

					xStatus = XSTATUS_ERROR;
				}

				sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
								 "raspStop: RASP(fd = %u ,XCon %u, Rasp Con %#x) in state = %u was closed!",
								 pRaspDesc->deviceHandle,
								 pRaspDesc->connectionHandle,
								 pRaspDesc->raspHighConHandle,
								 pRaspDesc->descState);
			}

		}
		/*
		  If the RASP device in in the Stopped or Running state.
		*/
		else
		{

			if (pRaspDesc->descState == DESC_RUNNING)
			{
				if(RHL_IOCTL0(pRaspDesc->deviceHandle,DEMUX_RASP_STOP) == -1)
				 {
					sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStop: Failed to stop the RASP(fd = %u ,XCon %u, Rasp Con %#x) in state = %u",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState);
					sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStop: Failed to stop the RASP(fd = %u ,XCon %u, Rasp Con %#x) in state = %u",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState);
				 }

			}

			/*
			  The RASP was started.  If no events were received for the
			  recording, that's an error.
			 */
			if (	(pRaspDesc->eventsReceived == 0)
				&&	(pRaspDesc->tpPayloadEventsReceived == 0)
				)
			{
				sendMsgHighLevel(RHI_WARN_MSG, pRaspDesc->raspHighConHandle, 
								 "raspStop: No events received on XConnection %u Rasp Con %#x!",
								 pRaspDesc->connectionHandle,
								 pRaspDesc->raspHighConHandle);
				xStatus = XSTATUS_ERROR;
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
				if(pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE)
				{
				    if(pRaspDesc->bUseHeaderQueue == XTRUE)
				    {
					sendRemainingRaspEventsBeforeStop(pRaspDesc);
				    }
				    if(pRaspDesc->bUsePayloadQueue == XTRUE)
				    {
					sendRemainingRaspPayloadEventsBeforeStop(pRaspDesc);
				    }
				}
				else
				{
					sendRemainingRaspIndexerEventsBeforeStop(pRaspDesc);
				} 

				/*
				  Get the final Timer and Packet Number, and send them as a final event.
				 */
				sendMsgHighLevel(RHI_EXTBEFORE_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStop: Getting Timer And PacketNumber fd = %u",
							 pRaspDesc->deviceHandle);

				if (RHL_IOCTL1(pRaspDesc->deviceHandle, DEMUX_RASP_GET_TIMER_AND_TP_NUMBER, &lastEvent) == -1)
				{
					sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStop: Failed Getting Timer And PacketNumber( fd = %u, Xcon = %u, Rasp Con = %#x, state = %u )!",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState);
					sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStop: Failed Getting Timer And PacketNumber( fd = %u, Xcon = %u, Rasp Con = %#x, state = %u )!",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState);
				}
				else
				{
					sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
									 "raspStop: GetTimerAndTpNumber time in ticks=%u",
									 lastEvent.time);
					sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
						"raspStop: GetTimerAndTpNumber pktNum %#x %#x %#x %#x %#x %#x %#x %#x",
							lastEvent.packetNumber[0],
							lastEvent.packetNumber[1],
							lastEvent.packetNumber[2],
							lastEvent.packetNumber[3],
							lastEvent.packetNumber[4],
							lastEvent.packetNumber[5],
							lastEvent.packetNumber[6],
							lastEvent.packetNumber[7]);


					sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
									 "raspStop: Get Timer And PacketNumber( fd = %u, Xcon = %u, Rasp Con = %#x, state = %u )! ",
									 pRaspDesc->deviceHandle,
									 pRaspDesc->connectionHandle,
									 pRaspDesc->raspHighConHandle,
									 pRaspDesc->descState);

					if (RaspCapabilities.get_timer_in_ticks == XFALSE)
					{
						/* DEMUX_RASP_GET_TIMER_AND_TP_NUMBER returns time in msec, we need to convert it to ticks
					    in order to be consistent with the time returned by DEMUX_RASP_READ ioctl.
					    The conversion will be done using the clock rate we've got from the DEMUX_RASP_GET_CAPS 
					    The calculation to perform is:
					    dummyRaspEvent.timer = (lastEvent.time * RaspCapabilities.event_timer_rate) / 1000
					    This done using 64 bits numbers.
					    */
    
					    XI64SetLong(&lastEventTime64, 0, lastEvent.time);
					    XI64SetLong(&raspCapsTickRate64, 0, RaspCapabilities.event_timer_rate);
					    XI64SetLong(&milli64, 0, 1000);
					    
					    
					    XI64Mul(&dummyRaspEventTimer64, &lastEventTime64, &raspCapsTickRate64);
					    XI64Div(&dummyRaspEventTimer64, &dummyRaspEventTimer64, &milli64);
    
					    XI64GetLong(&dummyRaspEventTimer64, &tmpHigh, &tmpRaspEventTimer);
    
					    if(tmpHigh != 0)
					    {
						    sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
							    "raspStop: tmpHigh=%d after calculating the timer of the last event !!",
							    tmpHigh);
					    }
						
						sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
							"raspStop: the CDI Packet : GetTimerAndTpNumber time in milli %#x time in ticks %#x",
								lastEvent.time,
								tmpRaspEventTimer);
					}
					else
					{
					    tmpRaspEventTimer = lastEvent.time;
						sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle,
							"raspStop: the CDI Packet : GetTimerAndTpNumber time in ticks %#x",
							tmpRaspEventTimer);
					}


					sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
						"raspStop: the CDI Packet : GetTimerAndTpNumber pktNum %#x %#x %#x %#x %#x %#x %#x %#x",
							lastEvent.packetNumber[0],
							lastEvent.packetNumber[1],
							lastEvent.packetNumber[2],
							lastEvent.packetNumber[3],
							lastEvent.packetNumber[4],
							lastEvent.packetNumber[5],
							lastEvent.packetNumber[6],
							lastEvent.packetNumber[7]);
	
					lastEventFlag = XTRUE;

					if (pRaspDesc->bUseHeaderQueue == XTRUE)
					{
						/* build dummy header queue event and notify */
						dummyRaspEvent.timer			= tmpRaspEventTimer;
						dummyRaspEvent.event_descriptor	= 0;
						dummyRaspEvent.PCR				= 0;
						dummyRaspEvent.pid				= 0;

						convertPacketNumber(lastEvent.packetNumber, &(dummyRaspEvent.packet_number));
						(*fnHighNotifyEvent) (pRaspDesc->raspHighConHandle, &dummyRaspEvent, NULL, 0, lastEventFlag);
					}
					else
					{
						/* build dummy payload queue event and notify */
						dummyRaspPayloadQueueEvent.timer				= tmpRaspEventTimer;
						dummyRaspPayloadQueueEvent.pesEventDescriptor	= 0;
						dummyRaspPayloadQueueEvent.esEventDescriptor	= 0;
						dummyRaspPayloadQueueEvent.pid					= 0;
						/*	pts is only valid in case RASP_PAYLOAD_PES_EVENT_PTS  
							bit is set in the pesEventDescriptor field. In this case 
							pesEventDescriptor is zero, so initialize the pts to 
							invalid value. */
						XI64SetLong(&dummyRaspPayloadQueueEvent.pts, 0x7fffffff, 0xffffffff);
						dummyRaspPayloadQueueEvent.picType				= 0;

						convertPacketNumber(lastEvent.packetNumber, &(dummyRaspPayloadQueueEvent.packet_number));

						(*fnHighNotifyPayloadQueueEvent) (pRaspDesc->raspHighConHandle,
														 &dummyRaspPayloadQueueEvent,
														 lastEventFlag);
					}

				}
			}

			if(RHL_CLOSE(pRaspDesc->deviceHandle) == -1)
			{
				sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStop: Failed to close the RASP(fd = %u ,XCon %u, Rasp Con %#x) in state = %u!",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState);
				sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
							 "raspStop: Failed to close the RASP(fd = %u ,XCon %u, Rasp Con %#x) in state = %u!",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState);

				xStatus = XSTATUS_ERROR;
			}
			pRaspDesc->deviceHandle = -1;

		}

		if(releaseDevice(pRaspDesc->connectionHandle, pRaspDesc->raspHighConHandle, DEVICE_DEMUX_RASP, pRaspDesc->raspId) != XSTATUS_OK)
		{
			sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
				"raspStop: failed to release DEVICE_DEMUX_RASP device fd=%d", pRaspDesc->deviceHandle);

			xStatus = XSTATUS_ERROR;
		}
		
		pRaspDesc->descState = DESC_STOPPED;
		
		sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
						 "raspStop: finished stopping");
	}

	return(xStatus);
}

/******************************************************************************
*
* sendRemainingRaspEventsBeforeStop -- 
*
* This function checks if there are any remaining rasp (header queue) events to read:
* 	It checks if there is remaining data in rasp buffer.
* 	If yes, read it to remove it and send it to the MetaData.
*
* INPUTS
*		pRaspDesc			-> RASP Descriptor
*
* OUTPUTS
*		returns				XSTATUS_OK if no errors encountered,
*							otherwise failure status
*
******************************************************************************/
static void sendRemainingRaspEventsBeforeStop(RASP_DESCRIPTOR		*pRaspDesc)
{
	COMMON_RASP_EVENT			raspEventStruct;
	DemuxRaspDataBlock          cdiRaspEvent;
	DemuxRaspRead				cdiRaspRead;
	int							continueReading;

	continueReading = 1;
	while (continueReading)
	{
		/* read 1 event at a time */
		cdiRaspRead.numDataBlocksToRead = 1;
		cdiRaspRead.dataBlocks = &cdiRaspEvent;

		if (RHL_IOCTL1 (pRaspDesc->deviceHandle, DEMUX_RASP_READ, &cdiRaspRead) == -1)
		{
			sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspEventsBeforeStop : read Rasp event failed for device Handle fd = %#x. ",pRaspDesc->deviceHandle);
			sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspEventsBeforeStop : read Rasp event failed for device Handle fd = %#x. ",pRaspDesc->deviceHandle);

			cdiRaspRead.numDataBlocksReturned = 0;
		}

		if (cdiRaspRead.numDataBlocksReturned > 0)
		{
			/* prepare the rasp event structure for the call back function */
			raspEventStruct.event_descriptor = cdiRaspEvent.eventDescriptor;
			raspEventStruct.pid              = (XUSHORT)cdiRaspEvent.tpid;
			raspEventStruct.timer            = cdiRaspEvent.timer;
			raspEventStruct.PCR              = cdiRaspEvent.streamClock;
			raspEventStruct.event_type = RASP_EVENT_TYPE;

			sendMsgHighLevel(RHI_DEBUG_ALL_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspEventsBeforeStop: the CDI Packet : pid %d event(s) %#x pktNum %#x %#x %#x %#x %#x %#x %#x %#x timer %d",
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

			convertPacketNumber(cdiRaspEvent.packetNumber, &(raspEventStruct.packet_number));

			processRaspEvent(pRaspDesc->raspHighConHandle,&raspEventStruct,&cdiRaspEvent);
		}
		/* If there isn't data to read exit from the loop */
		else
		{
			continueReading = 0;
		}
	}
}

/******************************************************************************
*
* sendRemainingRaspPayloadEventsBeforeStop -- 
*
* This function checks if there are any remaining rasp payload events to read:
* It checks if there is remaining remaining data in rasp buffer.
* If yes, read it to remove it and send it to the MetaData.
*
* INPUTS
*		pRaspDesc			-> RASP Descriptor
*
* OUTPUTS
*		returns				XSTATUS_OK if no errors encountered,
*							otherwise failure status
*
******************************************************************************/
static void sendRemainingRaspPayloadEventsBeforeStop(RASP_DESCRIPTOR		*pRaspDesc)
{
	COMMON_RASP_PAYLOAD_EVENT		raspPayloadQueueEventStruct;
	DemuxRaspTPPayloadDataBlockV0	cdiRaspTpPayloadEvent;
	DemuxRaspTPPayloadRead			cdiRaspTpPayloadRead;
	int								continueReading;

	continueReading = 1;
	while (continueReading)
	{
		/* read 1 event at a time */
		cdiRaspTpPayloadRead.numDataBlocksToRead = 1;
		cdiRaspTpPayloadRead.dataBlocks = &cdiRaspTpPayloadEvent;

		if (RHL_IOCTL1 (pRaspDesc->deviceHandle, DEMUX_RASP_TP_PAYLOAD_READ, &cdiRaspTpPayloadRead) == -1)
		{
			sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspPayloadEventsBeforeStop : read Rasp event failed for device Handle fd = %#x. ",pRaspDesc->deviceHandle);
			sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspPayloadEventsBeforeStop : read Rasp event failed for device Handle fd = %#x. ",pRaspDesc->deviceHandle);

			cdiRaspTpPayloadRead.numDataBlocksReturned = 0;
		}

		if (cdiRaspTpPayloadRead.numDataBlocksReturned > 0)
		{
			/* prepare the rasp event structure for the call back function */

			raspPayloadQueueEventStruct.pesEventDescriptor 	= cdiRaspTpPayloadEvent.pesEventDescriptor;
			raspPayloadQueueEventStruct.esEventDescriptor 	= cdiRaspTpPayloadEvent.esEventDescriptor;
			raspPayloadQueueEventStruct.pid			 		= cdiRaspTpPayloadEvent.tpid;
			raspPayloadQueueEventStruct.timer 			 	= cdiRaspTpPayloadEvent.timer;
			XI64SetLong(&(raspPayloadQueueEventStruct.pts), (XLONG)(cdiRaspTpPayloadEvent.pts.high), cdiRaspTpPayloadEvent.pts.low);
			raspPayloadQueueEventStruct.picType		 		= cdiRaspTpPayloadEvent.pictureType;

			convertPacketNumber(cdiRaspTpPayloadEvent.packetNumber, &(raspPayloadQueueEventStruct.packet_number));

			sendMsgHighLevel(RHI_DEBUG_ALL_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspPayloadEventsBeforeStop: the CDI Packet : pid %d "
				"esEvent(s) %#x pesEvent %#x pktNum %#x %#x %#x %#x %#x %#x %#x %#x timer %d",
				cdiRaspTpPayloadEvent.tpid,
				cdiRaspTpPayloadEvent.esEventDescriptor,
				cdiRaspTpPayloadEvent.pesEventDescriptor,
				cdiRaspTpPayloadEvent.packetNumber[0],
				cdiRaspTpPayloadEvent.packetNumber[1],
				cdiRaspTpPayloadEvent.packetNumber[2],
				cdiRaspTpPayloadEvent.packetNumber[3],
				cdiRaspTpPayloadEvent.packetNumber[4],
				cdiRaspTpPayloadEvent.packetNumber[5],
				cdiRaspTpPayloadEvent.packetNumber[6],
				cdiRaspTpPayloadEvent.packetNumber[7],
				cdiRaspTpPayloadEvent.timer);

			processRaspTpPayloadEvent(pRaspDesc->raspHighConHandle, &raspPayloadQueueEventStruct);
		}
		/* If there isn't data to read exit from the loop */
		else
		{
			continueReading = 0;
		}
	}
}

/******************************************************************************
*
* sendRemainingRaspIndexerEventsBeforeStop -- 
*
* This function checks if there are any remaining rasp Indexer events to read:
* It checks if there is remaining remaining data in rasp buffer.
* If yes, read it to remove it and send it to the MetaData.
*
* INPUTS
*		pRaspDesc			-> RASP Descriptor
*
* OUTPUTS
*		returns				XSTATUS_OK if no errors encountered,
*							otherwise failure status
*
******************************************************************************/
static void sendRemainingRaspIndexerEventsBeforeStop(RASP_DESCRIPTOR		*pRaspDesc)
{
	COMMON_RASP_EVENT			raspEventStruct;
	DemuxRaspIndexerDataBlock	cdiIndexerEvent;
	DemuxRaspIndexerRead        cdiIndexerRead;
	int							continueReading;

	continueReading = 1;
	while (continueReading)
	{
		/* read 1 event at a time */
		cdiIndexerRead.numDataBlocksToRead = 1;
		cdiIndexerRead.dataBlocks = &cdiIndexerEvent;
		if (RHL_IOCTL1 (pRaspDesc->deviceHandle, DEMUX_RASP_INDEXER_READ, &cdiIndexerRead) == -1)
		{
			sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspIndexerEventsBeforeStop : read Rasp event failed for device Handle fd = %#x. ",pRaspDesc->deviceHandle);
			sendMsgHighLevel(RHI_FATAL_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspIndexerEventsBeforeStop : read Rasp event failed for device Handle fd = %#x. ",pRaspDesc->deviceHandle);
			cdiIndexerRead.numDataBlocksReturned = 0;
		}
		if ( cdiIndexerRead.numDataBlocksReturned > 0)
		{
			/* prepare the rasp event structure for the call back function */
			raspEventStruct.event_descriptor = cdiIndexerEvent.eventDescriptor;
			raspEventStruct.pid              = (XUSHORT)cdiIndexerEvent.tpid;
			raspEventStruct.timer            = cdiIndexerEvent.timer;
			raspEventStruct.PCR              = 0;
			raspEventStruct.event_type		 = INDEXER_EVENT_TYPE;

			sendMsgHighLevel(RHI_DEBUG_ALL_MSG, pRaspDesc->raspHighConHandle, 
				"sendRemainingRaspIndexerEventsBeforeStop: the CDI Indexer Packet : pid %d event(s) %#x pktNum %#x %#x %#x %#x %#x %#x %#x %#x timer %d",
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

			convertPacketNumber(cdiIndexerEvent.packetNumber, &(raspEventStruct.packet_number));

			processIndexerEvent(pRaspDesc->raspHighConHandle,&raspEventStruct);
		}
		/* If there isn't data to read exit from the loop */
		else
		{
			continueReading = 0;
		}
	} 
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
static XSTATUS raspAddFilter	(XCONNECTION				raspHighConHandle,
								 XUSHORT					pid,
								 XULONG						eventMask,
								 RASP_INDEXER_EVENT_TYPE    eventType)
{
	XSTATUS					xStatus = XSTATUS_OK;
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_TPID_DESCRIPTOR   *pPidFilter;
	XULONG					payloadMask;
	int						eventNum;

	/*
	  First look for an existing RASP Descriptor for the XConnection.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		/*
		  Look for a previously defined filter for this PID.  If there is none,
		  look for an available slot.
		 */
		if ((pPidFilter = getPidFilter(pRaspDesc, pid)) == NULL)
		{
			if ((pPidFilter = getPidFilter(pRaspDesc, (XUSHORT)INVALID_TPID)) == NULL)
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
						 "raspAddFilter: a descriptor has to be already opened for Rasp Con %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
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
			sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
					 "raspAddFilter: Unknown event type: %d ",
					  eventType);
			return(XSTATUS_ERROR);
		}
	}
	else
	{
		if((pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE && eventType == INDEXER_EVENT_TYPE) ||
		   (pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE && eventType == RASP_EVENT_TYPE) )
		{
			sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR, raspHighConHandle, 
							 "raspAddFilter: The event type requested (%s) doesn't match to the previous requested (%s)",
							 RASP_INDEXER_EVENT_TYPE_STR[eventType],
							 RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested]);
			return(XSTATUS_ERROR);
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
			sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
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
	  Counting the total number of requested events.
	  An event that is added twice will be counted twice.
	 */
	getNumOfRaspEvents(eventMask, &eventNum);

	/*
	  Set the filter according to whether or not this is the first for the PID.
	 */
	if (pPidFilter->tpid == (XUSHORT)INVALID_TPID)
	{
		sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
						 "raspAddFilter: PID %u (0x%06x,0x%06x)",
						 pid,
						 eventMask,
						 payloadMask);
		pPidFilter->tpid		= pid;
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

	/* Add table number to the new PID filter */
	pPidFilter->tpMaskID = (uint32_t) (pPidFilter - &pRaspDesc->pidFilters[0]);

	/*
	  If this RASP already has been started, add this filter.
	 */
	if ((pRaspDesc->descState == DESC_RUNNING) ||
		(pRaspDesc->descState == DESC_STOPPED) ||
		(pRaspDesc->descState == DESC_CONFIGURED))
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
 * raspAddTpPayloadFilter -- filter PID for specified event(s)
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

/* Stephane -
   In legacy, the step of addPidFilter is before the prepare but in Darwin this is
   during the prepare stage. So for the moment, since this code is for Darwin only,
   the abort callback will set the step to RHI_PREPARE_ID. 
*/

static XSTATUS raspAddTpPayloadFilter	(XCONNECTION				raspHighConHandle,
								 XULONG						pid,
								XULONG					   pesEventMask,
								XULONG					   esEventMask)
{
	XSTATUS					xStatus = XSTATUS_OK;
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR   *pPayloadQueuePidFilter;
	int						pesEventNum;
	int						esEventNum;
	XULONG					tempPesEventMask;
	XULONG					tempEsEventMask;

	/*
	  First look for an existing RASP Descriptor for the XConnection.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) != NULL)
	{
		/*
		  Look for a previously defined filter for this PID.  If there is none,
		  look for an available slot.
		 */
		if ((pPayloadQueuePidFilter = getPayloadQueuePidFilter(pRaspDesc, pid)) == NULL)
		{
			if ((pPayloadQueuePidFilter = getPayloadQueuePidFilter(pRaspDesc, (XUSHORT)INVALID_TPID)) == NULL)
			{
				
				sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR,
								 raspHighConHandle,
								 
								 "raspAddTpPayloadFilter: No available filter for pes mask 0x%08x es mask 0x%08x for pid %u!",
								 pesEventMask,
								 esEventMask,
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
		sendMsgHighLevel(RHI_ABORT_INTERNAL_FATAL_ERROR,
							raspHighConHandle,
							
						 "raspAddTpPayloadFilter: a descriptor has to be already opened for Rasp Con %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
	}

	/*
	  Counting the total number of requested events.
	  An event that is added twice will be counted twice.
	 */
	getNumOfRaspTpPayloadPesEvents(pesEventMask, &pesEventNum);
	getNumOfRaspTpPayloadEsEvents(esEventMask, &esEventNum);

	/*
	  Set the filter according to whether or not this is the first for the PID.
	 */
	if (pPayloadQueuePidFilter->tpid == (XUSHORT)INVALID_TPID)
	{
		sendMsgHighLevel  (RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
						 "raspAddTpPayloadFilter: PID %u (0x%06x,0x%06x)",
						 pid,
						 pesEventMask,
						 esEventMask);
		pPayloadQueuePidFilter->tpid			= pid;
		pPayloadQueuePidFilter->pesEventMask	= pesEventMask;
		pPayloadQueuePidFilter->esEventMask		= esEventMask;
		pPayloadQueuePidFilter->pesEventCounter	= pesEventNum;
		pPayloadQueuePidFilter->esEventCounter	= esEventNum;
	}
	else
	{
		tempPesEventMask = pPayloadQueuePidFilter->pesEventMask | pesEventMask;
		tempEsEventMask	 = pPayloadQueuePidFilter->esEventMask | esEventMask;
		sendMsgHighLevel  (RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
						 "raspAddTpPayloadFilter: PID %u (0x%06x,0x%06x) -> (0x%06x,0x%06x)",
						 pid,
						 pPayloadQueuePidFilter->pesEventMask,
						 pPayloadQueuePidFilter->esEventMask,
						 tempPesEventMask,
						 tempEsEventMask);
		pPayloadQueuePidFilter->pesEventMask	= tempPesEventMask;
		pPayloadQueuePidFilter->esEventMask		= tempEsEventMask;
		pPayloadQueuePidFilter->pesEventCounter	+= pesEventNum;
		pPayloadQueuePidFilter->esEventCounter	+= esEventNum;
	}

	/* Add table number to the new PID filter */
	pPayloadQueuePidFilter->tpMaskID = (XULONG) (pPayloadQueuePidFilter - &pRaspDesc->tpPayloadPidFilters[0]);

	/*
	  If this RASP already has been started, add this filter.
	 */
	if ((pRaspDesc->descState == DESC_RUNNING) ||
		(pRaspDesc->descState == DESC_STOPPED) ||
		(pRaspDesc->descState == DESC_CONFIGURED))
	{
		if ((xStatus = setTpPayloadPidFilter(pRaspDesc, pPayloadQueuePidFilter)) != XSTATUS_OK)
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
static XSTATUS raspRemoveFilter	(XCONNECTION				raspHighConHandle,
								 XUSHORT					pid,
								 XULONG						eventMask,
								 RASP_INDEXER_EVENT_TYPE    eventType)
{
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_TPID_DESCRIPTOR   *pPidFilter;
	int						eventNum;
	XSTATUS					status;

	status = XSTATUS_OK;
	/*
	  First check if there is an existing RASP Descriptor for the specified Rasp context.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL)
	{
		sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle, 
						 "raspRemoveFilter: No Descriptor for the Rasp Con %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);

	}

	if((pRaspDesc->raspModeRequested == RASP_EXCLUSIVE_MODE && eventType == INDEXER_EVENT_TYPE) ||
	   (pRaspDesc->raspModeRequested == INDEXER_EXCLUSIVE_MODE && eventType == RASP_EVENT_TYPE) )
	{
		sendMsgHighLevel(RHI_ABORT_INTERNAL_ERROR, raspHighConHandle, 
						 "raspRemoveFilter: The event type (%s) doesn't match to the previous (%s)",
						 RASP_INDEXER_EVENT_TYPE_STR[eventType],
						 RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested]);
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
			pPidFilter->tpid = (XUSHORT)INVALID_TPID;
		}
	}
	else
	{
		sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle, 
						 "raspRemoveFilter: This event mask isn't set in the filter for the PID %u!",
						 pid);
		return(XSTATUS_OK);
	}

	return(XSTATUS_OK);


}


/******************************************************************************
 *
 * raspRemoveTpPayloadFilter -- remove a Tp Payload filter PID for specified event(s)
 *
 * This function is called, by the RASP High Level task, to remove Tp Payload filtering of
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
static XSTATUS raspRemoveTpPayloadFilter	(XCONNECTION				raspHighConHandle,
								 XULONG						pid,
								 XULONG						pesEventMask,
								 XULONG    					esEventMask)
{
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR   *pPayloadQueuePidFilter;
	int						pesEventNum;
	int						esEventNum;
	XSTATUS					status;

	status = XSTATUS_OK;
	/*
	  First check if there is an existing RASP Descriptor for the specified Rasp context.
	 */
	if ((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL)
	{
		sendMsgHighLevel  (RHI_ERROR_MSG, raspHighConHandle, 
						 "raspRemoveTpPayloadFilter: No Descriptor for the Rasp Con %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);

	}

	/*
	  Check if there is a filter for this PID
	 */
	if ((pPayloadQueuePidFilter = getPayloadQueuePidFilter(pRaspDesc, pid)) == NULL)
	{
		sendMsgHighLevel  (RHI_FATAL_MSG, raspHighConHandle, 
						 "raspRemoveTpPayloadFilter: No filter for the PID %u!",
						 pid);
		return(XSTATUS_ERROR);
	}

	/*
	   Check that the event mask we want to remove from filtering is
	   really set in this PID event list.
	   The RASP driver is NOT called in order to update the event mask.
	*/
	/* if none of the events in either the PES or ES mask were set, just return here */
	if( 	((pPayloadQueuePidFilter->pesEventMask & pesEventMask) == 0)
		&&	((pPayloadQueuePidFilter->esEventMask & esEventMask) == 0)
	   )
	{
		sendMsgHighLevel  (RHI_ERROR_MSG, raspHighConHandle, 
						 "raspRemoveTpPayloadFilter: These event masks aren't set in the PES and ES event filters for the PID %u!",
						 pid);
	return(XSTATUS_OK);
	}
	
	/* First check PES events */
	if(pPayloadQueuePidFilter->pesEventMask & pesEventMask)
	{
		getNumOfRaspTpPayloadPesEvents(pesEventMask, &pesEventNum);
		if (pPayloadQueuePidFilter->pesEventCounter - pesEventNum < 0)
		{
			sendMsgHighLevel (RHI_ERROR_MSG, raspHighConHandle, 
						 "raspRemoveTpPayloadFilter: Too many rasp PES events have been removed for the PID %u!",
						 pid);
			return(XSTATUS_ERROR);
		}

		pPayloadQueuePidFilter->pesEventCounter -= pesEventNum;
	}


	/* Next check ES events */
	if(pPayloadQueuePidFilter->esEventMask & esEventMask)
	{
		getNumOfRaspTpPayloadEsEvents(esEventMask, &esEventNum);
		if (pPayloadQueuePidFilter->esEventCounter - esEventNum < 0)
		{
			sendMsgHighLevel (RHI_ERROR_MSG, raspHighConHandle, 
						 "raspRemoveTpPayloadFilter: Too many rasp ES events have been removed for the PID %u!",
						 pid);
			return(XSTATUS_ERROR);
		}

		pPayloadQueuePidFilter->esEventCounter -= esEventNum;
	}



	/* if both the events counter are 0, deallocate this PID filter. */
	if(		(pPayloadQueuePidFilter->pesEventCounter == 0)
		&& 	(pPayloadQueuePidFilter->esEventCounter == 0)
	  )
	{		
	
			pPayloadQueuePidFilter->tpid = (XUSHORT)INVALID_TPID;
	}

	return(XSTATUS_OK);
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
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS processRaspEvent	(RASP_HIGH_CONTEXT			raspHighConHandle,
							 COMMON_RASP_EVENT	   *pRaspEvent,
							 DemuxRaspDataBlock                 *pCdiRaspEvent)
{

	RASP_DESCRIPTOR			   *pRaspDesc;
	RASP_TPID_DESCRIPTOR	   *pPidFilter;
	DemuxRaspTP                tsPayload;

	XUCHAR						packetPayload[TRANSPORT_PAYLOAD_LEN];
	unsigned int				payloadLength;

	XULONG						ticksSinceLast;
	
/*
	TODO: add support of 64 bit in Rasp High (in a similar way to Metadata meta_utl)
*/
	/*
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	*/
	XBOOL lastEventFlag;

	/*
	  Look for a Started RASP Descriptor with the specified Rasp context handle.
	  If not found, return an error.
	 */
	if (((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL) ||
		((pRaspDesc->descState != DESC_RUNNING) && (pRaspDesc->descState != DESC_STOPPED)) )
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
						 "processRaspEvent: No Descriptor for Started Rasp Context %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
	}

	/*
	  If we haven't received an event since starting the RASP, this event should
	  have First Recorded Packet.  If not, just discard the event.
	 */
	if (pRaspDesc->eventsReceived == 0)
	{
		if (!(pRaspEvent->event_descriptor & DEMUX_RASP_GENERAL_FIRST_PACKET))
		{
			sendMsgHighLevel(RHI_WARN_MSG, raspHighConHandle, 
							 "processRaspEvent(xCon=%u, raspCon=%#x, fd = %u): Discarding event before FIRST_RECORDED_PACKET!",
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->deviceHandle);
#ifdef META_SPECIAL
			MetaDebug(connectionHandle, E_DSN_RASP_EVENT_DISCARDED, &pRaspEvent->packet_number, pRaspEvent->event_descriptor);
#endif
			return(XSTATUS_ERROR);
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
			sendMsgHighLevel(RHI_ABORT_DEVICE_ERROR, raspHighConHandle, 
							 "processRaspEvent(xCon=%u, raspCon=%#x, fd = %u): Additional event with FIRST_RECORDED_PACKET!",
							 pRaspDesc->connectionHandle,
					         pRaspDesc->raspHighConHandle,
							 pRaspDesc->deviceHandle);
#ifdef META_SPECIAL
			MetaDebug(connectionHandle, E_DSN_RASP_EVENT_DISCARDED, &pRaspEvent->packet_number, pRaspEvent->event_descriptor);
#endif
			return(XSTATUS_ERROR);
		}
	
		/*
		  Compare the Event's packet number with that of the previous Event.
		  If the packets are out of order, return error.
		*/
		if (XI64GR(&pRaspDesc->lastEventPacket, &pRaspEvent->packet_number))
		{
			sendMsgHighLevel(RHI_ERROR_MSG, pRaspDesc->raspHighConHandle, 
				"processEvent(con=%#x) ignoring out of order packet", /*: current %s last %s",*/
							 pRaspDesc->raspHighConHandle
 /*
	TODO: add support of 64 bit in Rasp High (in a similar way to Metadata meta_utl)
*/
							 /*
							 ,
							 MetaUtlXi64ToHex(pRaspEvent->packet_number, hex64Buffer),
							 MetaUtlXi64ToHex(pRaspDesc->lastEventPacket, hex64Buffer)*/ );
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

	}

	XI64Set(&pRaspDesc->lastEventPacket, &pRaspEvent->packet_number);
	pRaspDesc->lastTicks = pRaspEvent->timer;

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

			if (RHL_IOCTL1(pRaspDesc->deviceHandle, DEMUX_RASP_GET_TP, &tsPayload) == -1)
			{
				sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle, 
							 "processRaspEvent(xCon=%u, raspCon=%#x, fd = %u, ev_des = %u): Failed Getting payload!",
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,	
							 pRaspDesc->deviceHandle,
							 pRaspEvent->event_descriptor);
#ifdef META_SPECIAL
				MetaDebug(connectionHandle, E_DSN_RASP_PAYLOAD_UNAVAILABLE, &pRaspEvent->packet_number, pRaspEvent->event_descriptor);
#endif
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
#ifdef META_SPECIAL
	if (pRaspDesc->eventsReceived == 0)
	{
		MetaDebug(connectionHandle, E_DSN_RASP_EVENT_FIRST, &pRaspEvent->packet_number, pRaspEvent->event_descriptor);
	}
#endif
	pRaspDesc->eventsReceived++;

	lastEventFlag = XFALSE;

	(*fnHighNotifyEvent) (raspHighConHandle,
						  pRaspEvent,
						  ((payloadLength != 0) ? (tsPayload.buffer) : (NULL)),
						  payloadLength,
						  lastEventFlag);
	return(XSTATUS_OK);

}


/******************************************************************************
 *
 * processRaspTpPayloadEvent -- process Event received from RASP Low Level TP Payload queue
 *
 * This function is called, by the RASP High Level task, to process an Event
 * that has been received from the RASP Low Level Driver.  After checking for
 * error conditions and adjusting fields, it sends the Event to the higher layer
 * software.
 *
 * INPUTS
 *		raspHighConHandle		
 *		pRaspPayloadQueueEvent				-> event to be processed
 *
 * OUTPUTS
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS processRaspTpPayloadEvent(
								RASP_HIGH_CONTEXT			raspHighConHandle,
								COMMON_RASP_PAYLOAD_EVENT	*pRaspPayloadQueueEvent)
{

	RASP_DESCRIPTOR			   *pRaspDesc;
	XULONG						ticksSinceLast;
	XULONG						ptsLow;
	XLONG						ptsHigh;
	XLONG						high32;
	XULONG						low32;
	
/*
	TODO: add support of 64 bit in Rasp High (in a similar way to Metadata meta_utl)
*/
	/*
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	*/
	XBOOL lastEventFlag;

	/*
	  Look for a Started RASP Descriptor with the specified Rasp context handle.
	  If not found, return an error.
	 */
	if (((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL) ||
		((pRaspDesc->descState != DESC_RUNNING) && (pRaspDesc->descState != DESC_STOPPED)) )
	{
		sendMsgHighLevel  (RHI_FATAL_MSG, raspHighConHandle, 
						 "processRaspEvent: No Descriptor for Started Rasp Context %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
	}

	XI64GetLong(&pRaspPayloadQueueEvent->pts, &ptsHigh, &ptsLow);
	XI64GetLong(&pRaspPayloadQueueEvent->packet_number, &high32, &low32);

	sendMsgHighLevel  (RHI_DEBUG_ALL_MSG, raspHighConHandle, 
					 "processRaspTpPayloadEvent: pesEventDescriptor=%#x, esEventDescriptor=%#x, pid=%#x, pts=%#x_%#08x, pkt=%#x_%#08x,timer=%#x,",
					 	pRaspPayloadQueueEvent->pesEventDescriptor, 
						pRaspPayloadQueueEvent->esEventDescriptor, 
						pRaspPayloadQueueEvent->pid,
						ptsHigh, ptsLow,
						high32, low32,
						pRaspPayloadQueueEvent->timer);


	/*
	  If we haven't received an event since starting the RASP, this event should
	  have First Recorded Packet.  If not, just discard the event.
	  Note this is only true if only one queue is being used (i.e. MPEG2 IFrame indexing).
	  If both queues are being used, then firstRecordedPacket will appear on the header queue.
	 */
	if (	(pRaspDesc->bUseHeaderQueue == XFALSE)
		 &&	(pRaspDesc->tpPayloadEventsReceived == 0)
	   )
	{
		if (!(pRaspPayloadQueueEvent->pesEventDescriptor & DEMUX_RASP_GENERAL_FIRST_PACKET))
		{
			sendMsgHighLevel  (RHI_WARN_MSG, raspHighConHandle, 
							 "processRaspTpPayloadEvent(xCon=%u, raspCon=%#x, fd = %u): Discarding event before FIRST_RECORDED_PACKET!",
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->deviceHandle);
#ifdef META_SPECIAL
			MetaDebug(connectionHandle, E_DSN_RASP_EVENT_DISCARDED, &pRaspPayloadQueueEvent->packet_number, pRaspPayloadQueueEvent->event_descriptor);
#endif
			return(XSTATUS_ERROR);
		}
	}

	/*
	  If we have received other events since starting the RASP, this event
	  should not have First Recorded Packet.  If it does, abort the recording.
	 */
	else
	{
		if (pRaspPayloadQueueEvent->pesEventDescriptor & DEMUX_RASP_GENERAL_FIRST_PACKET)
		{
			sendMsgHighLevel(RHI_ABORT_DEVICE_ERROR,
							 raspHighConHandle,			 
							 "processRaspTpPayloadEvent(xCon=%u, raspCon=%#x, fd = %u): Additional event with FIRST_RECORDED_PACKET!",
							 pRaspDesc->connectionHandle,
					         pRaspDesc->raspHighConHandle,
							 pRaspDesc->deviceHandle);
#ifdef META_SPECIAL
			MetaDebug(connectionHandle, E_DSN_RASP_EVENT_DISCARDED, &pRaspPayloadQueueEvent->packet_number, pRaspPayloadQueueEvent->event_descriptor);
#endif
			return(XSTATUS_ERROR);
		}
	
		/*
		  Compare the Event's packet number with that of the previous Event.
		  If the packets are out of order, return error.
		*/
		if (XI64GR(&pRaspDesc->lastTpPayloadEventPacket, &pRaspPayloadQueueEvent->packet_number))
		{
			sendMsgHighLevel	(RHI_ERROR_MSG, 
								pRaspDesc->raspHighConHandle, 
								"processRaspTpPayloadEvent(con=%#x) ignoring out of order packet", /*: current %s last %s",*/
								pRaspDesc->raspHighConHandle
 /*
	TODO: add support of 64 bit in Rasp High (in a similar way to Metadata meta_utl)
*/
							 /*
							 ,
							 MetaUtlXi64ToHex(pRaspEvent->packet_number, hex64Buffer),
							 MetaUtlXi64ToHex(pRaspDesc->lastEventPacket, hex64Buffer)*/ );
			return(XSTATUS_ERROR);
	}

	/*
		  If the ticks are out of order, return error.
		*/
		ticksSinceLast = pRaspPayloadQueueEvent->timer - pRaspDesc->lastTpPayloadTicks;

		/*
		  In case of out of order ticks, aborting.
		*/
		if (ticksSinceLast > OUT_OF_ORDER_THRESHOLD)
		{
			sendMsgHighLevel(RHI_ERROR_MSG, 
							 pRaspDesc->raspHighConHandle, 
							 "processRaspTpPayloadEvent(con=%#x) ignoring out of order time: current 0x%08x last 0x%08x",
							 pRaspDesc->raspHighConHandle,
							 pRaspPayloadQueueEvent->timer,
							 pRaspDesc->lastTpPayloadTicks);
			return(XSTATUS_ERROR);
		}

	}

	XI64Set(&pRaspDesc->lastTpPayloadEventPacket, &pRaspPayloadQueueEvent->packet_number);
	pRaspDesc->lastTpPayloadTicks = pRaspPayloadQueueEvent->timer;

	/*
	  Update the event counter, send the event to the higher layer, and return
	  to the caller.
	 */
#ifdef META_SPECIAL
	if (pRaspDesc->tpPayloadEventsReceived == 0)
	{
		MetaDebug(connectionHandle, E_DSN_RASP_EVENT_FIRST, &pRaspPayloadQueueEvent->packet_number, pRaspPayloadQueueEvent->pesEventDescriptor);
	}
#endif
	pRaspDesc->tpPayloadEventsReceived++;

	lastEventFlag = XFALSE;

	(*fnHighNotifyPayloadQueueEvent) (raspHighConHandle,
						  pRaspPayloadQueueEvent,
						  lastEventFlag);
	return(XSTATUS_OK);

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
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 ******************************************************************************/
static XSTATUS processIndexerEvent	(XCONNECTION			          raspHighConHandle,
									COMMON_RASP_EVENT	              *pRaspEvent)
{
	RASP_DESCRIPTOR			   *pRaspDesc;
	XBOOL                       lastEventFlag;

	/*
	  Look for a Started RASP Descriptor with the specified XConnection.
	  If not found, return an error.
	*/

	if (((pRaspDesc = getRaspDesc(raspHighConHandle)) == NULL) ||
		((pRaspDesc->descState != DESC_RUNNING) && (pRaspDesc->descState != DESC_STOPPED)) )
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
						 "processIndexerEvent: No Descriptor for Started Rasp Con %#x!",
						 raspHighConHandle);
		return(XSTATUS_ERROR);
	}

	/*
	  If we haven't received an event since starting the RASP, this event should
	  have First Recorded Packet.  If not, just discard the event.
	 */

	if (pRaspDesc->eventsReceived == 0)
	{
		if (!(pRaspEvent->event_descriptor & DEMUX_RASP_GENERAL_FIRST_PACKET))
		{
			sendMsgHighLevel(RHI_WARN_MSG, raspHighConHandle, 
							 "processIndexerEvent(xCon=%u, raspCon=%#x, fd = %u): Discarding event before FIRST_RECORDED_PACKET!",
							 pRaspDesc->connectionHandle,
							 raspHighConHandle,
							 pRaspDesc->deviceHandle);
			return(XSTATUS_ERROR);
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
			sendMsgHighLevel(RHI_ABORT_DEVICE_ERROR, raspHighConHandle, 
							 "processIndexerEvent(xCon=%u, raspCon=%#x, fd = %u): Additional event with FIRST_RECORDED_PACKET!",
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->deviceHandle);
			return(XSTATUS_ERROR);
		}
	}

	/*
	  Update the event counter, send the event to the higher layer, and return
	  to the caller.
	*/

	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle, 
	"processIndexerEvent: event sent to the MDI: %u, type: %s ",
				 pRaspEvent->event_descriptor,
			         RASP_INDEXER_EVENT_TYPE_STR[pRaspEvent->event_type]);
	pRaspDesc->eventsReceived++;

	lastEventFlag = XFALSE;

	(*fnHighNotifyEvent) (raspHighConHandle,
						  pRaspEvent,
						  NULL,
						  0,
						  lastEventFlag);
	return(XSTATUS_OK);
}



/******************************************************************************
 *
 * checkWhichQueuesToUse -- checks independently if the header queue is being used and 
 *							if the payload queue is being used (or both).
 *
 * This function is called, by the RASP High Level task, to check which rasp queues are being used
 * to know which queues to configure.
 * It is assumed that by the time this has been called, all the clients who are interested in
 * getting rasp events have called the appropriate RaspAddPidFilter and RaspAddTpPayloadPidFilter.
 * Thus here we check pRaspDesc->pidFilters and pRaspDesc->tpPayloadPidFilter to determine
 * which queues to use.
 * 
 * INPUTS
 *		pRaspDesc			-> RASP Descriptor
 *
 * OUTPUTS
 *		pBUseHeaderQueue
 *		pBUsePayloadQueue
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static void checkWhichQueuesToUse(RASP_DESCRIPTOR	    *pRaspDesc,
										XBOOL						*pBUseHeaderQueue, 
										XBOOL						*pBUsePayloadQueue)
{
	RASP_TPID_DESCRIPTOR	   *pPidFilter;
	RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR	*pPayloadQueuePidFilter;
	XBOOL						bUseHeaderQueue;
	XBOOL						bUsePayloadQueue;
	int 						i;

	bUseHeaderQueue = XFALSE;
	bUsePayloadQueue = XFALSE;

	i = 0;
	/* first check header queue */
	for (pPidFilter = &pRaspDesc->pidFilters[0];
		 (pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP]) && (bUseHeaderQueue == XFALSE);
		 pPidFilter++)
	{
		if (pPidFilter->tpid != (XUSHORT)INVALID_TPID)
		{
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
			"checkWhichQueuesToUse: pPidFilter->tpid[%d] = %#x ",
						i, 
						pPidFilter->tpid);
			bUseHeaderQueue = XTRUE;
		}
		i++;
	}

	i = 0;
	/* next check payload queue */
	for (pPayloadQueuePidFilter = &pRaspDesc->tpPayloadPidFilters[0];
		 (pPayloadQueuePidFilter < &pRaspDesc->tpPayloadPidFilters[MAX_FILTERS_PER_RASP]) && (bUsePayloadQueue == XFALSE);
		 pPayloadQueuePidFilter++)
	{
		if (pPayloadQueuePidFilter->tpid != (XUSHORT)INVALID_TPID)
		{
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
			"checkWhichQueuesToUse: pPayloadQueuePidFilter->tpid[%d] = %#x ",
						i, 
						pPayloadQueuePidFilter->tpid);
			bUsePayloadQueue = XTRUE;
		}
		i++;
	}

	/* set output parameters */
	if (pBUseHeaderQueue != NULL)
	{
		*pBUseHeaderQueue = bUseHeaderQueue;
	}
	if (pBUsePayloadQueue != NULL)
	{
		*pBUsePayloadQueue = bUsePayloadQueue;
	}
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
 *		returns				XSTATUS_OK if RASP started,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS convertPacketNumber(uint8_t               cdiPacketNum[8],
								   META_PACKET_NUM       *pPacketNum)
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

	return(XSTATUS_OK);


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
 *		returns				XSTATUS_OK if filter set successfully,
 *							failure status if not
 *
 ******************************************************************************/
static XSTATUS setPidFilter	(const RASP_DESCRIPTOR	    *pRaspDesc,
							 const RASP_TPID_DESCRIPTOR *pPidDesc)
{


    DemuxRaspTPMask     pidFilter;

    pidFilter.tpid =			(uint32_t)pPidDesc->tpid;
	pidFilter.tpMaskID =		pPidDesc->tpMaskID;
	pidFilter.eventMask =		pPidDesc->eventMask;
	pidFilter.payloadMask =		pPidDesc->payloadMask;

	if(RHL_IOCTL1(pRaspDesc->deviceHandle, DEMUX_RASP_SET_TP_MASK, &pidFilter) == -1)
	{
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, pRaspDesc->raspHighConHandle, 
						 "setPidFilter: failed1 (Xcon = %u, raspCon=%#x, filterNum = %u , pid = %u , em = 0x%06x , pm = 0x%06x)!",
						 pRaspDesc->connectionHandle,
						 pRaspDesc->raspHighConHandle,
						 pidFilter.tpMaskID,
						 pidFilter.tpid,
						 pidFilter.eventMask,
						 pidFilter.payloadMask);
		return(XSTATUS_ERROR);
	}

#ifdef META_SPECIAL
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_TPID_1, NULL, pidFilter.tpid);
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_TPID_2, NULL, pidFilter.tpMaskID);
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_EVENTS, NULL, pidFilter.eventMask);
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_PAYLOADS, NULL, pidFilter.payloadMask);
#endif
	sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
					 "setPidFilter: (Xcon = %u, raspCon=%#x, filterNum = %u , pid = %u , em = 0x%06x , pm = 0x%06x)!",
					 pRaspDesc->connectionHandle,
					 pRaspDesc->raspHighConHandle,
					 pidFilter.tpMaskID,
					 pidFilter.tpid,
					 pidFilter.eventMask,
					 pidFilter.payloadMask);
	return(XSTATUS_OK);
}

/******************************************************************************
 *
 * setTpPayloadPidFilter -- set the filter for a specified PID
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
static XSTATUS setTpPayloadPidFilter	(const RASP_DESCRIPTOR	    *pRaspDesc,
							 const RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR *pPayloadQueuePidFilter)
{


    DemuxRaspTPPayloadMask     tpPayloadPidFilter;

    tpPayloadPidFilter.tpid 			= pPayloadQueuePidFilter->tpid;
	tpPayloadPidFilter.tpPayloadMaskID 	= pPayloadQueuePidFilter->tpMaskID;
	tpPayloadPidFilter.pesEventMask 	= pPayloadQueuePidFilter->pesEventMask;
	if (pRaspDesc->encType == RASP_ENCODING_STREAM_MPEG2)
	{
	tpPayloadPidFilter.esEncodingFormat = DEMUX_RASP_ES_ENCODING_FORMAT_MPEG2;
	}
	else
	{
		/*	i.e. encoding is AVC/audio - in this case we don't want to set the format to MPEG2, 
			also the esEventMask is zero in case of MPEG4 or audio only recording	*/
		tpPayloadPidFilter.esEncodingFormat = 0;
	}
	tpPayloadPidFilter.esEventMask 		= pPayloadQueuePidFilter->esEventMask;

	if(RHL_IOCTL1(pRaspDesc->deviceHandle, DEMUX_RASP_TP_PAYLOAD_SET_MASK, &tpPayloadPidFilter) == -1)
	{

		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, 
			pRaspDesc->raspHighConHandle,
			"setTpPayloadPidFilter: failed (pRaspDesc->deviceHandle = %d , Xcon = %u, raspCon=%#x, filterNum = %u , pid = %u , pem = 0x%06x , eem = 0x%06x)!",
			pRaspDesc->deviceHandle,
			pRaspDesc->connectionHandle,
			pRaspDesc->raspHighConHandle,
			tpPayloadPidFilter.tpPayloadMaskID,
			tpPayloadPidFilter.tpid,
			tpPayloadPidFilter.pesEventMask,
			tpPayloadPidFilter.esEventMask
			);
		return(XSTATUS_ERROR);
	}

#ifdef META_SPECIAL
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_TPID_1, NULL, pidFilter.tpid);
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_TPID_2, NULL, pidFilter.tpMaskID);
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_EVENTS, NULL, pidFilter.eventMask);
	MetaDebug(pRaspDesc->connectionHandle,
		E_DSN_RASP_SUBSCRIBED_PAYLOADS, NULL, pidFilter.payloadMask);
#endif
	sendMsgHighLevel  (RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
					 "setTpPayloadPidFilter: (Xcon = %u, raspCon=%#x, filterNum = %u , pid = %u , pem = 0x%06x , eem = 0x%06x)!",
					 pRaspDesc->connectionHandle,
					 pRaspDesc->raspHighConHandle,
					 tpPayloadPidFilter.tpPayloadMaskID,
					 tpPayloadPidFilter.tpid,
					 tpPayloadPidFilter.pesEventMask,
					 tpPayloadPidFilter.esEventMask
					 );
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
	XULONG	allEvents = (DVB_ONLY_RASP_EVENTS	 | DSS_ONLY_RASP_EVENTS | 
						 DVB_AND_DSS_RASP_EVENTS | RASP_INDEXER_EVENTS);
	XULONG	actualEvents;

	actualEvents	= allEvents & eventMask;

	return(getNumOfSetBits(actualEvents, pNum));
}



/******************************************************************************
 *
 * getNumOfRaspTpPayloadPesEvents -- get the number of rasp tp payload PES events 
 *                                                         in the given event mask
 *
 * This function is called to get number of rasp tp payload PES events in the given event mask.
 *
 * INPUTS
 *		eventMask			event mast
 *
 * OUTPUTS
 *		returns				XSTATUS_OK
 *		pNum				number of rasp events
 *
 ******************************************************************************/
static XSTATUS getNumOfRaspTpPayloadPesEvents	(const XULONG		 eventMask,
									 int				*pNum)
{
	XULONG	allEvents = RASP_PAYLOAD_PES_EVENT_PTS;
	XULONG	actualEvents;

	actualEvents	= allEvents & eventMask;

	return(getNumOfSetBits(actualEvents, pNum));
}



/******************************************************************************
 *
 * getNumOfRaspTpPayloadEsEvents -- get the number of rasp tp payload ES events 
 *                                                         in the given event mask
 *
 * This function is called to get number of rasp tp payload ES events in the given event mask.
 *
 * INPUTS
 *		eventMask			event mast
 *
 * OUTPUTS
 *		returns				XSTATUS_OK
 *		pNum				number of rasp events
 *
 ******************************************************************************/
static XSTATUS getNumOfRaspTpPayloadEsEvents	(const XULONG		 eventMask,
									 int				*pNum)
{
	XULONG	allEvents = (MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START	 | 
						MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START | 
						MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START | 
						MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START);
	XULONG	actualEvents;

	actualEvents	= allEvents & eventMask;

	return(getNumOfSetBits(actualEvents, pNum));
}



/******************************************************************************
 *
 * getNumOfSetBits -- get the number of bits set in the given event mask
 *
 * This function is called to get number of bits set in the given event mask.
 *
 * INPUTS
 *		eventMask			event mast
 *
 * OUTPUTS
 *		returns				XSTATUS_OK
 *		pNum				number of bits set in eventMask
 *
 ******************************************************************************/
static XSTATUS getNumOfSetBits	(XULONG		 eventMask,
									 int				*pNum)
{
	int		size;
	int		i;

	*pNum			= 0;
	size			= sizeof(eventMask)*8;

 	for(i=0; (i < size) && (eventMask > 0); i++)
	{
		(*pNum) += (eventMask % 2);
		eventMask = eventMask >> 1;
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
									 RASP_HIGH_CONTEXT	    raspHighConHandle,
									 XUCHAR					msgId,
									 XULONG 				 pid,
									 COMMON_F_RASP_EV_MASK	 event_descriptor,
									 XULONG 				 pesEventDescriptor,
									 XULONG 				 esEventDescriptor,
									 RASP_INDEXER_EVENT_TYPE event_type,
									 uint32_t					tsMode,
									 RASP_ENCODING_STREAM_TYPE	encType)
{

	RASP_MSG				raspMsg;
	int                     number_of_bytes_written;

	raspMsg.connectionHandle	= connectionHandle;
	raspMsg.raspHighConHandle   = raspHighConHandle;
	raspMsg.msgId				= msgId;
	raspMsg.pid					= pid;
	raspMsg.event_descriptor	= event_descriptor;
	raspMsg.pesEventDescriptor	= pesEventDescriptor;
	raspMsg.esEventDescriptor	= esEventDescriptor;
	raspMsg.event_type			= event_type;
	raspMsg.tsMode				= tsMode;
	raspMsg.encType				= encType;

	number_of_bytes_written = write(*pPipeWriteHandle, &raspMsg, sizeof(raspMsg));

	if (number_of_bytes_written != sizeof(raspMsg))
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
								"sendMessageToTask: write event message failed .(Xcon=%u, raspCon=%#x): %u written / %u requested ",
								connectionHandle,
								raspHighConHandle,
								number_of_bytes_written,
								sizeof(raspMsg));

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
static RASP_TPID_DESCRIPTOR *getPidFilter	(RASP_DESCRIPTOR	   *pRaspDesc,
											 XUSHORT				pid)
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
 * getPayloadQueuePidFilter -- get pointer to a payload queue PID filter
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
static RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR *getPayloadQueuePidFilter (RASP_DESCRIPTOR	   *pRaspDesc,
												XUSHORT				pid)
{
	RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR   *pTpPayloadPidFilter;

	/*
	  Search the RASP Descriptor's filter structures for one with this PID.
	  If found, return it to the caller.
	 */
	for (pTpPayloadPidFilter = &pRaspDesc->tpPayloadPidFilters[0];
		 pTpPayloadPidFilter < &pRaspDesc->tpPayloadPidFilters[MAX_FILTERS_PER_RASP];
		 pTpPayloadPidFilter++)
	{
		if (pTpPayloadPidFilter->tpid == pid)
		{
			return(pTpPayloadPidFilter);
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
static RASP_DESCRIPTOR *getRaspDesc	(RASP_HIGH_CONTEXT	        raspHighConHandle)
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
		if ((pRaspDesc->raspHighConHandle == raspHighConHandle) &&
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
 * This function allocates a RASP Descriptor for a specified XConnection.
 *
 * INPUTS
 *		connectionHandle	XConnection
 *		raspHighConHandle   Rasp High context handle.
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if it succeed, XSTATUS_ERROR otherwise. 
 *
 ******************************************************************************/
static XSTATUS allocRaspDesc	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT	    raspHighConHandle)
{
	RASP_DESCRIPTOR		   *pRaspDesc;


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
			pRaspDesc->raspHighConHandle    = raspHighConHandle;
			pRaspDesc->descState			= DESC_OPENED;
			pRaspDesc->raspModeRequested	= UNDEF_MODE;
			initializeRaspDesc(pRaspDesc);
			initializePidFilterDesc(pRaspDesc);
			
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
							 "allocRaspDesc: RASP(fd = %u) Allocated for XConnection %u Rasp con %#x.",
							 pRaspDesc->deviceHandle,
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle);

			return(XSTATUS_OK);
		}
	}

	/*
	  We can't find an unused RASP Descriptor, so return NULL to the caller.
	 */
	sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
							 "allocRaspDesc: Can't find a descriptor to allocate for XConnection %u Rasp con %#x.",
							 connectionHandle,
							 raspHighConHandle);
	return(XSTATUS_ERROR);
}

/******************************************************************************
 *
 * initializeRaspDesc -- resets the relevant fields in the descriptor
 *
 * INPUTS
 *		pRaspDesc	the rasp descriptor
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if it succeed, XSTATUS_ERROR otherwise. 
 *
 ******************************************************************************/
static void initializeRaspDesc	(RASP_DESCRIPTOR		   *pRaspDesc)
{
	pRaspDesc->eventsReceived		= 0;
	pRaspDesc->tpPayloadEventsReceived	= 0;
	pRaspDesc->payloadsRequested	= 0;
	pRaspDesc->payloadsReceived		= 0;
	pRaspDesc->lastTicks            = 0;
	pRaspDesc->lastTpPayloadTicks       = 0;
	pRaspDesc->controlHandle		= -1;
	pRaspDesc->deviceHandle			= -1;
	pRaspDesc->raspId				= -1;
	pRaspDesc->independentPidEvents		= 0;
	pRaspDesc->tsMode					= 0;
	XI64SetLong(&pRaspDesc->lastEventPacket, 0, 0);
	XI64SetLong(&pRaspDesc->lastTpPayloadEventPacket, 0, 0);
	pRaspDesc->bUseHeaderQueue			= XFALSE;
	pRaspDesc->bUsePayloadQueue			= XFALSE;
}

/******************************************************************************
 *
 * initializePidFilterDesc -- resets the pid filters relevant fields in the descriptor
 *
 * INPUTS
 *		pRaspDesc	the rasp descriptor
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if it succeed, XSTATUS_ERROR otherwise. 
 *
 ******************************************************************************/
static XSTATUS initializePidFilterDesc	(RASP_DESCRIPTOR		   *pRaspDesc)
{
	RASP_TPID_DESCRIPTOR   *pPidFilter;
	RASP_PAYLOAD_QUEUE_TPID_DESCRIPTOR *pPayloadQueuePidFilter;


	for (pPidFilter = &pRaspDesc->pidFilters[0];
		 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
		 pPidFilter++)
	{
		pPidFilter->tpid = (XUSHORT)INVALID_TPID;
	}

	for (pPayloadQueuePidFilter = &pRaspDesc->tpPayloadPidFilters[0];
		  pPayloadQueuePidFilter < &pRaspDesc->tpPayloadPidFilters[MAX_FILTERS_PER_RASP];
		  pPayloadQueuePidFilter++)
	{
		 pPayloadQueuePidFilter->tpid = (XUSHORT)INVALID_TPID;
	}
 
	return(XSTATUS_OK);
}

/******************************************************************************
 *
 * releaseRaspDesc -- release RASP Descriptor
 *
 * This function releases a RASP Descriptor for a specified Rasp context handle.
 *
 * INPUTS
 *		raspHighConHandle	Rasp context handle.
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if it succeed, XSTATUS_ERROR otherwise.  
 *
 ******************************************************************************/
static XSTATUS releaseRaspDesc	(RASP_HIGH_CONTEXT	    raspHighConHandle)
{
	RASP_DESCRIPTOR		   *pRaspDesc;
	
	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		if (pRaspDesc->raspHighConHandle == raspHighConHandle)
		{
			pRaspDesc->descState = DESC_CLOSED;
			return(XSTATUS_OK);
		}
	}

	/*
	  We can't find the requested  RASP Descriptor, so return NULL to the caller.
	 */
	sendMsgHighLevel(RHI_ERROR_MSG, raspHighConHandle, 
							 "allocRaspDesc: Can't find a descriptor to release for Rasp con %#x.",
							  raspHighConHandle);
	return(XSTATUS_ERROR);	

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
XSTATUS sendMsgHighLevel	(RHI_NOTIFY_ID			notifyId,
								 RASP_HIGH_CONTEXT	    raspHighConHandle,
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
#if 0
	printf(printBuffer);
	printf ("\n");
#endif	
	(*fnHighNotifyOther) (raspHighConHandle, notifyId, printBuffer, NULL);
	return(status);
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
 *		returns		    XSTATUS_OK if succeed
 *						    failure status otherwise
 *
 ********************************************************************************/
static XSTATUS getDeviceOwnership (XCONNECTION           connectionHandle,
								   RASP_HIGH_CONTEXT	 raspHighConHandle,
								   int                    device,
								   XULONG                 deviceId)
{


	if(RaspMwGetDeviceOwnership(connectionHandle, raspHighConHandle, device, deviceId) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
							 "getDeviceOwnership(xCon=%u, raspCon = %#x, device = %s, deviceId = %d): Failed Getting device ownership!",
							 connectionHandle,
							 raspHighConHandle,
							 DEVICE_TYPE[device], deviceId);
		return(XSTATUS_ERROR);
	}
	return(XSTATUS_OK);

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
 *		 returns		    XSTATUS_OK if succeed
 *						    failure status otherwise
 *
 ********************************************************************************/
static XSTATUS releaseDevice(XCONNECTION			connectionHandle,
							 RASP_HIGH_CONTEXT	    raspHighConHandle,
							 int                    device,
							 XULONG                 deviceId)
{
	if(RaspMwReleaseDevice(connectionHandle, raspHighConHandle,device,deviceId) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_FATAL_MSG, raspHighConHandle, 
							 "releaseDevice(xCon=%u, raspCon=%#x, device = %s, deviceId = %d): Failed release the device!",
							 connectionHandle,
							 raspHighConHandle,
							 DEVICE_TYPE[device], deviceId);
		return(XSTATUS_ERROR);
	}
	return(XSTATUS_OK);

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
 *       returns		    XSTATUS_OK if succeed
 *						    failure status otherwise
 *
 ********************************************************************************/
static XSTATUS getDeviceInfo (XCONNECTION           connectionHandle,
							  RASP_HIGH_CONTEXT     raspHighConHandle,
							  int                   device,
							  XULONG                *pdeviceId,
							  char                  *pdeviceName)
{

	if (RaspMwGetDeviceInfo(connectionHandle, raspHighConHandle, device,pdeviceId,pdeviceName) != XSTATUS_OK)
	{
		sendMsgHighLevel(RHI_ABORT_DEVICE_FATAL_ERROR, raspHighConHandle, 
							 "getDeviceInfo(xCon=%u, raspCon=%#x, device = %s): Failed Getting device info!",
							 connectionHandle,
							 raspHighConHandle,
							 DEVICE_TYPE[device]);
		return(XSTATUS_ERROR);
	}

	return(XSTATUS_OK);
}

/******************************************************************************
 *
 * getRaspCapsOldVersion -- get RASP low capabilities
 *
 * get the capabilities of the RASP, this function use DEMUX_RASP_GET_CAPS to get
 * the RASP capabilities
 *
 * INPUTS
 *		raspHandle - the rasp Handle
 *
 * OUTPUTS
 *		XSTATUS_OK if success,
 *		XSTATUS_ERROR if not success
 *
 ******************************************************************************/
static XSTATUS getRaspCapsOldVersion (int raspHandle)
{
	DemuxRaspCaps			cdiRaspCaps;
	XSTATUS					xStatus;

	xStatus = XSTATUS_OK;

	if ((RHL_IOCTL1 (raspHandle, DEMUX_RASP_GET_CAPS, &cdiRaspCaps)) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE, 
			"getRaspCapsOldVersion: ioctl failed getting capabilities.");
		sendMsgHighLevel(RHI_ERROR_MSG, RASP_NULL_HANDLE, 
			"getRaspCapsOldVersion: ioctl failed getting capabilities.");

		/* don't return without closing the device. */
		xStatus = XSTATUS_ERROR;
	}

	/* close this rasp
	return an error if close failed or if get capabilities (above) failed.
	*/
	if((RHL_CLOSE(raspHandle) == -1) || (xStatus == XSTATUS_ERROR))
	{
		if(xStatus != XSTATUS_ERROR)
		{
			sendMsgHighLevel(
				RHI_EXTAFTER_MSG, 
				RASP_NULL_HANDLE, 
				"getRaspCapsOldVersion: close(%#x)failed!", 
				raspHandle);
			sendMsgHighLevel(
				RHI_ERROR_MSG, 
				RASP_NULL_HANDLE, 
				"getRaspCapsOldVersion: close(%#x)failed!", 
				raspHandle);
		}

		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}

	/*Now the raspHandle is closed*/

	/* set static parameter */
	RaspCapabilities.supported_events = cdiRaspCaps.raspEvents;
	RaspCapabilities.event_timer_rate =  cdiRaspCaps.clockRate;

	RaspCapabilities.max_event_num_in_fifo = cdiRaspCaps.numRaspDataBlocks;
	RaspCapabilities.num_of_payload_buffers = cdiRaspCaps.numTPs;

	RaspCapabilities.number_of_filters = cdiRaspCaps.numTPMasks;
	RaspCapabilities.event_generation_every_slot_time =  cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_EVERY_SLOT_TIME;

	RaspCapabilities.PCR_stamp = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_STREAM_CLOCK_STAMP;
	RaspCapabilities.local_clock_stamp = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_LOCAL_CLOCK_STAMP;

	RaspCapabilities.trigger_by_event = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_TRIGGER_BY_RASP_DATA;
	RaspCapabilities.trigger_by_time = cdiRaspCaps.functionalityMask & DEMUX_RASP_CAP_TRIGGER_BY_TIME;

	return xStatus;
}


/******************************************************************************
 *
 * getRaspCapsNewVersion -- get RASP low capabilities
 *
 * get the capabilities of the RASP, this function use DEMUX_RASP_GET_CAPS_EX to
 * get the RASP capabilities
 *  
 * INPUTS
 *		raspHandle			- the rasp Handle
 *		cdiRaspCapsVersion	- the capabilities struct version of the rasp
 *
 * OUTPUTS
 *		XSTATUS_OK if success,
 *		XSTATUS_ERROR if not success
 *
 ******************************************************************************/
static XSTATUS getRaspCapsNewVersion (int raspHandle, int cdiRaspCapsVersion)
{
	DemuxRaspCapsEx 		cdiRaspCapsStruct;
	DemuxRaspCapsV0 		cdiRaspCapsV0;
	DemuxRaspCapsV1 		cdiRaspCapsV1;
	DemuxRaspTPPayloadCaps		cdiRaspTpPayloadCaps;
	DemuxRaspTPPayloadESCaps	cdiRaspTpPayloadEsCaps;
			

	XSTATUS 				xStatus;

	xStatus = XSTATUS_OK;

	cdiRaspCapsStruct.version = cdiRaspCapsVersion;
	if (cdiRaspCapsStruct.version == DEMUX_RASP_CAP_V0)
	{
		cdiRaspCapsStruct.capabilitySize = sizeof(DemuxRaspCapsV0);
		cdiRaspCapsStruct.capability = &cdiRaspCapsV0;
	}

	else if (cdiRaspCapsStruct.version == DEMUX_RASP_CAP_V1)
	{
		cdiRaspCapsStruct.capabilitySize = sizeof(DemuxRaspCapsV1);
		cdiRaspCapsStruct.capability = &cdiRaspCapsV1;
	}
	/* this last else if is for working around 
	the bug CQ174929 of BCM: in case that the version which comes bask 
	is both V0 and V1, use V1.
	*/
	else if(cdiRaspCapsStruct.version == (DEMUX_RASP_CAP_V0|DEMUX_RASP_CAP_V1))
	{
		sendMsgHighLevel(
			RHI_WARN_MSG, 
			RASP_NULL_HANDLE, 
			"getRaspCapsNewVersion: caps version invalid %d, bug CQ174929, perform workaround",
			cdiRaspCapsStruct.version);

		cdiRaspCapsStruct.capabilitySize = sizeof(DemuxRaspCapsV1);
		cdiRaspCapsStruct.capability = &cdiRaspCapsV1;
		cdiRaspCapsStruct.version = DEMUX_RASP_CAP_V1;
	}

	else
	{
		sendMsgHighLevel(
			RHI_ERROR_MSG, 
			RASP_NULL_HANDLE, 
			"getRaspCapsNewVersion: caps version invalid %d, can't call DEMUX_RASP_GET_CAPS_EX",
			cdiRaspCapsStruct.version);


		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}


	/* get caps */
	if ((RHL_IOCTL1 (raspHandle, DEMUX_RASP_GET_CAPS_EX, &cdiRaspCapsStruct)) == -1)
	{
		sendMsgHighLevel(RHI_EXTAFTER_MSG, RASP_NULL_HANDLE, 
			"getRaspCapsNewVersion: ioctl failed getting capabilities.");
		sendMsgHighLevel(RHI_ERROR_MSG, RASP_NULL_HANDLE, 
			"getRaspCapsNewVersion: ioctl failed getting capabilities.");

		/* don't return without closing the device. */
		xStatus = XSTATUS_ERROR;
	}


	if (cdiRaspCapsStruct.version == DEMUX_RASP_CAP_V0)
	{
		/* set static parameter */
		RaspCapabilities.supported_events = cdiRaspCapsV0.raspEvents;
		RaspCapabilities.event_timer_rate =  cdiRaspCapsV0.clockRate;

		RaspCapabilities.max_event_num_in_fifo = cdiRaspCapsV0.numRaspDataBlocks;
		RaspCapabilities.num_of_payload_buffers = cdiRaspCapsV0.numTPs;

		RaspCapabilities.number_of_filters = cdiRaspCapsV0.numTPMasks;
		RaspCapabilities.event_generation_every_slot_time =  cdiRaspCapsV0.functionalityMask & DEMUX_RASP_CAP_EVERY_SLOT_TIME;

		RaspCapabilities.PCR_stamp = cdiRaspCapsV0.functionalityMask & DEMUX_RASP_CAP_STREAM_CLOCK_STAMP;
		RaspCapabilities.local_clock_stamp = cdiRaspCapsV0.functionalityMask & DEMUX_RASP_CAP_LOCAL_CLOCK_STAMP;

		RaspCapabilities.trigger_by_event = cdiRaspCapsV0.functionalityMask & DEMUX_RASP_CAP_TRIGGER_BY_RASP_DATA;
		RaspCapabilities.trigger_by_time = cdiRaspCapsV0.functionalityMask & DEMUX_RASP_CAP_TRIGGER_BY_TIME;	

		RaspCapabilities.get_timer_in_ticks = XFALSE;
		RaspCapabilities.tp_payload_indexing = XFALSE;
	}
	else if (cdiRaspCapsStruct.version == DEMUX_RASP_CAP_V1)
	{
		/* set static parameter */
		RaspCapabilities.supported_events = cdiRaspCapsV1.raspEvents;
		RaspCapabilities.event_timer_rate =  cdiRaspCapsV1.clockRate;

		RaspCapabilities.max_event_num_in_fifo = cdiRaspCapsV1.numRaspDataBlocks;
		RaspCapabilities.num_of_payload_buffers = cdiRaspCapsV1.numTPs;

		RaspCapabilities.number_of_filters = cdiRaspCapsV1.numTPMasks;
		RaspCapabilities.event_generation_every_slot_time =  ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_EVERY_SLOT_TIME) == DEMUX_RASP_FEATURE_EVERY_SLOT_TIME)? XTRUE : XFALSE;

		RaspCapabilities.PCR_stamp = ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_STREAM_CLOCK_STAMP) == DEMUX_RASP_FEATURE_STREAM_CLOCK_STAMP) ? XTRUE : XFALSE;
		RaspCapabilities.local_clock_stamp = ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_LOCAL_CLOCK_STAMP) == DEMUX_RASP_FEATURE_LOCAL_CLOCK_STAMP)? XTRUE : XFALSE;

		RaspCapabilities.trigger_by_event = ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_TRIGGER_BY_RASP_DATA) == DEMUX_RASP_FEATURE_TRIGGER_BY_RASP_DATA)? XTRUE : XFALSE;
		RaspCapabilities.trigger_by_time = ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_TRIGGER_BY_TIME) == DEMUX_RASP_FEATURE_TRIGGER_BY_TIME)? XTRUE : XFALSE;

		RaspCapabilities.get_timer_in_ticks = ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_GET_TIMER_IN_TICKS) == DEMUX_RASP_FEATURE_GET_TIMER_IN_TICKS)? XTRUE : XFALSE;
		RaspCapabilities.tp_payload_indexing = ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_TP_PAYLOAD_INDEXING) == DEMUX_RASP_FEATURE_TP_PAYLOAD_INDEXING)? XTRUE : XFALSE;

		/*
			TBD - do sanity checking on tp_payload_indexing results versus config file???
			Or this should be done in MDI (meta_rsp.c)? ??	 MDI has config file, not rasp high...
		*/

		/*
			If TP Payload indexing is supported, get its capabilities
		*/
		if ((cdiRaspCapsV1.features & DEMUX_RASP_FEATURE_TP_PAYLOAD_INDEXING) == DEMUX_RASP_FEATURE_TP_PAYLOAD_INDEXING)
		{
			if ((RHL_IOCTL1 (raspHandle, DEMUX_RASP_GET_TP_PAYLOAD_CAPS, &cdiRaspTpPayloadCaps)) == -1)
			{
				sendMsgHighLevel (RHI_ERROR_MSG, RASP_NULL_HANDLE, 
								"RaspHighPVR: ioctl failed getting tp payload capabilities.");
			
				/* don't return without closing the device. */
				xStatus = XSTATUS_ERROR;
			}

			/* even if xStatus was error, call to get payload_es_caps */
			cdiRaspTpPayloadEsCaps.esEncodingFormat = DEMUX_RASP_ES_ENCODING_FORMAT_MPEG2;
			if ((RHL_IOCTL1 (raspHandle, DEMUX_RASP_GET_TP_PAYLOAD_ES_CAPS, &cdiRaspTpPayloadEsCaps)) == -1)
			{
				sendMsgHighLevel (RHI_ERROR_MSG, RASP_NULL_HANDLE, 
								"RaspHighPVR: ioctl failed getting tp payload ES capabilities.");
			
				/* don't return without closing the device. */
				xStatus = XSTATUS_ERROR;
			}

			/* only fill in the capabilities structures if the status was ok */
			if (xStatus == XSTATUS_OK)
			{
				RaspPayloadQueueCapabilities.supported_pes_events = cdiRaspTpPayloadCaps.pesEvents;
				RaspPayloadQueueCapabilities.supported_es_encoding_formats = cdiRaspTpPayloadCaps.esEncodingFormats;
				RaspPayloadQueueCapabilities.supported_es_events = cdiRaspTpPayloadEsCaps.esEvents;
				RaspPayloadQueueCapabilities.max_event_num_in_fifo = cdiRaspTpPayloadCaps.numRaspTPPayloadDataBlocks;
				RaspPayloadQueueCapabilities.number_of_filters = cdiRaspTpPayloadCaps.numTPPayloadMasks;
				RaspPayloadQueueCapabilities.tp_payload_data_block_version = cdiRaspTpPayloadCaps.tpPayloadDataBlockVersion;
				RaspPayloadQueueCapabilities.local_clock_stamp = ((cdiRaspTpPayloadCaps.features & DEMUX_RASP_TP_PAYLOAD_FEATURE_LOCAL_CLOCK_STAMP) == DEMUX_RASP_TP_PAYLOAD_FEATURE_LOCAL_CLOCK_STAMP)? XTRUE : XFALSE;
				RaspPayloadQueueCapabilities.trigger_by_event = ((cdiRaspTpPayloadCaps.features & DEMUX_RASP_TP_PAYLOAD_FEATURE_TRIGGER_BY_RASP_DATA) == DEMUX_RASP_TP_PAYLOAD_FEATURE_TRIGGER_BY_RASP_DATA)? XTRUE : XFALSE;
				RaspPayloadQueueCapabilities.trigger_by_time = ((cdiRaspTpPayloadCaps.features & DEMUX_RASP_TP_PAYLOAD_FEATURE_TRIGGER_BY_TIME) == DEMUX_RASP_TP_PAYLOAD_FEATURE_TRIGGER_BY_TIME)? XTRUE : XFALSE;
				RaspPayloadQueueCapabilities.es_mpeg2_frame_field = ((cdiRaspTpPayloadCaps.features & DEMUX_RASP_TP_PAYLOAD_FEATURE_ES_MPEG2_FRAME_FIELD) == DEMUX_RASP_TP_PAYLOAD_FEATURE_ES_MPEG2_FRAME_FIELD)? XTRUE : XFALSE;
			}
			
		}
	}
	else
	{
		sendMsgHighLevel(
			RHI_ERROR_MSG, 
			RASP_NULL_HANDLE, 
			"getRaspCapsNewVersion: caps version invalid %d",
			cdiRaspCapsStruct.version);

		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		xStatus = XSTATUS_ERROR;
	}

	/* 
		close this rasp
		return an error if close failed or if get capabilities (above) failed.
	*/
	if((RHL_CLOSE(raspHandle) == -1) || (xStatus == XSTATUS_ERROR))
	{
		if(xStatus != XSTATUS_ERROR)
		{
			sendMsgHighLevel(
				RHI_EXTAFTER_MSG, 
				RASP_NULL_HANDLE, 
				"getRaspCapsNewVersion: close(%#x)failed!", 
				raspHandle);
			sendMsgHighLevel(
				RHI_ERROR_MSG, 
				RASP_NULL_HANDLE, 
				"getRaspCapsNewVersion: close(%#x)failed!", 
				raspHandle);
		}

		(*fnHighNotifyOther) (RASP_NULL_HANDLE, RHI_INIT_FAILED, 0, NULL);

		return(XSTATUS_ERROR);
	}
	else
	{
		sendMsgHighLevel(
			RHI_DEBUG_MSG, 
			RASP_NULL_HANDLE, 
			"getRaspCapsNewVersion: the caps version is %d.",
			cdiRaspCapsStruct.version);
	}
	/*Now the raspHandle is closed*/

	return (xStatus);
}


/********************************************************************************
 *
 * raspHighPipe -- create a pipe for internal messages
 *
 *
 * INPUTS
 *		 none	
 * OUTPUTS
 *		 fds[]              array of file descriptor for the pipe. 
 *
 ********************************************************************************/
static XSTATUS raspHighPipe(_out_ int fds[])
{

#ifdef HR20 
/*
    In HR20 - use Linux pipe.
    On success, zero is returned. 
    On error, -1 is returned. It is translated here to XSTATUS_ERROR.
*/
    if (pipe(fds) == -1)
    {
           return (XSTATUS_ERROR);
    }
#else
    int uniq_id = 0;    
    int res;
    char file_name[32] = "/fifo/raspHigh_fifo";
    
    /* create fifo */
    while ((res = mkfifo(file_name, S_IRWXU) < 0) 
	   && (errno == EEXIST))  /* while it fails because of existing file */
    {
	
	uniq_id++;
	/* create new file name */
	res = sprintf(file_name, "%s%d", "/fifo/raspHigh_fifo", uniq_id);
	if (res < 0)
	{	
	    return (XSTATUS_ERROR);
	}
    }
    
    if (res < 0)   /* if have an error other than EEXIST */
    {
	return (XSTATUS_ERROR);
    }
    
    fds[0] = open(file_name, O_RDONLY | O_NONBLOCK);
    if (fds[0] == -1)
    {
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
			"raspHighPipe: fifo open for read failed: %s",
							 strerror(errno));
		return (XSTATUS_ERROR);
    }
    res = fcntl(fds[0], F_SETFL, O_RDONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
			"raspHighPipe: changing fifo read to blocking failed: %s",
							 strerror(errno));
		return (XSTATUS_ERROR);
	}
    
    fds[1] = open(file_name, O_WRONLY | O_NONBLOCK);
    if (fds[1] == -1)
    {
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
			"raspHighPipe: fifo open for write failed: %s",
							 strerror(errno));
		return (XSTATUS_ERROR);
	}

    res = fcntl(fds[1], F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
		sendMsgHighLevel(RHI_FATAL_MSG, RASP_NULL_HANDLE, 
			"raspHighPipe: changing fifo write to blocking failed: %s",
							 strerror(errno));
		return (XSTATUS_ERROR);
    }

    /* unlink the file */
    res = unlink(file_name);
    if (res < 0)
    {
		return (XSTATUS_ERROR);
    }

#endif
    return (XSTATUS_OK);

}

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
XSTATUS RaspHighStat	(RASP_HIGH_CONTEXT     raspHighConHandle,
						 int					fullStat)
{
	COMMON_RASP_EVENT				raspEvent;

	raspEvent.event_descriptor = (XULONG) fullStat;

	return(sendMessageToTask(XCON_NOT_KNOWN, 
							raspHighConHandle, 
							RASP_STATUS_ID, 
							0,
							fullStat,
							0,
							0,
							0,
							0,
							0));
}

/******************************************************************************
 *
 * printStat todo
 *
 * INPUTS
 *		raspHighConHandle
 *		fullStat
 *
 *
 * OUTPUTS
 *		returns			
 *
 ******************************************************************************/
static XSTATUS printStat	(RASP_HIGH_CONTEXT     raspHighConHandle,
							 XULONG					fullStat)
{
	RASP_DESCRIPTOR		   *pRaspDesc;
	RASP_TPID_DESCRIPTOR   *pPidFilter;

	printVersionString();
	sendMsgHighLevel(RHI_DEBUG_MSG, raspHighConHandle,   helloString);

	for (pRaspDesc = &raspDescriptors[0];
		 pRaspDesc < &raspDescriptors[MAX_RASP_UNITS];
		 pRaspDesc++)
	{
		if ((pRaspDesc->raspHighConHandle == raspHighConHandle) &&
			(pRaspDesc->descState != DESC_CLOSED))
		{
			sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
				"          XCon %u raspCon %#x state %u; mode: %s; %u tpHeaderEvents; %u tpPayloadEvents.",
							 pRaspDesc->connectionHandle,
							 pRaspDesc->raspHighConHandle,
							 pRaspDesc->descState,
							 RASP_INDEXER_MODE_STR[pRaspDesc->raspModeRequested],
							 pRaspDesc->eventsReceived,
							 pRaspDesc->tpPayloadEventsReceived);
			for (pPidFilter = &pRaspDesc->pidFilters[0];
				 pPidFilter < &pRaspDesc->pidFilters[MAX_FILTERS_PER_RASP];
				 pPidFilter++)
			{
				if (pPidFilter->tpid != (XUSHORT)INVALID_TPID)
				{
					sendMsgHighLevel(RHI_DEBUG_MSG, pRaspDesc->raspHighConHandle, 
									 "          filter %u, PID %u (0x%08x,0x%08x)",
									 (pPidFilter - &pRaspDesc->pidFilters[0]),
									 pPidFilter->tpid,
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
 		sendMsgHighLevel(RHI_WHAT_MSG, RASP_NULL_HANDLE,  versionStr);
	}
	else
	{
		sendMsgHighLevel(RHI_WHAT_MSG, RASP_NULL_HANDLE,  RASP_VersionString);
	}
}

