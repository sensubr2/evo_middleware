/******************************************************************************
 *
 * meta_sup.c -- XTV Services (Metadata) support functions
 *
 * This file contains various support functions used within the XTV Services
 * (Metadata) component.
 *
 *** Many functions within this module contain "critical sections" of code,
 *** which are executed under semaphore protection.  There must be no jump or
 *** return instructions exiting these critical sections, as those would prevent
 *** release of the semaphore, thus causing deadlock.
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 12/27/04 17:26 $
 *					 $Revision: 25 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_sup.c $"

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include <string.h>
#include "porting.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_fil.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_man.h"
#include "meta_sup.h"


/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Aharon Rozenhaus, and may be changed in the future as needed.
 */
#define TASK_PRIORITY			NDS_OS_PRIORITY_08
#define TASK_STACK_SIZE			8000
#define TASK_QUEUE_LENGTH		100

/*
  Define the maximum number of Open/Close notification functions, and of
  Playback event notification functions.
 */
#define MAX_OPEN_CLOSE_NOTIFY	15
#define MAX_PLAY_NOTIFY			3
#define MAX_RECORD_NOTIFY		3

/******************** TYPE DEFINITIONS ****************************************/

/*
  Define the structure of a message sent to the Play Position task.  The message
  parameters vary, depending on the msgId.
 */
typedef struct
{
	enum
	{
		MSG_SET_POS_BY_PACKET,
		MSG_PMT_ASSIGN_NOTIFY,
		MSG_REPORT_PACKET,
		MSG_REQUEST_RANGE,
		MSG_SET_PLAY_RANGE_MODE,
		MSG_ADVISE_RANGE,
		MSG_REPORT_SPEED
	}							msgId;
	META_CONTEXT				playConHandle;
	union
	{
		META_PACKET_NUM				packetNumber;
		struct
		{
			META_VARIABLE				variableHandle;
			META_ASSIGNMENT				assignHandle;
			META_FN_ASSIGN_NOTIFY		fnAssignNotify;
		}							notifyData;
		struct
		{
			META_PACKET_NUM				rangeStart;
			META_PACKET_NUM				rangeLength;
		}							rangeData;
		struct
		{
			META_PACKET_NUM				rangeStart;
			META_PACKET_NUM				rangeLength;
		}							adviseRange;
		int							playbackSpeed;
		META_PLAYBACK_RANGE_MODE	playRangeMode;
	}							perMsgData;
} TASK_MSG;

typedef struct
{
	META_CONTEXT				masterConHandle;
	unsigned int				recordAttachCount;
	META_FN_RECORD_START_NOTIFY	fnRecordStartNotify;
	META_FN_RECORD_STOP_NOTIFY	fnRecordStopNotify;
	META_FN_ERROR_NOTIFY		fnRecordErrorNotify;
} SUP_MASTER_CONTEXT;

typedef struct
{
	META_CONTEXT				playConHandle;
	unsigned int				playAttachCount;
	META_FN_ERROR_NOTIFY		fnPlaybackErrorNotify;
	META_FN_RANGE_NOTIFY		fnPlaybackRangeNotify;
	META_PACKET_NUM				currentPacket;
	META_TIME					currentTime;
} SUP_PLAY_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static NDS_OS_MAIN_FUNCTION			playDriverPositionTask;

static META_STATUS fnReportPlaybackPacket	(META_CONTEXT			playConHandle,
											 META_PACKET_NUM		packetNumber);

static META_STATUS sendMessageToTask	(TASK_MSG				   *pTaskMsg);

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 SUP_MASTER_CONTEXT		  **ppMasterContext);

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 SUP_PLAY_CONTEXT		  **ppPlayContext);

static META_STATUS reportInitialPlayRange	(META_CONTEXT	playConHandle);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;

static const void				   *pStandardRecordParams;
static const void				   *pStandardPlayParams;

static META_OS_PROCESS_HANDLE		playPositionProcessHandle;

static META_FN_OPEN_REC_NOTIFY		afnOpenRecordNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numOpenRecordNotifyFunctions		= 0;
static META_FN_CLOSE_NOTIFY			afnCloseRecordNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numCloseRecordNotifyFunctions		= 0;

static META_FN_OPEN_PLAY_NOTIFY		afnOpenPlayNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numOpenPlayNotifyFunctions		= 0;
static META_FN_CLOSE_NOTIFY			afnClosePlayNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numClosePlayNotifyFunctions		= 0;

static META_FN_CONVERT_HANDLER		ConvertHandlerFunction		= NULL;
static META_FN_MIN_JUMP_HANDLER		MinJumpHandlerFunction			= NULL;
static META_FN_POL_BY_PACKET_NUM	PolByPacketNumHandlerFunction	= NULL;
static META_FN_CONVERT_END			ConvertEndFunction			= NULL;
static META_FN_CONVERT_PROG			ConvertProgressFunction		= NULL;

static META_PLAY_NOTIFY_FUNCS	   *aPlayNotifyFunctions[MAX_PLAY_NOTIFY];
static int							numPlayNotifyFunctions		= 0;
static META_RECORD_NOTIFY_FUNCS	   *aRecordNotifyFunctions[MAX_RECORD_NOTIFY];
static int							numRecordNotifyFunctions	= 0;

static SUP_MASTER_CONTEXT			ContextMasterDesc[META_MAX_CONTEXTS];
static SUP_PLAY_CONTEXT				ContextPlayDesc[META_MAX_CONTEXTS];

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaSupportInit -- module initialization
 *
 * This function is called, as part of XTV Services (Metadata) startup, to
 * initialize these Services.  This involves any required initialization of
 * static data within this module.
 *
 * INPUTS
 *		pStbStdRecordParams		standard parameters to pass on start of Record
 *		pStbStdPlayParams		standard parameters to pass on start of Play
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupportInit	(const void				   *pStbStdRecordParams,
							 const void				   *pStbStdPlayParams)
{
	META_STATUS					metaStatus;
	int							osStatus;
	int							i;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  First, initialize module data.
	 */
	pStandardRecordParams	= pStbStdRecordParams;
	pStandardPlayParams		= pStbStdPlayParams;
	for (i = 0; i < META_MAX_CONTEXTS; i++)
	{
		ContextMasterDesc[i].masterConHandle	= META_NULL_HANDLE;
		ContextMasterDesc[i].recordAttachCount	= 0;
		ContextMasterDesc[i].fnRecordStartNotify = NULL;
		ContextMasterDesc[i].fnRecordStopNotify = NULL;
		ContextMasterDesc[i].fnRecordErrorNotify = NULL;

		ContextPlayDesc[i].playConHandle		= META_NULL_HANDLE;
		ContextPlayDesc[i].playAttachCount		= 0;
		ContextPlayDesc[i].fnPlaybackErrorNotify = NULL;
		ContextPlayDesc[i].fnPlaybackRangeNotify = NULL;
	}

	/*
	  Now initialize the Metadata Manager.
	 */
	if ((metaStatus = MetaManInit(pStandardRecordParams, pStandardPlayParams)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Create the Task that will receive position reports from the Play Driver.
	 */
	if ((osStatus = NDS_OS_CreateProcess("playPosition",
										 playDriverPositionTask,
										 TASK_PRIORITY,
										 TASK_STACK_SIZE,
										 TASK_QUEUE_LENGTH,
										 sizeof(TASK_MSG),
						                 &playPositionProcessHandle)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupportInit: NDS_OS_CreateProcess returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRegAppRecordNotify -- register Application notification functions
 *
 * This function is called at initialization time, to save pointers to
 * applications' notification functions.  These functions are called when a
 * Context is opened or closed for Recording.
 *
 * Up to MAX_OPEN_CLOSE_NOTIFY functions may be registered for open
 * notification, and the same number for close notification.
 *
 * INPUTS
 *		fnOpenRecordNotify	notification function for opening recording,
 *							or NULL if only a Close function required
 *		fnCloseRecordNotify	notification function for closing recording,
 *							or NULL if only an Open function required
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegAppRecordNotify	(META_FN_OPEN_REC_NOTIFY	fnOpenRecordNotify,
									 META_FN_CLOSE_NOTIFY		fnCloseRecordNotify)
{

	/*
	  If an Open Record Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (fnOpenRecordNotify != NULL)
	{
		if (numOpenRecordNotifyFunctions >= MAX_OPEN_CLOSE_NOTIFY)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegAppRecordNotify: Can't register open notification %u!",
						  numOpenRecordNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnOpenRecordNotifyFunction[numOpenRecordNotifyFunctions++] = fnOpenRecordNotify;
	}

	/*
	  If a Close Record Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (fnCloseRecordNotify != NULL)
	{
		if (numCloseRecordNotifyFunctions >= MAX_OPEN_CLOSE_NOTIFY)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegAppRecordNotify: Can't register close notification %u!",
						  numCloseRecordNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnCloseRecordNotifyFunction[numCloseRecordNotifyFunctions++] = fnCloseRecordNotify;
	}

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaRegAppPlayNotify -- register Application notification functions
 *
 * This function is called at initialization time, to save pointers to
 * applications' notification functions.  These functions are called when a
 * Context is opened or closed for playback.
 *
 * Up to MAX_OPEN_CLOSE_NOTIFY functions may be registered for open
 * notification, and the same number for close notification.
 *
 * INPUTS
 *		fnOpenPlayNotify	notification function for opening playback,
 *							or NULL if only a Close function required
 *		fnClosePlayNotify	notification function for closing playback,
 *							or NULL if only an Open function required
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegAppPlayNotify	(META_FN_OPEN_PLAY_NOTIFY	fnOpenPlayNotify,
									 META_FN_CLOSE_NOTIFY		fnClosePlayNotify)
{

	/*
	  If an Open Play Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (fnOpenPlayNotify != NULL)
	{
		if (numOpenPlayNotifyFunctions >= MAX_OPEN_CLOSE_NOTIFY)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegAppPlayNotify: Can't register open notification %u!",
						  numOpenPlayNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnOpenPlayNotifyFunction[numOpenPlayNotifyFunctions++] = fnOpenPlayNotify;
	}

	/*
	  If a Close Play Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (fnClosePlayNotify != NULL)
	{
		if (numClosePlayNotifyFunctions >= MAX_OPEN_CLOSE_NOTIFY)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegAppPlayNotify: Can't register close notification %u!",
						  numClosePlayNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnClosePlayNotifyFunction[numClosePlayNotifyFunctions++] = fnClosePlayNotify;
	}

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRegConvertHandler -- register Conversion Handler
 *
 * This function is called at initialization time, to save a pointer to the
 * function that handles Metadata Conversions.  This function is called when
 * a Conversion Event must be handled.
 *
 * Only one META_FN_CONVERT_HANDLER function may be registered, for PECM
 * Conversion.  If other types of Conversions are defined in the future, the
 * code will have to be changed to support this.
 *
 * INPUTS
 *		fnConvertHandler		Conversion Handler function
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegConvertHandler	(META_FN_CONVERT_HANDLER	fnConvertHandler)
{

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (ConvertHandlerFunction != NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegConvertHandler: Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	ConvertHandlerFunction = fnConvertHandler;
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRegMinJumpHandler -- register min jump Handler
 *
 * This function is called at initialization time, to save a pointer to the
 * function that calculates min jump for advise mode.  This function is called when
 * the play driver queries min jump for very fast trick modes.
 *
 * Only one META_FN_MIN_JUMP_HANDLER function may be registered.
 *
 * INPUTS
 *		fnMinJumpHandler		Min Jump Handler function
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegMinJumpHandler	(META_FN_MIN_JUMP_HANDLER	fnMinJumpHandler)
{

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (MinJumpHandlerFunction != NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegMinJumpHandler: Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	MinJumpHandlerFunction = fnMinJumpHandler;
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRegGetPolByPacketNumHandler -- register get polarity by packet number Handler
 *
 * This function is called at initialization time, to save a pointer to the
 * function that retreives the polarity for certain packet number.
 *
 * Only one META_FN_POL_BY_PACKET_NUM function may be registered.
 *
 * INPUTS
 *		fnPolByPacketNumHandler		polarity by packet number Handler function
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegGetPolByPacketNumHandler	(META_FN_POL_BY_PACKET_NUM	fnPolByPacketNumHandler)
{

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (PolByPacketNumHandlerFunction != NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegGetPolByPacketNumHandler: Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	PolByPacketNumHandlerFunction = fnPolByPacketNumHandler;
	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaRegPlayNotify -- register Playback notification functions
 *
 * This function is called at initialization time, to save a pointer to a
 * structure of callback functions.  These functions are called when certain
 * events occur during Playback.
 *
 * Up to MAX_PLAY_NOTIFY functions may be registered for notification.
 *
 * INPUTS
 *		pPlayNotifyFuncs	-> structure of notification functions
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegPlayNotify	(META_PLAY_NOTIFY_FUNCS	   *pPlayNotifyFuncs)
{

	if (numPlayNotifyFunctions >= MAX_PLAY_NOTIFY)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegPlayNotify: Can't register play notification %u!",
					  numPlayNotifyFunctions);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aPlayNotifyFunctions[numPlayNotifyFunctions++] = pPlayNotifyFuncs;

	return(META_SUCCESS);
}

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRegRecordNotify -- register Recording notification functions
 *
 * This function is called at initialization time, to save a pointer to a
 * structure of callback functions.  These functions are called when certain
 * events occur during Recording.
 *
 * Up to MAX_RECORD_NOTIFY functions may be registered for notification.
 *
 * INPUTS
 *		pRecordNotifyFuncs	-> structure of notification functions
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRegRecordNotify	(META_RECORD_NOTIFY_FUNCS	   *pRecordNotifyFuncs)
{

	if (numRecordNotifyFunctions >= MAX_RECORD_NOTIFY)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRegRecordNotify: Can't register play notification %u!",
					  numRecordNotifyFunctions);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aRecordNotifyFunctions[numRecordNotifyFunctions++] = pRecordNotifyFuncs;

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupStartRecord -- perform Record Start services
 *
 * This function is called from module meta_rpl, when a recording is started.
 * In response, it
 *	1)	calls the Metadata Manager to start recording Metadata;
 *	2)	attaches to the Context for Recording;
 *	3)	calls all registered Open Notification Functions.
 * The Start/Stop semaphore is acquired at the start of this process, and
 * released only at the end.
 *
 * INPUTS
 *		pConnectionHandle		-> Xconnection for the Recording,
 *								or NULL for a data-only Recording
 *		directoryHandle			platform-specific handle for opening files
 *		appendOffset			number of packets in existing program to be
 *								appended to, or 0 if a new program
 *		fnErrorNotify			error notification function for this Context
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle	if META_SUCCESS, set to new Master Context Handle
 *
 ******************************************************************************/

META_STATUS MetaSupStartRecord	(XCONNECTION			   *pConnectionHandle,
								 META_FILE_DIR				directoryHandle,
								 META_PACKET_NUM			appendOffset,
								 META_FN_RECORD_START_NOTIFY	fnRecordStartNotify,
								 META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify,
								 META_FN_ERROR_NOTIFY		fnErrorNotify,
								 META_CONTEXT			   *pMasterConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_FN_OPEN_REC_NOTIFY	   *pfnNotifyFunction;
	META_CONTEXT				masterConHandle;
	MASTER_CONTEXT_INFO			masterConInfo;

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	if (XI64Equal0(&appendOffset))
	{
		metaStatus = MetaManStartRecord(directoryHandle,
										pStandardRecordParams,
										&masterConHandle);
	}
	else
	{
		metaStatus = MetaManAppendRecord(directoryHandle,
										 pStandardRecordParams,
										 appendOffset,
										 &masterConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	}

	/*
	  If we started successfully, get the Context Descriptor and initialize
	  the attachment count.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaSupStartRecord(con=%x); rec=%x",
					  masterConHandle,
					  pMasterContext->recordAttachCount);
		pMasterContext->masterConHandle		= masterConHandle;
		pMasterContext->recordAttachCount	= 1;
		pPlayContext->playConHandle			= masterConInfo.playConHandle;	
		pPlayContext->playAttachCount		= 1;
		/*
		  Save the notification function.
		 */
		pMasterContext->fnRecordErrorNotify = fnErrorNotify;
		pMasterContext->fnRecordStartNotify = fnRecordStartNotify;
		pMasterContext->fnRecordStopNotify = fnRecordStopNotify;
		/*
		  Unless this is a data-only recording, call each of the open record
		  notification functions, in reverse order of registration.
		 */
		if (pConnectionHandle)
		{
			MetaUtlSetInvalidUI64(&pPlayContext->currentPacket);
			MetaUtlSetInvalidUI64(&pPlayContext->currentTime);
			for (pfnNotifyFunction  = &afnOpenRecordNotifyFunction[numOpenRecordNotifyFunctions-1];
				 pfnNotifyFunction >= &afnOpenRecordNotifyFunction[0];
				 pfnNotifyFunction--)
			{
				(**pfnNotifyFunction) (masterConHandle, *pConnectionHandle, directoryHandle);
			}
		}
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	*pMasterConHandle = masterConHandle;
	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaSupStartPlayback -- perform Playback Start services
 *
 * This function is called from module meta_rpl, when a playback is started.
 * In response, it
 *	1)	calls the Metadata Manager to start playing Metadata;
 *	2)	attaches to the Context for Playback;
 *	3)	calls all registered Open Notification Functions.
 * The Start/Stop semaphore is acquired at the start of this process, and
 * released only at the end.
 *
 * INPUTS
 *		pConnectionHandle		-> Xconnection for the Playback,
 *								or NULL for a data-only Playback
 *		src_url					source of data
 *		dest_url				destination (use) for the data
 *		fnErrorNotify			error notification function for this Context
 *		fnRangeNotify			range notification function for this Context
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPlayConHandle		if META_SUCCESS, set to new Play Context Handle
 *
 ******************************************************************************/

META_STATUS MetaSupStartPlayback	(XCONNECTION			   *pConnectionHandle,
									 META_FILE_DIR			    src_url,
									 const char				   *dest_url,
									 META_FN_ERROR_NOTIFY		fnErrorNotify,
									 META_FN_RANGE_NOTIFY		fnRangeNotify,
									 META_CONTEXT			   *pPlayConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_FN_OPEN_PLAY_NOTIFY	   *pfnNotifyFunction;
	META_CONTEXT				playConHandle;

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	metaStatus = MetaManStartPlay(src_url,
								  dest_url,
								  pStandardPlayParams,
								  &playConHandle);

	/*
	  If we started successfully, get the Context Descriptor and initialize
	  the attachment count.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(playConHandle, &pPlayContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaSupStartPlayback(con=%x); play=%u.",
					  playConHandle,
					  pPlayContext->playAttachCount);
		pPlayContext->playConHandle	  =	playConHandle;
		pPlayContext->playAttachCount = 1;
		/*
		  Save the notification functions.
		 */
		pPlayContext->fnPlaybackErrorNotify	= fnErrorNotify;
		pPlayContext->fnPlaybackRangeNotify	= fnRangeNotify;
		/*
		  Unless this is a data-only Playback,
			-- initialize current position and range allowed by the Verifier.
			-- call each of the open notification functions, in reverse order of
			   registration.
		 */
		if (pConnectionHandle)
		{
			MetaUtlSetInvalidUI64(&pPlayContext->currentPacket);
			MetaUtlSetInvalidUI64(&pPlayContext->currentTime);
			
			for (pfnNotifyFunction  = &afnOpenPlayNotifyFunction[numOpenPlayNotifyFunctions-1];
				 pfnNotifyFunction >= &afnOpenPlayNotifyFunction[0];
				 pfnNotifyFunction--)
			{
				(**pfnNotifyFunction) (playConHandle, *pConnectionHandle, src_url, dest_url);
			}
		}
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	*pPlayConHandle = playConHandle;
	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupDivideRecord -- Divide a Recording
 *
 * This function Divides the Metadata files when a Recording is split in two,
 * with the beginning saved as a new recording (Chopped and Saved).  The
 * function returns a Handle for the new Context, after attaching to the Context
 * for Recording so that the caller may continue to use it.
 *
 * INPUTS
 *		srcMasterConHandle		old recording Context Handle
 *		destDirectory			new recording directory specification
 *		packetOffset			position, within the old recording, of the Divide
 *
 * OUTPUTS
 *		returns					META_SUCCESS if successful, failure status otherwise
 *		pDstMasterConHandle		if META_SUCCESS, set to new Master Context Handle
 *
 ******************************************************************************/

META_STATUS MetaSupDivideRecord	(META_CONTEXT			srcMasterConHandle,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDstMasterConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pDstMstrContext;
	SUP_PLAY_CONTEXT		   *pDstPlayContext;
	META_RECORD_NOTIFY_FUNCS  **ppRecordNotifyFunctions;
	META_FN_RC_CUT_NOTIFY		fnCutNotify;
	META_CONTEXT				dstMasterConHandle;
	MASTER_CONTEXT_INFO			dstMstrConInfo;

	/*
	  First call each notification function that has been registered.
	 */
	for (ppRecordNotifyFunctions = &aRecordNotifyFunctions[0];
		 ppRecordNotifyFunctions < &aRecordNotifyFunctions[numRecordNotifyFunctions];
		 ppRecordNotifyFunctions++)
	{
		fnCutNotify = (*ppRecordNotifyFunctions)->fnCutNotify;
		if (fnCutNotify)
		{
			(*fnCutNotify) (srcMasterConHandle, sourcePacket);
		}
	}

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	/*
	  Divide the old Context as requested.  The initialize the Record Attach
	  Count for the new Context.
	 */
	metaStatus = MetaManDivideRecord(srcMasterConHandle, destDirectory, sourcePacket, &dstMasterConHandle);
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(dstMasterConHandle, XTRUE, &dstMstrConInfo);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(dstMasterConHandle, &pDstMstrContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(dstMstrConInfo.playConHandle, &pDstPlayContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		*pDstMasterConHandle = dstMasterConHandle;
		pDstMstrContext->masterConHandle	= dstMasterConHandle;
		pDstMstrContext->recordAttachCount	= 1;
		pDstPlayContext->playConHandle		= dstMstrConInfo.playConHandle;
		pDstPlayContext->playAttachCount	= 1;
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupStartConversion -- start Metadata files Conversion
 *
 * This function is called, from module meta_srv, to initiate conversion of the
 * Metadata files for a recording.
 * In response, it
 *	1)	calls the Metadata Manager to prepare the data for conversion;
 *	2)	calls the registered Converstion Handler.
 * The Start/Stop semaphore is acquired at the start of this process, and
 * released only at the end.
 *
 * INPUTS
 *		directoryHandle			platform-specific handle for opening files
 *		fnCaConvertEnd			function to report end of conversion process
 *		fnCaConvertProgress		function to report conversion status periodically
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle		if META_SUCCESS, set to Conversion's Master Context
 *
 ******************************************************************************/

META_STATUS MetaSupStartConversion	(META_FILE_DIR				directoryHandle,
									 META_FN_CONVERT_END		fnConvertEnd,
									 META_FN_CONVERT_PROG		fnConvertProgress,
									 META_CONTEXT			   *pMasterConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_CONTEXT				masterConHandle;
	MASTER_CONTEXT_INFO			masterConInfo;

	if (ConvertHandlerFunction == NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupStartConversion: No Conversion Function registered!");
		return(META_FAIL_CONV_NOT_AVAIL);
	}

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	metaStatus = MetaManStartConversion(directoryHandle,
										pStandardRecordParams,
										&masterConHandle);
	/*
	  If we started successfully, get the Context Descriptor.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaSupStartConversion(con=%x); rec=%x",
					  masterConHandle,
					  pMasterContext->recordAttachCount);
		/*
		  The attach counts are not incremented.
		 */
		pMasterContext->masterConHandle	= masterConHandle;
		pPlayContext->playConHandle		= masterConInfo.playConHandle;
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Return the Context, set the function pointers, and start the Conversion!
	 */
	*pMasterConHandle		= masterConHandle;
	ConvertEndFunction		= fnConvertEnd;
	ConvertProgressFunction	= fnConvertProgress;
	(*ConvertHandlerFunction) (masterConHandle, CONVERT_HANDLER_START);
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupAttachRecordData -- Attach to Record to modify data
 *
 * This function is called from module meta_srv, to attach to a (hopefully
 * already Recording) Context in order to modify data in it.  If the desired
 * recording isn't active, it is reopened for Append.
 *
 * INPUTS
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle		if META_SUCCESS, set to new Master Context Handle
 *
 ******************************************************************************/

META_STATUS MetaSupAttachRecordData	(META_FILE_DIR				directoryHandle,
									 META_CONTEXT			   *pMasterConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_CONTEXT				masterConHandle;
	META_PACKET_NUM				appendOffset;
	MASTER_CONTEXT_INFO			masterConInfo;

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	/*
	  Get the Context Handle, opening a Context for Append if it isn't already
	  recording.
	 */
	if ((metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle)) == META_SUCCESS)
	{
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	}
	if ((metaStatus != META_SUCCESS) ||
		(pMasterContext->recordAttachCount == 0))
	{
		MetaUtlSetInvalidUI64(&appendOffset);
		metaStatus = MetaManAppendRecord(directoryHandle,
										 pStandardRecordParams,
										 appendOffset,
										 &masterConHandle);
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = getMasterContext(masterConHandle, &pMasterContext);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaSupAttachRecordData(con=%x); rec=%x.",
					  masterConHandle,
					  pMasterContext->recordAttachCount);
		*pMasterConHandle = masterConHandle;
		/*
		  If there was no recording both handles are null and they will be set 
		  with the handles, otherwise if there is a recording and they are 
		  already set they will be set with the same handles.
		 */
		pMasterContext->masterConHandle	= masterConHandle;
		pPlayContext->playConHandle		= masterConInfo.playConHandle;
		/*
		  If there was no recording both will be 1, otherwise they will be 
		  incremented by 1.
		 */
		pMasterContext->recordAttachCount++;
		pPlayContext->playAttachCount++;
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupConvertFileTime -- Convert Time in Recording File
 *
 * This function is called from module meta_srv, to convert a time offset in a
 * recording.  The function uses an already active Context, if there is one;
 * otherwise, it opens a minimal Context for playback.  All of this is done
 * under the Context Control semaphore, so as not to interfere with any new
 * or already active recording or playback of the same recording.
 *
 * INPUTS
 *		directoryHandle			platform-specific handle for opening files
 *		timeOrigin				constant indicating origin for timeOffset:
 *		timeOffset				new position, relative to timeOrigin
 *									META_ORIGIN_RECORD_BEGIN
 *									META_ORIGIN_FILE_BEGIN
 *									META_ORIGIN_END
 *									META_ORIGIN_FORWARD
 *									META_ORIGIN_BACKWARD
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful and a value for
 *							pPacketNumber has been returned,
 *							failure status otherwise
 *		pNewTime				time (from start of recording) at new position,
 *								if META_SUCCESS
 *		pPacketNumber			packet number at new position,
 *								if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSupConvertFileTime	(META_FILE_DIR				directoryHandle,
									 int						timeOrigin,
									 META_TIME					timeOffset,
									 META_TIME				   *pNewTime,
									 META_PACKET_NUM		   *pPacketNumber)

{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	int							startPlayContext;
	META_CONTEXT				masterConHandle;
	META_CONTEXT				playConHandle;
	META_CONTEXT_OFF			contextOff;
	META_URL					dest_url;

	strcpy(dest_url, "localhost");

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	/*
	  Get the Context Handle, opening a minimal Context for Playback if a
	  Context isn't already open for this recording.
	 */
	startPlayContext = ((metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle)) != META_SUCCESS);
	if (startPlayContext)
	{
		metaStatus = MetaManStartPlay(directoryHandle, dest_url, NULL, &playConHandle);
	}
	else
	{
		/*
		  The Master Context is allocated so there must be a play context, either 
		  a real play context or the play context of the master context.
		 */
		contextOff = 0;
		metaStatus = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
	}
	/*
	  If we've got a Context, convert the time.  Close the Context, if we
	  opened it.
	 */
	if (metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaSupConvertFileTime(con=%x)",
					  playConHandle);
		metaStatus = MetaSupConvertTime(playConHandle, timeOrigin, timeOffset, pNewTime, pPacketNumber);
		
		if ( (metaStatus == META_SUCCESS) 
			|| (metaStatus == META_WARN_AFTER_END)	
			|| (metaStatus == META_WARN_BEFORE_BEGIN))
		{
			metaStatus = META_SUCCESS;
		}

		if (startPlayContext)
		{
			if ((tempStatus = MetaManStopPlay(playConHandle)) != META_SUCCESS)
			{
				metaStatus = tempStatus;
			}
		}
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupGetPacketSizeByDir -- get transport packet size in Recording File
 *
 * This function is called from module meta_srv, to obtain packet sise in a
 * recording.  The function uses an already active Context, if there is one;
 * otherwise, it opens a minimal Context for playback.  All of this is done
 * under the Context Control semaphore, so as not to interfere with any new
 * or already active recording or playback of the same recording.
 *
 * INPUTS
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful and a value for
 *							pPacketNumber has been returned,
 *							failure status otherwise
 *		pLen					transport packet in bytes
 *								if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSupGetPacketSizeByDir(META_FILE_DIR				directoryHandle,
									  unsigned int			   *pLen)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	int							startPlayContext;
	META_CONTEXT				masterConHandle;
	META_CONTEXT				playConHandle;
	META_CONTEXT_OFF			contextOff;
	META_URL					src_url;
	META_URL					dest_url;
	META_TRANSPORT_STREAM_TYPE	transportStreamType;


	strcpy(dest_url, "localhost");

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	/*
	  Get the Context Handle, opening a minimal Context for Playback if a
	  Context isn't already open for this recording.
	 */
	startPlayContext = ((metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle)) != META_SUCCESS);
	if (startPlayContext)
	{
		sprintf(src_url, "file://%s", (char *) directoryHandle);
		metaStatus = MetaManStartPlay(src_url, dest_url, NULL, &playConHandle);
	}
	else
	{
		/*
		  The Master Context is allocated so there must be a play context, either 
		  a real play context or the play context of the master context.
		 */
		contextOff = 0;
		metaStatus = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
	}
	/*
	  If we've got a Context, convert the time.  Close the Context, if we
	  opened it.
	 */
	if (metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaSupGetPacketSizeByDir(con=%x)",
					  playConHandle);

		metaStatus = MetaIndexGetTransportStreamType(playConHandle, &transportStreamType);

		switch (transportStreamType)
		{
			case META_TRANSPORT_STREAM_DSS:
				*pLen = 130;
				break;
			case META_TRANSPORT_STREAM_MPEG2:
				*pLen = 188;
				break;
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetTransportStreamType unknown transport type=%d",
						transportStreamType);
				metaStatus = META_FAIL_INVALID_VALUE;
				break;
		}
		if (startPlayContext)
		{
			if ((tempStatus = MetaManStopPlay(playConHandle)) != META_SUCCESS)
			{
				if (metaStatus == META_SUCCESS)
				{
					metaStatus = tempStatus;
				}
			}
		}
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = tempStatus;
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupGetVideoEncodingTypeByDir -- get video encoding type in Recording File
 *
 * This function is called from module meta_srv, to obtain video encoding type in a
 * recording.  The function uses an already active Context, if there is one;
 * otherwise, it opens a minimal Context for playback.  All of this is done
 * under the Context Control semaphore, so as not to interfere with any new
 * or already active recording or playback of the same recording.
 *
 * INPUTS
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful and a value for
 *							pPacketNumber has been returned,
 *							failure status otherwise
 *		pVEncType				video encoding type
 *								if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSupGetVideoEncodingTypeByDir(META_FILE_DIR				directoryHandle,
											 XSTREAM_ENCODING_TYPE	   *pVEncType)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	int							startPlayContext;
	META_CONTEXT				masterConHandle;
	META_CONTEXT				playConHandle;
	META_CONTEXT_OFF			contextOff;
	META_URL					src_url;
	META_URL					dest_url;
	META_ENCODING_STREAM_TYPE	encodingType;


	strcpy(dest_url, "localhost");

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	/*
	  Get the Context Handle, opening a minimal Context for Playback if a
	  Context isn't already open for this recording.
	 */
	startPlayContext = ((metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle)) != META_SUCCESS);
	if (startPlayContext)
	{
		sprintf(src_url, "file://%s", (char *) directoryHandle);
		metaStatus = MetaManStartPlay(src_url, dest_url, NULL, &playConHandle);
	}
	else
	{
		/*
		  The Master Context is allocated so there must be a play context, either 
		  a real play context or the play context of the master context.
		 */
		contextOff = 0;
		metaStatus = MetaUtlGetNextPlayContext(masterConHandle, &contextOff, &playConHandle);
	}
	/*
	  If we've got a Context, convert the time.  Close the Context, if we
	  opened it.
	 */
	if (metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaSupGetVideoEncodingTypeByDir(con=%x)",
					  playConHandle);

		metaStatus = MetaIndexGetVideoEncodingType(playConHandle, &encodingType);

		switch (encodingType)
		{
			case META_ENCODING_STREAM_MPEG2:
				*pVEncType = XSTREAM_ENCODING_TYPE_VIDEO_H262;
				break;
			case META_ENCODING_STREAM_AVC:
				*pVEncType = XSTREAM_ENCODING_TYPE_VIDEO_H264;
				break;
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetEncodingType unknown transport type=%d",
						encodingType);
				metaStatus = META_FAIL_INVALID_VALUE;
				break;
		}
		if (startPlayContext)
		{
			if ((tempStatus = MetaManStopPlay(playConHandle)) != META_SUCCESS)
			{
				if (metaStatus == META_SUCCESS)
				{
					metaStatus = tempStatus;
				}
			}
		}
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = tempStatus;
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupCutRecordStart -- cut start of recording
 *
 * This function is called to remove the Metadata associated with the beginning
 * of a recording.  It calls a function to do this, after calling all
 * functions that have been registered for notification of this.
 *
 * INPUTS
 *		masterConHandle			Master Context handle
 *		packetNumber			point before which to remove Metadata
 *
 * OUTPUTS
 *		returns				META_SUCCESS if no errors encountered,
 *							failure status if there were
 *
 ******************************************************************************/

META_STATUS MetaSupCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber)
{
	META_STATUS					metaStatus;
	META_RECORD_NOTIFY_FUNCS  **ppRecordNotifyFunctions;
	META_FN_RC_CUT_NOTIFY		fnCutNotify;

	/*
	  First call each notification function that has been registered.
	 */
	for (ppRecordNotifyFunctions = &aRecordNotifyFunctions[0];
		 ppRecordNotifyFunctions < &aRecordNotifyFunctions[numRecordNotifyFunctions];
		 ppRecordNotifyFunctions++)
	{
		fnCutNotify = (*ppRecordNotifyFunctions)->fnCutNotify;
		if (fnCutNotify)
		{
			(*fnCutNotify) (masterConHandle, packetNumber);
		}
	}

	/*
	  Perform the Cut, returning on error.
	 */
	if ((metaStatus = MetaManCutRecordStart(masterConHandle, packetNumber)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupStopRecord -- perform Record Stop services
 *
 * This function is called from module meta_rpl, when a recording is stopped.
 * In response, it
 *	1)	calls all registered Close Notification Functions;
 *	2)	detaches from the Context for Recording.
 *
 * INPUTS
 *		masterConHandle			Metadata Context
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupStopRecord	(META_CONTEXT				masterConHandle)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	META_FN_CLOSE_NOTIFY	   *pfnNotifyFunction;

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Call each of the close notification functions, in order of registration.
	 */
	for (pfnNotifyFunction = &afnCloseRecordNotifyFunction[0];
		 pfnNotifyFunction < &afnCloseRecordNotifyFunction[numCloseRecordNotifyFunctions];
		 pfnNotifyFunction++)
	{
		(**pfnNotifyFunction) (masterConHandle);
	}

	if ((metaStatus = MetaRecordDetach(masterConHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaSupStopPlayback -- perform Playback Stop services
 *
 * This function is called from module meta_rpl, when a playback is stopped.
 * In response, it
 *	1)	calls all registered Close Notification Functions;
 *	2)	detaches from the Context for Playback.
 *
 * INPUTS
 *		playConHandle			Metadata Context
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupStopPlayback	(META_CONTEXT				playConHandle)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_FN_CLOSE_NOTIFY	   *pfnNotifyFunction;

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Call each of the close play notification functions, in order of registration.
	 */
	for (pfnNotifyFunction = &afnClosePlayNotifyFunction[0];
		 pfnNotifyFunction < &afnClosePlayNotifyFunction[numClosePlayNotifyFunctions];
		 pfnNotifyFunction++)
	{
		(**pfnNotifyFunction) (playConHandle);
	}

	if ((metaStatus = MetaPlayDetach(playConHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupStopConversion -- stop Metadata files Conversion
 *
 * This function is called, from module meta_srv, to stop an active conversion
 * that was started by a call to MetaSupStartConversion.  In response, it calls
 * the registered Converstion Handler to stop the conversion.
 *
 * INPUTS
 *		masterConHandle			Metadata Context of Conversion
 *		resumeAllowed			True if we may resume later from where we are
 *								leaving off now, False if not
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle			if META_SUCCESS, set to Conversion's Context
 *
 ******************************************************************************/

META_STATUS MetaSupStopConversion	(META_CONTEXT			masterConHandle,
									 XBOOL					resumeLater)
{

	if (ConvertHandlerFunction == NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupStopConversion: No Conversion Function registered!");
		return(META_FAIL_CONV_NOT_AVAIL);
	}

	/*
	  Call the Handler and return to the caller.
	 */
	(*ConvertHandlerFunction) (masterConHandle, CONVERT_HANDLER_STOP);
	return(META_SUCCESS);
}

#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaAbortRecord -- abort a Record session
 *
 * This function is called, from within the Metadata, to request that a Record
 * session be aborted.  This is done by calling the Record Driver's error 
 * notification functions.
 *
 * INPUTS
 *		masterConHandle		Master Context Handle
 *		errorType			error type to be reported
 *		errorStatus			error status to be reported
 *		packetNumber		packet number within the Recording,
 *							or 'Invalid Value' if not available
 *		time				time within the Recording,
 *							or META_MAX_TIME if not available
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaAbortRecord	(META_CONTEXT			masterConHandle,
							 META_ERROR_TYPE		errorType,
							 META_STATUS			errorStatus,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				time)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;

	MetaUtlPrintf(META_MESSAGE_ERROR, "MetaAbortRecord(con=%x,typ=%u,stat=%u,pkt=%s,tim=%s)",
				  masterConHandle,
				  errorType,
				  errorStatus,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				  MetaUtlXi64ToHex(time, hex64Buffer2));

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Perhaps we should have a way of deriving packetNumber and/or time, if not
	  supplied to us.  For now, just set to zero.
	 */
	if (MetaUtlTestInvalidUI64(&packetNumber))
	{
		XI64SetLong(&packetNumber, 0, 0);
	}
	if (MetaUtlTestInvalidUI64(&time))
	{
		XI64SetLong(&time, 0, 0);
	}

	/*
	  If an event notification function has been registered, call it. 
	  Make sure that the function is called only once for a given session.
	 */
	if (pMasterContext->fnRecordErrorNotify)
	{
		(*pMasterContext->fnRecordErrorNotify) (masterConHandle, errorType, errorStatus, packetNumber, time);
		pMasterContext->fnRecordErrorNotify = NULL;
	}

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaAbortPlay -- abort a Play session
 *
 * This function is called, from within the Metadata, to request that a Play 
 * session be aborted.  This is done by calling the Play Driver's error 
 * notification functions.
 *
 * INPUTS
 *		playConHandle		Play Context Handle
 *		errorType			error type to be reported
 *		errorStatus			error status to be reported
 *		packetNumber		packet number within the Recording/Playback,
 *							or 'Invalid Value' if not available
 *		time				time within the Recording/Playback,
 *							or META_MAX_TIME if not available
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaAbortPlay	(META_CONTEXT			playConHandle,
							 META_ERROR_TYPE		errorType,
							 META_STATUS			errorStatus,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				time)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;

	MetaUtlPrintf(META_MESSAGE_ERROR, "MetaAbortPlay(con=%x,typ=%u,stat=%u,pkt=%s,tim=%s)",
				  playConHandle,
				  errorType,
				  errorStatus,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				  MetaUtlXi64ToHex(time, hex64Buffer2));

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Perhaps we should have a way of deriving packetNumber and/or time, if not
	  supplied to us.  For now, just set to zero.
	 */
	if (MetaUtlTestInvalidUI64(&packetNumber))
	{
		XI64SetLong(&packetNumber, 0, 0);
	}
	if (MetaUtlTestInvalidUI64(&time))
	{
		XI64SetLong(&time, 0, 0);
	}

	/*
	  If an event notification function has been registered, call it.
	  Make sure that the function is called only once for a given session.
	 */
	if (pPlayContext->fnPlaybackErrorNotify)
	{
		(*pPlayContext->fnPlaybackErrorNotify) (playConHandle, errorType, errorStatus, packetNumber, time);
		pPlayContext->fnPlaybackErrorNotify = NULL;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaSupAdviseRange -- advise on upcoming distant position jump
 *
 * This function is called from the Play Driver, via meta_rpl, to give advanced 
 * warning on an upcoming jump to a distant position.  
 *
 * The function passes the advise to the task, which in turn passes it to all functions
 * that have been registered to receive it.
 *
 * INPUTS
 *		contextHandle		Handle of the Playing Context
 *		rangeStart			start of distant range
 *		rangeLength			number of bytes in distant range
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaSupAdviseRange	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		rangeStart,
								 META_PACKET_NUM		rangeLength)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId								= MSG_ADVISE_RANGE;
	taskMsg.playConHandle						= playConHandle;
	taskMsg.perMsgData.adviseRange.rangeStart   = rangeStart;
	taskMsg.perMsgData.adviseRange.rangeLength	= rangeLength;
	return(sendMessageToTask(&taskMsg));
}

/******************************************************************************
 *
 * MetaSupSetPlaybackRangeMode -- set range mode for Playback.
 *
 * This function is called from the Play Driver, via meta_rpl, to set the mode
 * for preparing and reporting the playback range.
 *
 * The function passes the request to the task, which in turn passes it to all
 * functions that have been registered to receive it.  The extra step ensures
 * that the request is not processed before a Set Playback Position call that
 * preceded it.
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *		mode				playback range mode 
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaSupSetPlaybackRangeMode	(META_CONTEXT				playConHandle,
										 META_PLAYBACK_RANGE_MODE	mode)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId								= MSG_SET_PLAY_RANGE_MODE;
	taskMsg.playConHandle						= playConHandle;
	taskMsg.perMsgData.playRangeMode			= mode;
	return(sendMessageToTask(&taskMsg));
}

/******************************************************************************
 *
 * MetaSupNotifyPlayRangeRequest -- request a range for Playback
 *
 * This function is called from the Play Driver, via meta_rpl, to request that
 * the Metadata make a specified Range of the recording available for Playback.
 *
 * The function passes the request to the task, which in turn passes it to all
 * functions that have been registered to receive it.  The extra step ensures
 * that the request is not processed before a Set Playback Position call that
 * preceded it.
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *		rangeStart			start of requested range
 *		rangeLength			number of bytes in requested range
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaSupNotifyPlayRangeRequest	(META_CONTEXT			playConHandle,
											 META_PACKET_NUM		rangeStart,
											 META_PACKET_NUM		rangeLength)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId								= MSG_REQUEST_RANGE;
	taskMsg.playConHandle						= playConHandle;
	taskMsg.perMsgData.rangeData.rangeStart		= rangeStart;
	taskMsg.perMsgData.rangeData.rangeLength	= rangeLength;
	return(sendMessageToTask(&taskMsg));
}

/******************************************************************************
 *
 * MetaSupGetNextEntriesByTypePacketNum -- request a range for Playback
 *
 * This function is called from the Play Driver, via meta_rpl, to request index
 * entries from a specific position.
 *
 * INPUTS
 *		playConHandle			Handle of the Playing Context
 *		requestedEntryCount		The number of entries requested
 *		type					The entry type
 *      condition               Additional conditions for the query
 *		pPacketNumber			query position 
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *		pEntryArray			-> entry array
 *		pReturnedEntryCount	-> number of entries returned
 *		pPacketNumber		adjusted query position
 *
 ******************************************************************************/
META_STATUS MetaSupGetNextEntriesByTypePacketNum	(META_CONTEXT			playConHandle,
														 unsigned int			requestedEntryCount,
														 META_ENTRY_TYPE		type,
														 META_CONDITION         *pCondition,
														 META_PACKET_NUM	   *pPacketNum,
														 META_ENTRY			   *pEntryArray,
														 unsigned int		   *pReturnedEntryCount,
														 unsigned int		   *pPopulatedEntryCount)
{
	META_STATUS				metaStatus;
	META_HEX64				hex64Buffer;
	int						refPol;
	int						pol;
	META_PACKET_NUM			refPolStartPacketNum;
	META_PACKET_NUM			refPolEndPacketNum;
	META_PACKET_NUM			polStartPacketNum;
	META_PACKET_NUM			polEndPacketNum;
	META_PACKET_NUM			frameEndPacketNum;
	XI64					one64;
	unsigned int			i;


	MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaSupGetNextEntriesByTypePacketNum entering playCon=%x packetNum=%s entryCount=%d",
			playConHandle,
			MetaUtlXi64ToHex(*pPacketNum, hex64Buffer),
			requestedEntryCount);

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
			case META_CONDITION_ADVISE_SCAN_MODE:

				MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaSupGetNextEntriesByTypePacketNum condition ADVISE_SCAN_MODE base=%s minEntries=%d",
						MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer),
						pCondition->conditionParams.scanMode.minEntryCount);

				/* the 'real' function does not return status */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, pCondition->conditionParams.scanMode.basePacketNumber, &refPol, &refPolStartPacketNum, &refPolEndPacketNum)) != META_SUCCESS)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetNextEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer));
					return (metaStatus);
				}
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, &pol, &polStartPacketNum, &polEndPacketNum)) != META_SUCCESS)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetNextEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				/* if nether ref position and target position are clear and they have same polarity, adjust target */
				if ((pol != SCRAMBLING_NONE && refPol != SCRAMBLING_NONE) &&
					(pol == refPol))
				{
					/* the adjusted target is returned to caller to ensure it knows about the adjustment */
					XI64SetLong(&one64, 0, 1);
					XI64Add(pPacketNum, &polEndPacketNum, &one64);
				}
				break;
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetNextEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
				break;
		}
	}

	if ((metaStatus = MetaSupGetNextEntriesByType (playConHandle, 
											requestedEntryCount, 
											type, 
											*pPacketNum, 
											pEntryArray,
										    pReturnedEntryCount)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetNextEntriesByTypePacketNum: MetaSupGetNextEntriesByType ret %d",
					metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "MetaSupGetNextEntriesByTypePacketNum req %u, ret %u; first packet %s.",
				requestedEntryCount,
				*pReturnedEntryCount,
				((*pReturnedEntryCount > 0) ? MetaUtlXi64ToHex(pEntryArray[0].packetNum, hex64Buffer) : "-"));

	*pPopulatedEntryCount = *pReturnedEntryCount;

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
			case META_CONDITION_ADVISE_SCAN_MODE:
				/* newPositionPcktNum may have changed so update polEndPacketNum */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, NULL, NULL, &polEndPacketNum)) != META_SUCCESS)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetNextEntriesByTypePacketNum failed to get pol end for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				for (i = 0; i < *pReturnedEntryCount; i++)
				{
					XI64SetLong(&frameEndPacketNum, 0, pEntryArray[i].frameLength);
					XI64Add(&frameEndPacketNum, &frameEndPacketNum, &pEntryArray[i].packetNum);
					/* if frame ends before key period ends, truncate number of returned frames */
					if (!XI64GE(&polEndPacketNum, &frameEndPacketNum))
					{
						/* i = number of valid entries until now, not including currently insected frame */
						*pReturnedEntryCount = i;
						break;
					}
				}

				break;
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetNextEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
				break;
		}
	}

		/* check if need to remove some entries due to added conditions */
	return(metaStatus);

}

/******************************************************************************
 *
 * MetaSupGetPreviousEntriesByTypePacketNum -- request a range for Playback
 *
 * This function is called from the Play Driver, via meta_rpl, to request index
 * entries from a specific position.
 *
 * INPUTS
 *		playConHandle			Handle of the Playing Context
 *		requestedEntryCount		The number of entries requested
 *		type					The entry type
 *      condition               Additional conditions for the query
 *		packetNumber			query position 
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *		pEntryArray			-> entry array
 *		pReturnedEntryCount	-> number of entries returned
 *		pPacketNum			adjusted query position
 *
 ******************************************************************************/
META_STATUS MetaSupGetPreviousEntriesByTypePacketNum	(META_CONTEXT			playConHandle,
														 unsigned int			requestedEntryCount,
														 META_ENTRY_TYPE		type,
														 META_CONDITION         *pCondition,
														 META_PACKET_NUM	   *pPacketNum,
														 META_ENTRY			   *pEntryArray,
														 unsigned int		   *pReturnedEntryCount,
														 unsigned int		   *pPopulatedEntryCount)
{
	META_STATUS				metaStatus;
	META_HEX64				hex64Buffer;
	int						refPol;
	int						pol;
	META_PACKET_NUM			refPolStartPacketNum;
	META_PACKET_NUM			refPolEndPacketNum;
	META_PACKET_NUM			polStartPacketNum;
	META_PACKET_NUM			polEndPacketNum;
	XI64					one64;
	unsigned int			i;


	MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaSupGetPreviousEntriesByTypePacketNum entering playCon=%x packetNum=%s entryCount=%d",
			playConHandle,
			MetaUtlXi64ToHex(*pPacketNum, hex64Buffer),
			requestedEntryCount);

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
			case META_CONDITION_ADVISE_SCAN_MODE:

				MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaSupGetPreviousEntriesByTypePacketNum condition ADVISE_SCAN_MODE base=%s minEntries=%d",
						MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer),
						pCondition->conditionParams.scanMode.minEntryCount);

				/* the 'real' function does not return status */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, pCondition->conditionParams.scanMode.basePacketNumber, &refPol, &refPolStartPacketNum, &refPolEndPacketNum)) != META_SUCCESS)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer));
					return (metaStatus);
				}
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, &pol, &polStartPacketNum, &polEndPacketNum)) != META_SUCCESS)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				/* if nether ref position and target position are clear and they have same polarity, adjust target */
				if ((pol != SCRAMBLING_NONE && refPol != SCRAMBLING_NONE) &&
					(pol == refPol))
				{
					/* the adjusted target is returned to caller to ensure it knows about the adjustment */
					XI64SetLong(&one64, 0, 1);
					XI64Sub(pPacketNum, &polStartPacketNum, &one64);
				}
				break;
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPreviousEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
				break;
		}
	}

	if ((metaStatus = MetaSupGetPreviousEntriesByType (playConHandle, 
													requestedEntryCount, 
													type, 
													*pPacketNum, 
													pEntryArray,
												    pReturnedEntryCount)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPreviousEntriesByTypePacketNum: MetaSupGetNextEntriesByType ret %d",
					metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "MetaSupGetPreviousEntriesByTypePacketNum req %u, ret %u; first packet %s.",
				requestedEntryCount,
				*pReturnedEntryCount,
				((*pReturnedEntryCount > 0) ? MetaUtlXi64ToHex(pEntryArray[0].packetNum, hex64Buffer) : "-"));

	*pPopulatedEntryCount = *pReturnedEntryCount;

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
			case META_CONDITION_ADVISE_SCAN_MODE:
				/* newPositionPcktNum may have changed so update polEndPacketNum */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, NULL, &polStartPacketNum, NULL)) != META_SUCCESS)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol start for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				for (i = 0; i < *pReturnedEntryCount; i++)
				{
					/* if frame starts before key period, truncate number of returned frames */
					if (!XI64GE(&pEntryArray[i].packetNum, &polStartPacketNum))
					{
						/* i = number of valid entries until now, not including currently insected frame */
						*pReturnedEntryCount = i;
						break;
					}
				}

				break;
			default:
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPreviousEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
				break;
		}
	}

		/* check if need to remove some entries due to added conditions */
	return(metaStatus);

}

/******************************************************************************
 *
 * MetaSupNotifyPlaySpeedReport -- report Playback speed and direction
 *
 * This function is called from the Play Driver, via meta_rpl, to report that it
 * will now start Playing the specified Context at the specified speed.
 *
 * The function passes the report to the task, which in turn passes it to all
 * functions that have been registered to receive it.  The extra step ensures
 * that the report is not processed before a Set Playback Position call that
 * preceded it.
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *		playbackSpeed		new speed, in multiples of 1/1000 normal speed;
 *							sign indicates direction
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaSupNotifyPlaySpeedReport	(META_CONTEXT			playConHandle,
											 int					playbackSpeed)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId						= MSG_REPORT_SPEED;
	taskMsg.playConHandle				= playConHandle;
	taskMsg.perMsgData.playbackSpeed	= playbackSpeed;
	return(sendMessageToTask(&taskMsg));
}


/******************************************************************************
 *
 * MetaSchedAssignNotify -- Assignment Notification Function scheduler
 *
 * This function is called at Playback time, when a new Assignment to a
 * Variable goes into effect.  The function responds by passing the parameters
 * to the task, for callback to the requested Assignment Notification Function.
 *
 * This extra step is necessary because an Assignment Notification Function
 * cannot retrieve information about the Assignment in the same task context.
 * When that restriction is removed, this function will be redundant.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		variableHandle		the Variable with the new Assignment
 *		assignHandle		the Variable's new Assignment
 *		fnAssignNotify		the Assignment Notification Callback function
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

void MetaSchedAssignNotify	(META_CONTEXT			playConHandle,
							 META_VARIABLE			variableHandle,
							 META_ASSIGNMENT		assignHandle,
							 META_FN_ASSIGN_NOTIFY	fnAssignNotify)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId									= MSG_PMT_ASSIGN_NOTIFY;
	taskMsg.playConHandle							= playConHandle;
	taskMsg.perMsgData.notifyData.variableHandle	= variableHandle;
	taskMsg.perMsgData.notifyData.assignHandle		= assignHandle;
	taskMsg.perMsgData.notifyData.fnAssignNotify	= fnAssignNotify;
	sendMessageToTask(&taskMsg);
}


/******************************************************************************
 *
 * MetaSupSetPlaybackPacket -- set Playing position by packet
 *
 * This function is called to set the current position of a Playing program to
 * the specified packet number.
 *
 * The function sends a message to the task, which actually sets the position.
 *
 * INPUTS
 *		playConHandle			Playing Context handle
 *		packetNumber			new position
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupSetPlaybackPacket	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;

	/*
	  Get the Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId					= MSG_SET_POS_BY_PACKET;
	taskMsg.playConHandle			= playConHandle;
	taskMsg.perMsgData.packetNumber	= packetNumber;
	if ((metaStatus = sendMessageToTask(&taskMsg)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* 
	  If this is the first time the play driver sets a position, call 
	  the range notification function with the entire range
	  */
	if(MetaUtlTestInvalidUI64(&pPlayContext->currentPacket))
	{
		reportInitialPlayRange(playConHandle);
	}

	/*
	  Set the current packet number, and invalidate the current time.
	 */
	NDS_OS_Enter_Critical();
	pPlayContext->currentPacket	= packetNumber;
	MetaUtlSetInvalidUI64(&pPlayContext->currentTime);
	NDS_OS_Exit_Critical();

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupSetPlaybackTime -- set Playing position by time
 *
 * This function is called to set the current position of a Playing program to
 * the specified time.
 *
 * The function converts the time to a packet number and passes this in a
 * message to the task, which actually sets the position.
 *
 * INPUTS
 *		playConHandle			Playing Context handle
 *		time					new position, in milliseconds
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *		pPacketNumber			-> new position, in packets, unless NULL
 *
 ******************************************************************************/

META_STATUS MetaSupSetPlaybackTime	(META_CONTEXT			playConHandle,
									 META_TIME				time,
									 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;
	META_PLAYBACK_TYPE			playType;

	if (metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* 
	  fail on need to update variables for client (or invalid) playbacks 
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupSetPlaybackTime: called on Context=%x playback type=%d!",
					  playConHandle,
					  playType);
		return(META_FAIL_NO_CLIENT_SUPPORT);
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId			= MSG_SET_POS_BY_PACKET;
	taskMsg.playConHandle	= playConHandle;

	metaStatus = MetaIndexGetOffset(playConHandle, time, &taskMsg.perMsgData.packetNumber);

	if (( metaStatus != META_SUCCESS) 
		&& (metaStatus != META_WARN_AFTER_END) 
		&& (metaStatus != META_WARN_BEFORE_BEGIN))
	{
		return(metaStatus);
	}
	if ((metaStatus = sendMessageToTask(&taskMsg)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if (pPacketNumber)
	{
		*pPacketNumber = taskMsg.perMsgData.packetNumber;
	}

	/* 
	  If this is the first time the play driver sets a position, call 
	  the range notification function with the entire range
	  */
	if(MetaUtlTestInvalidUI64(&pPlayContext->currentPacket))
	{
		reportInitialPlayRange(playConHandle);
	}

	/*
	  Set the current packet number and time.
	 */
	NDS_OS_Enter_Critical();
	pPlayContext->currentPacket	= taskMsg.perMsgData.packetNumber;
	pPlayContext->currentTime	= time;
	NDS_OS_Exit_Critical();

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupSetPlaybackTimeByType -- set Playing position by time for a given 
 *								   type of entry
 *
 * This function is called to set the current position of a Playing program to
 * the given type of entry before the specified time.
 *
 * The function converts the time to a packet number and passes this in a
 * message to the task, which actually sets the position.
 *
 * INPUTS
 *		playConHandle			Playing Context handle
 *		time					new position, in milliseconds
 *		type					the entry type
 *
 * OUTPUTS
 *		returns		META_SUCCESS if entry for the given time is returned,
 *					META_WARN_BEFORE_BEGIN if entry is returned but the given time
 *					is before the first entry or before the cut point, or the
 *					first suitable entry is after the given time.
 *					META_WARN_AFTER_END if entry is returned but the given time
 *					is after the last suitable entry
 *                  META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type was not found
 *                  failure status otherwise
 *		pEntry		-> the chosen entry if META_SUCCESS or META_WARN_AFTER_END
 *					   or META_WARN_BEFORE_BEGIN
 *
 ******************************************************************************/

META_STATUS MetaSupSetPlaybackTimeByType   (META_CONTEXT			playConHandle,
											META_TIME				time,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry)
{
	META_STATUS					metaStatus;
	int							osStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;
	META_ENTRY					entry;
	META_PLAYBACK_TYPE			playType;

	if (metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* 
	  fail on need to update variables for client (or invalid) playbacks 
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupSetPlaybackTimeByType: called on Context=%x playback type=%d!",
					  playConHandle,
					  playType);
		return(META_FAIL_NO_CLIENT_SUPPORT);
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Copy the parameters into a message, for the Task.
	 */
	taskMsg.msgId			= MSG_SET_POS_BY_PACKET;
	taskMsg.playConHandle	= playConHandle;
	metaStatus = MetaIndexGetEntryByTimeType(playConHandle, time, type, &entry);

	if (   metaStatus != META_SUCCESS 
		&& metaStatus != META_WARN_BEFORE_BEGIN 
		&& metaStatus != META_WARN_AFTER_END)
	{
		return(metaStatus);
	}

	taskMsg.perMsgData.packetNumber = entry.packetNum;

	/*
	  Now send the message to the Task, for it to process the request.
	 */
	if ((osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, &taskMsg, sizeof(taskMsg))) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupSetPlaybackTimeType: NDS_OS_Send_MessageEx returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	if(pEntry)
	{
		(*pEntry) = entry;
	}

	/* 
	  If this is the first time the play driver sets a position, call 
	  the range notification function with the entire range
	  */
	if(MetaUtlTestInvalidUI64(&pPlayContext->currentPacket))
	{
		reportInitialPlayRange(playConHandle);
	}

	/*
	  Set the current packet number and time.
	 */
	NDS_OS_Enter_Critical();
	pPlayContext->currentPacket	= entry.packetNum;
	pPlayContext->currentTime	= entry.time;
	NDS_OS_Exit_Critical();

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupGetNextEntriesByType -- Support for getting the next entries of 
 *								  a given type
 *
 * This function returns the next entries of a given type from the current
 * playback position
 *
 * INPUTS
 *		playConHandle			Playing Context handle
 *		requestedEntryCount		The number of entries requested
 *		type					the entry type	
 *      packetNumber            the packet number from which to get the 
 *                              previous entry..
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *		pEntryArray			-> entry array
 *		pReturnedEntryCount	-> number of entries returned
 *
 ******************************************************************************/
META_STATUS MetaSupGetNextEntriesByType  (META_CONTEXT		playConHandle,
										  unsigned int		requestedEntryCount,
										  META_ENTRY_TYPE	type,
										  META_PACKET_NUM   packetNumber,
										  META_ENTRY		*pEntryArray,
										  unsigned int		*pReturnedEntryCount)
{
				
	META_PLAYBACK_TYPE			playType;
	META_STATUS					metaStatus;

	if (metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* 
	  fail on need to update variables for client (or invalid) playbacks 
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetNextEntriesByType: called on Context=%x playback type=%d!",
					  playConHandle,
					  playType);
		return(META_FAIL_NO_CLIENT_SUPPORT);
	}

	/*
	  Get the next entries using the packet number received.
	 */
	return(MetaIndexGetNextEntries (playConHandle,
									packetNumber,
									requestedEntryCount, 
									type,
									pEntryArray,
									pReturnedEntryCount));
	
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupGetPreviousEntriesByType -- Support for getting the previous entries of 
 *									  a given type
 *
 * This function returns the entries of a given type at or preceding the current
 * playback position
 *
 * INPUTS
 *		playConHandle			Playing Context handle
 *		requestedEntryCount		The number of entries requested
 *		type					the entry type
 *      packetNumber            the packet number from which to get the 
 *                              previous entry.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							other failure status otherwise
 *		pEntryArray			-> entry array
 *		pReturnedEntryCount	-> number of entries returned
 *
 ******************************************************************************/
META_STATUS MetaSupGetPreviousEntriesByType    (META_CONTEXT		playConHandle,
											    unsigned int		requestedEntryCount,
												META_ENTRY_TYPE		type,
												META_PACKET_NUM     packetNumber,
												META_ENTRY			*pEntryArray,
												unsigned int		*pReturnedEntryCount)
{
	META_PLAYBACK_TYPE			playType;
	META_STATUS					metaStatus;

	if (metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* 
	  fail on need to update variables for client (or invalid) playbacks 
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPreviousEntriesByType: called on Context=%x playback type=%d!",
					  playConHandle,
					  playType);
		return(META_FAIL_NO_CLIENT_SUPPORT);
	}

	/*
	  Get the previous entries using the packet number received.
	 */	
	return(MetaIndexGetPreviousEntries (playConHandle,
										packetNumber,
										requestedEntryCount,
										type,
										pEntryArray,
										pReturnedEntryCount));
	
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupConvertTime -- convert Playing program time
 *
 * This function is called to convert a time, relative to the specified origin,
 * to an absolute (from the start of the recording) time and packet number.
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *		timeOrigin			constant indicating origin for timeOffset:
 *		timeOffset			new position, relative to timeOrigin
 *								META_ORIGIN_RECORD_BEGIN
 *								META_ORIGIN_FILE_BEGIN
 *								META_ORIGIN_END
 *								META_ORIGIN_FORWARD
 *								META_ORIGIN_BACKWARD
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful and values for
 *						pNewTime and pPacketNumber have been returned,
 *						failure status otherwise
 *		pNewTime			time (from start of recording) at new position,
 *							if META_SUCCESS
 *		pPacketNumber		packet number at new position,
 *							if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSupConvertTime	(META_CONTEXT			playConHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS				status;
	META_STATUS				endStatus;
	META_TIME				absoluteTime;
	META_PACKET_NUM			basePacket;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_TIME				currentTime;
	META_PACKET_NUM			currentPacketNum;
	META_PACKET_NUM         pktNum;

	/*
	  Set absoluteTime to the base time, according to timeOrigin.
	 */
	switch(timeOrigin)
	{
	case META_ORIGIN_RECORD_BEGIN:
		XI64SetLong(&absoluteTime, 0, 0);
		break;
	case META_ORIGIN_FILE_BEGIN:
		XI64SetLong(&basePacket, 0, 0);
		
		status = MetaIndexGetTime(playConHandle, basePacket, &absoluteTime);
		
		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END)	
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
		break;
	case META_ORIGIN_END:
		MetaUtlSetInvalidUI64(&basePacket);
		
		status = MetaIndexGetTime(playConHandle, basePacket, &absoluteTime);
		
		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END)	
			&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
		break;
	case META_ORIGIN_FORWARD:
	case META_ORIGIN_BACKWARD:
		if ((status = MetaSupGetPlaybackPosition(playConHandle, NULL, &absoluteTime)) != META_SUCCESS)
		{
			return(status);
		}
		break;
	default:
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupConvertTime: Invalid time origin %d!",
					  timeOrigin);
		return(META_FAIL_INVALID_TIME);
	}

	/*
	  Now add or subtract the offset, according to timeOrigin, returning the
	  result.
	 */
	switch(timeOrigin)
	{
	case META_ORIGIN_RECORD_BEGIN:
	case META_ORIGIN_FILE_BEGIN:
	case META_ORIGIN_FORWARD:
		XI64Add(&absoluteTime, &absoluteTime, &timeOffset);
		break;
	case META_ORIGIN_END:
	case META_ORIGIN_BACKWARD:
		/*
		  If timeOffset would put absoluteTime before the start of the recording,
		  set absoluteTime to the start.  Otherwise, set it as requested.
		 */
		if (XI64GE(&absoluteTime, &timeOffset))
		{
			XI64Sub(&absoluteTime, &absoluteTime, &timeOffset);
		}
		else
		{
			XI64SetLong(&absoluteTime, 0, 0);
		}
		break;
	default:
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupConvertTime: Invalid time origin %d!",
					  timeOrigin);
		return(META_FAIL_INVALID_TIME);
	}

	/*
	  Return the time and/or convert it to a packet number, as requested.
	 */
	
	/*
		Get the offset which corresponds to the calculated time.
		If the time is before the first entry or after the last one,
		re-calculate the time with the appropriate received packet number.
	*/
	status = MetaIndexGetOffset(playConHandle, absoluteTime, &pktNum);

	if ( (status != META_SUCCESS) 
		&& (status != META_WARN_AFTER_END) 
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}

	else if ( (status == META_WARN_AFTER_END) || (status == META_WARN_BEFORE_BEGIN))
	{
        endStatus = status;
        
		status = MetaIndexGetTime(playConHandle, pktNum, &absoluteTime);

		if ( (status != META_SUCCESS) 
			&& (status != META_WARN_AFTER_END) 
			&& (status != META_WARN_BEFORE_BEGIN) )
		{
			return(status);
		}
	}
	else
	{
		endStatus = status;
	}
	
	if (pNewTime)
	{
		*pNewTime = absoluteTime;
	}

	if (pPacketNumber)
	{		
		/* if absoluteTime exactly matches current time, return current packet num */
		if ((status = MetaSupGetPlaybackPosition(playConHandle, &currentPacketNum, &currentTime)) != META_SUCCESS)
		{
			return(status);
		}

		if (!MetaUtlTestInvalidUI64(&currentPacketNum) &&
			 XI64Equal(&absoluteTime, &currentTime))
		{
			*pPacketNumber = currentPacketNum;
		}
		else
		{
			*pPacketNumber = pktNum;
	         }
	}

	MetaUtlPrintf(moduleDebug, "MetaSupConvertTime returning time=%s, packet=%s.",
				  ((pNewTime) ? MetaUtlXi64ToHex(*pNewTime, hex64Buffer) : "-"),
				  ((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "-"));

	return(endStatus);
}
#endif

/******************************************************************************
 *
 * MetaSupGetAdviseModeMinJump -- acquire minimal jump distance for advise mode
 *
 * This function is called to acquire the min distance for jumping in between 
 * I frames during trick modes for which Advise Range mode should be used.   
 * It calls registerf Min Jump Handler function to retreive the information.
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *
 * OUTPUTS
 *		pMinJump			pointer to min jump value
 *		returns				META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaSupGetAdviseModeMinJump	(META_CONTEXT			playConHandle,
										 META_TIME			   *pMinJump)
{
	META_STATUS		metaStatus;

	if (MinJumpHandlerFunction == NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetAdviseModeMinJump: No Conversion Function registered!");
		return(META_FAIL_CONV_NOT_AVAIL);
	}

	metaStatus = (*MinJumpHandlerFunction) (playConHandle, pMinJump);
	return(metaStatus);
}

/******************************************************************************
 *
 * MetaSupGetPolByPacketNum -- get polarilty by packet number
 *
 * This function is called to acquire the scrambling polarity of the main video 
 * PID at the specified packet number. It calls registered get polarity by packet
 * number function to retreive the information.  This function also returns the 
 * key period start and end packet number. 
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *		refPacketNum		packet number to query
 *
 * OUTPUTS
 *		pPolarity			polarity at refPacketNum position
 *		pKeyPeriodStart		packet number at the start of the key period
 *		pKeyPeriodEnd		packet number at the end of the key period
 *		returns				META_SUCCESS if successful,
 *
 ******************************************************************************/

META_STATUS MetaSupGetPolByPacketNum	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM	    refPacketNumber,
										 int				   *pPolarity,
										 META_PACKET_NUM	   *pKeyPeriodStart,
										 META_PACKET_NUM	   *pKeyPeriodEnd)
{
	META_STATUS		metaStatus;

	if (PolByPacketNumHandlerFunction == NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaSupGetPolByPacketNum: No get polarity by packet number Function registered!");
		return(META_FAILURE);
	}

	metaStatus = (*PolByPacketNumHandlerFunction) (playConHandle, refPacketNumber, pPolarity, pKeyPeriodStart, pKeyPeriodEnd);
	return(metaStatus);

}

/******************************************************************************
 *
 * MetaSupGetPlaybackPosition -- return current Playing position
 *
 * This function is called to get the current position of a Playing program.
 * Both the packet number and time may be returned; but if either is null, it
 * won't be.
 *
 * INPUTS
 *		playConHandle	Play Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pPacketNumber		packet number at current position,
 *							if META_SUCCESS
 *		pCurrentTime		time at current position,
 *							if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaSupGetPlaybackPosition	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM	   *pCurrentPacket,
										 META_TIME			   *pCurrentTime)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_PACKET_NUM				currentPacket;
	META_TIME					currentTime;

	/*
	  Get the Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the current packet number and time.
	 */
	NDS_OS_Enter_Critical();
	currentPacket	= pPlayContext->currentPacket;
	currentTime		= pPlayContext->currentTime;
	NDS_OS_Exit_Critical();

	/*
	  If the caller wants the current packet number, give it to him.
	 */
	if (pCurrentPacket)
	{
		*pCurrentPacket = currentPacket;
	}

	/*
	  If the caller wants the current time, give it to him.  If we don't have
	  it, get it, saving the value (if current packet hasn't changed).
	 */
	if (pCurrentTime)
	{
		if (MetaUtlTestInvalidUI64(&currentTime))
		{

			metaStatus = MetaIndexGetTime(playConHandle, currentPacket, &currentTime);

			if ( (metaStatus != META_SUCCESS) 
				&& (metaStatus != META_WARN_AFTER_END)	
				&& (metaStatus != META_WARN_BEFORE_BEGIN))
			{
				return(metaStatus);
			}

			NDS_OS_Enter_Critical();
			if (XI64Equal(&pPlayContext->currentPacket, &currentPacket))
			{
				pPlayContext->currentTime = currentTime;
			}
			NDS_OS_Exit_Critical();
		}
		*pCurrentTime = currentTime;
	}

	return(META_SUCCESS);
}

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaReportRecordStarted -- report record has started
 *
 * This function is called to report that MDI and RaspHigh are configured
 * for record.  Record Driver may commence recording packets.
 *
 * INPUTS
 *		masterConHandle			Handle of the Record Context
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaReportRecordStarted	(META_CONTEXT			masterConHandle)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if (pMasterContext->fnRecordStartNotify)
	{
		MetaUtlPrintf(moduleDebug, "fnRecordStart: %u(con=%x)",
					pMasterContext->fnRecordStartNotify,
					masterConHandle);

		(*pMasterContext->fnRecordStartNotify) (masterConHandle);
	}

	return(META_SUCCESS);
}
#endif


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaReportRecordStopped -- report record has stopped
 *
 * This function is called to report that MDI and RaspHigh have completed their
 * cleanup of a recording and that all resources have been freed (inc RASP device).
 *
 * INPUTS
 *		masterConHandle			Handle of the Record Context
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaReportRecordStopped	(META_CONTEXT			masterConHandle)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* if meta_rpl not aware of record context, then no fnRecordStopNotify will have
	   been defined */
	if (pMasterContext->fnRecordStopNotify)
	{
		MetaUtlPrintf(moduleDebug, "fnRecordStop: %u(con=%x)",
					pMasterContext->fnRecordStopNotify,
					masterConHandle);

		(*pMasterContext->fnRecordStopNotify) (masterConHandle);
	}
	return(META_SUCCESS);
}
#endif


/******************************************************************************
 *
 * MetaReportVerifierRange -- report Playback range allowed by Verifier
 *
 * This function is called by the Verifier, to report the range within a
 * program that may be played, from the CA point of view.  This information is
 * passed along to the application.
 *
 * INPUTS
 *		playConHandle			Handle of the Playing Context
 *		startPacketNumber		start of the range that may be played
 *		endPacketNumber			end of the range that may be played
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaReportVerifierRange	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		startPacketNumber,
									 META_PACKET_NUM		endPacketNumber)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_PACKET_NUM				currentPacketNumber;
	META_TIME					currentTime;
	META_TIME				   *pCurrentTime;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
	META_PLAYBACK_TYPE			playType;

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if (pPlayContext->fnPlaybackRangeNotify)
	{
		if (MetaUtlGetPlaybackType(playConHandle, &playType) != META_SUCCESS)
		{
			return(metaStatus);
		}

		if ((playType == META_PLAYBACK_STANDALONE) ||
			(playType == META_PLAYBACK_SERVER))
		{
			pCurrentTime = &currentTime;
		}
		else
		{
			pCurrentTime = NULL;
		}

		if ((metaStatus = MetaSupGetPlaybackPosition(playConHandle, &currentPacketNumber, pCurrentTime)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		
		pCurrentTime = &currentTime;

		MetaUtlPrintf(moduleDebug, "fnRange: %s:%s, pkt=%s, tim=%s",
					  MetaUtlXi64ToHex(startPacketNumber, hex64Buffer),
					  MetaUtlXi64ToHex(endPacketNumber, hex64Buffer2),
					  MetaUtlXi64ToHex(currentPacketNumber, hex64Buffer3),
					  MetaUtlXi64ToHex(currentTime, hex64Buffer4));

		(*pPlayContext->fnPlaybackRangeNotify) (playConHandle, startPacketNumber, endPacketNumber, currentPacketNumber, currentTime);
	}

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRepConversionProgress -- report progress of Conversion
 *
 * This function is called, by the Conversion Handler, to report how far a
 * Metadata Conversion has gone.  The Conversion Progress notification function
 * (if any) is called.
 *
 * INPUTS
 *		masterConHandle			Handle of the Conversion Context
 *		conversionPacket		packet number of Conversion offset
 *		conversionStatus		completion status of the Conversion
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRepConversionProgress	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		conversionPacket,
										 META_STATUS			conversionStatus)
{
	META_STATUS					metaStatus;
	META_TIME					conversionTime;

	/*
	  Convert the packet number to time, and call the Conversion Progress
	  notification function (if any).
	 */
	if (ConvertProgressFunction != NULL)
	{
		if ((metaStatus = MetaIndexGetTimeByMaster(masterConHandle, conversionPacket, &conversionTime)) != META_SUCCESS)
		{
			XI64SetLong(&conversionTime, 0, 0);
		}
		(*ConvertProgressFunction) (masterConHandle, conversionTime, conversionStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRepConversionEnd -- report end of Conversion
 *
 * This function is called, by the Conversion Handler, to report the end of a
 * Metadata Conversion.  The appropriate Meta Manager function is called to
 * close the Conversion files, and the Conversion End notification function (if
 * any) is called.
 *
 * INPUTS
 *		masterConHandle			Handle of the Conversion Context
 *		conversionStatus		completion status of the Conversion
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRepConversionEnd	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	/*
	  Get a pointer to the Context.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRepConversionEnd: invalid handle %u!",
					  masterConHandle);
	}
	else
	{
		MetaUtlPrintf(moduleDebug, "MetaRepConversionEnd(con=%x); rec=%x.",
					  masterConHandle,
					  pMasterContext->recordAttachCount);
		metaStatus = MetaManStopConversion(masterConHandle, conversionStatus);
	}

	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	/*** END of Critical Section ***/

	/*
	  Call the Conversion End notification function (if any).  If an error
	  occurred, pass that status.
	 */
	if (ConvertEndFunction != NULL)
	{
		if (metaStatus != META_SUCCESS)
		{
			conversionStatus = metaStatus;
		}
		(*ConvertEndFunction) (masterConHandle, conversionStatus);
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRecordAttach -- attach to a Context, for Record
 *
 * This function "attaches" to a Context.  The Context's Record 
 * will not be stopped until all "attached" parties have "detached" themselves.
 *
 *** This function assumes that it is called with the Start/Stop semaphore
 *** already acquired.  This is because it is likely to be called from the Open
 *** Notification Functions, and these are called (above) with that semaphore.
 *
 * INPUTS
 *		masterConHandle			Master Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaRecordAttach	(META_CONTEXT			masterConHandle)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;

	/*
	  Get a pointer to the Master Context.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRecordAttach: invalid handle %u!",
					  masterConHandle);
		return(metaStatus);
	}

	if((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*
	  Get a pointer to the Play Context.
	 */
	if ((metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	MetaUtlPrintf(moduleDebug, "MetaRecordAttach(con=%x); rec=%x play=%u.",
				  masterConHandle,
				  pMasterContext->recordAttachCount,
				  pPlayContext->playAttachCount);
	/*
	  Incrementing both the record attach count and the play attach count of 
	  the play context of the master context.
     */	
	pMasterContext->recordAttachCount++;
	pPlayContext->playAttachCount++;

	return(metaStatus);
}
#endif


/******************************************************************************
 *
 * MetaPlayAttach -- attach to a Context, for Play
 *
 * This function "attaches" to a Context.  The Context's Playback
 * will not be stopped until all "attached" parties have "detached" themselves.
 *
 *** This function assumes that it is called with the Start/Stop semaphore
 *** already acquired.  This is because it is likely to be called from the Open
 *** Notification Functions, and these are called (above) with that semaphore.
 *
 * INPUTS
 *		playConHandle			Play Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaPlayAttach	(META_CONTEXT			playConHandle)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get a pointer to the Context.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaPlayAttach: invalid handle %u!",
					  playConHandle);
	}
	else
	{
		MetaUtlPrintf(moduleDebug, "MetaPlayAttach(con=%x); play=%u.",
					  playConHandle,
					  pPlayContext->playAttachCount);

		pPlayContext->playAttachCount++;
	}

	return(metaStatus);
}


#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaRecordDetach -- detach from a Context, for Record
 *
 * This function "detaches" from a Context that the caller previously "attached"
 * to.  If there are no other attachments of the record, the appropriate
 * Meta Manager function is called to stop the Record.
 *
 *** Unlike MetaRecord/PlayAttach above, this function does *not* assume that it
 *** is called with the Start/Stop semaphore already acquired.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaRecordDetach	(META_CONTEXT			masterConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*** START of Critical Section ***/
	
	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	
	/*
	  Get a pointer to the Master Context.
	 */
	if(metaStatus == META_SUCCESS)
	{
		if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRecordDetach: invalid handle %u!",
						  masterConHandle);
		}
	}

	/*
	  Get a pointer to the Play Context.
	 */
	if(metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext);
	}

	if(metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaRecordDetach(M.con=%x); rec=%x, play=%u.",
					  masterConHandle,
					  pMasterContext->recordAttachCount,
					  pPlayContext->playAttachCount);

		if (   pMasterContext->recordAttachCount == 0
			|| pPlayContext->playAttachCount == 0)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRecordDetach: No Record/play attachments to M.Con %x P.Con %x!",
						  masterConHandle,
						  masterConInfo.playConHandle);
			metaStatus = META_FAIL_INVALID_CONTEXT_MODE;
		}
		else 
		{
			pMasterContext->recordAttachCount--;
			pPlayContext->playAttachCount--;
			if(   pMasterContext->recordAttachCount == 0
			   && pPlayContext->playAttachCount == 0) 
			{
				pMasterContext->masterConHandle = META_NULL_HANDLE;
				pPlayContext->playConHandle		= META_NULL_HANDLE;
				metaStatus = MetaManStopRecord(masterConHandle);

				pMasterContext->fnRecordStartNotify = NULL;
				pMasterContext->fnRecordStopNotify = NULL;
				pMasterContext->fnRecordErrorNotify = NULL;
			}
		}
	}

	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	/*** END of Critical Section ***/

	return(metaStatus);
}
#endif

/******************************************************************************
 *
 * MetaPlayDetach -- detach from a Context, for Play
 *
 * This function "detaches" from a Context that the caller previously "attached"
 * to.  If there are no other attachments of the play, the appropriate
 * Meta Manager function is called to stop the Playback.
 *
 *** Unlike MetaRecord/PlayAttach above, this function does *not* assume that it
 *** is called with the Start/Stop semaphore already acquired.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaPlayDetach	(META_CONTEXT			playConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	PLAY_CONTEXT_INFO			playConInfo;

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	
	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XTRUE, &masterConInfo);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if(metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(playConInfo.masterConHandle, &pMasterContext);
	}

	if(metaStatus == META_SUCCESS)
	{
		if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaPlayDetach: invalid handle %u!",
						  playConHandle);
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		MetaUtlPrintf(moduleDebug, "MetaPlayDetach(con=%x); rec=%x, play=%u.",
					  playConHandle,
					  pMasterContext->recordAttachCount,
					  pPlayContext->playAttachCount);
		
		if (pPlayContext->playAttachCount == 0)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaPlayDetach: No Play attachments to Context %u!",
						  playConHandle);
			metaStatus = META_FAIL_INVALID_CONTEXT_MODE;
		}
		else
		{
			 pPlayContext->playAttachCount--;
			 /*
			   If this is not the play context of the master context and the 
			   play count is 0, stop the play
			  */
			 if (   pPlayContext->playAttachCount == 0
				 && playConHandle != masterConInfo.playConHandle)
			 {
				 pPlayContext->playConHandle = META_NULL_HANDLE;
				 metaStatus = MetaManStopPlay(playConHandle);

				 pPlayContext->fnPlaybackErrorNotify = NULL;
				 pPlayContext->fnPlaybackRangeNotify = NULL;
			 }
			 /*
			   If this is the play context of the master context and the 
			   play count and record count are 0, stop the record
			  */
			 else if (   pPlayContext->playAttachCount == 0
					  && pMasterContext->recordAttachCount == 0
					  && playConHandle == masterConInfo.playConHandle)
			 {
				 pMasterContext->masterConHandle = META_NULL_HANDLE;
				 pPlayContext->playConHandle	 = META_NULL_HANDLE;
#ifndef META_BUILD_HN_CLIENT
				 metaStatus = MetaManStopRecord(masterConInfo.masterConHandle);
#endif
			 }
		}
	}

	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	/*** END of Critical Section ***/

	return(metaStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * playDriverPositionTask -- Play Driver Position Reporting task
 *
 * This function is a task, or thread, which receives position reports from the
 * Play Driver.  It uses these reports to update the Current Position in the
 * corresponding Context.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		never returns
 *
 ******************************************************************************/

static void playDriverPositionTask	(void				   *dummy)
{
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	META_PLAY_NOTIFY_FUNCS	  **ppPlayNotifyFunctions;
	META_FN_PL_POS_NOTIFY		fnPlayPositionNotify;
	META_FN_PL_RANGE_MODE_NOTIFY	fnPlayRangeModeNotify;
	META_FN_PL_RANGE_NOTIFY		fnPlayRangeNotify;
	META_FN_PL_SPEED_NOTIFY		fnPlaySpeedNotify;
	META_FN_PL_ADVISE_RANGE_NOTIFY	fnPlayAdviseRangeNotify;
	int							creationComplete;
	META_PLAYBACK_TYPE			playType;

	/*
	  Wait for the Context Control Semaphore to be released, before starting.
	 */
	creationComplete = (MetaUtlAcquireContextSem(META_NULL_HANDLE) == META_SUCCESS) &&
					   (MetaUtlReleaseContextSem(META_NULL_HANDLE) == META_SUCCESS);
	MetaUtlPrintf(moduleDebug, "playDriverPositionTask starting ...");

	/*
	  Repeatedly pick up a new Play Driver position and process it.  Stay in the
	  loop forever, or until a fatal error occurs.
	 */
	while (creationComplete)
	{
		if (NDS_OS_Get_MessageEx(playPositionProcessHandle, &taskMsg, sizeof(taskMsg)) != NDS_OS_STATUS_OK)
		{
			break;
		}
		switch(taskMsg.msgId)
		{
		case MSG_SET_POS_BY_PACKET:
			if (MetaUtlGetPlaybackType(taskMsg.playConHandle, &playType) != META_SUCCESS)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "playDriverPositionTask: failed to get playback type",
							taskMsg.playConHandle);
				break;
			}

			if (playType != META_PLAYBACK_CLIENT)
			{
				if ((metaStatus = MetaVarSetPlayPacket(taskMsg.playConHandle, taskMsg.perMsgData.packetNumber)) != META_SUCCESS)
				{
					/*
					  MetaVarSetPlayPacket reported an error, but stay in the loop.
					 */
					break;
				}
			}
			fnReportPlaybackPacket(taskMsg.playConHandle, taskMsg.perMsgData.packetNumber);
			break;
		case MSG_PMT_ASSIGN_NOTIFY:
			/*
			  Function MetaSchedAssignNotify has sent us this message, with
			  parameters to be passed back to an Assignment Notification function.
			  The function to be called is not included in the .h file, as it
			  will be removed once we have removed the restriction described in
			  MetaSchedAssignNotify's header.
			 */
			(*taskMsg.perMsgData.notifyData.fnAssignNotify) (taskMsg.playConHandle, taskMsg.perMsgData.notifyData.variableHandle, taskMsg.perMsgData.notifyData.assignHandle);
			break;
		case MSG_REPORT_PACKET:
			/*
			  Call each playback position notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aPlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aPlayNotifyFunctions[numPlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlayPositionNotify = (*ppPlayNotifyFunctions)->fnPlayPositionNotify;
				if (fnPlayPositionNotify)
				{
					(*fnPlayPositionNotify) (taskMsg.playConHandle, taskMsg.perMsgData.packetNumber);
				}
			}
			break;
		case MSG_SET_PLAY_RANGE_MODE:
			/*
			  Call each set mode playback notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aPlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aPlayNotifyFunctions[numPlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlayRangeModeNotify = (*ppPlayNotifyFunctions)->fnPlayRangeModeNotify;
				if (fnPlayRangeModeNotify)
				{
					(*fnPlayRangeModeNotify) (taskMsg.playConHandle, taskMsg.perMsgData.playRangeMode);
				}
			}
			break;
		case MSG_ADVISE_RANGE:
			/*
			Call each of the advise range notification functions, in order of registration.
			*/
			for (ppPlayNotifyFunctions = &aPlayNotifyFunctions[0];
					ppPlayNotifyFunctions < &aPlayNotifyFunctions[numPlayNotifyFunctions];
					ppPlayNotifyFunctions++)
			{
				fnPlayAdviseRangeNotify = (*ppPlayNotifyFunctions)->fnPlayAdviseRangeNotify;
				if (fnPlayAdviseRangeNotify)
				{
					(*fnPlayAdviseRangeNotify) (taskMsg.playConHandle, taskMsg.perMsgData.adviseRange.rangeStart, taskMsg.perMsgData.adviseRange.rangeLength);
				}
			}
			break;
		case MSG_REQUEST_RANGE:
			/*
			  Call each playback range notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aPlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aPlayNotifyFunctions[numPlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlayRangeNotify = (*ppPlayNotifyFunctions)->fnPlayRangeNotify;
				if (fnPlayRangeNotify)
				{
					(*fnPlayRangeNotify) (taskMsg.playConHandle, taskMsg.perMsgData.rangeData.rangeStart, taskMsg.perMsgData.rangeData.rangeLength);
				}
			}
			break;
		case MSG_REPORT_SPEED:
			/*
			  Call each playback speed notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aPlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aPlayNotifyFunctions[numPlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlaySpeedNotify = (*ppPlayNotifyFunctions)->fnPlaySpeedNotify;
				if (fnPlaySpeedNotify)
				{
					(*fnPlaySpeedNotify) (taskMsg.playConHandle, taskMsg.perMsgData.playbackSpeed);
				}
			}
			break;
		default:
			MetaUtlPrintf(META_MESSAGE_ERROR, "playDriverPositionTask: Invalid message ID %u!",
						  taskMsg.msgId);
			break;
		}
	}

	/*
	  An error occurred.  Report it and go into an infinite loop.
	 */
	MetaUtlPrintf(META_MESSAGE_ERROR, "playDriverPositionTask fatal error!");
	while (1) ;
}


/******************************************************************************
 *
 * fnReportPlaybackPacket -- Report the playback packet number
 *
 * The function sends a message to the task, which reports the specified playback
 * packet number
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *		packetNumber		new position
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						other failure status otherwise
 *
 ******************************************************************************/

static META_STATUS fnReportPlaybackPacket	(META_CONTEXT			playConHandle,
											 META_PACKET_NUM		packetNumber)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId					= MSG_REPORT_PACKET;
	taskMsg.playConHandle			= playConHandle;
	taskMsg.perMsgData.packetNumber	= packetNumber;
	return(sendMessageToTask(&taskMsg));
}


/******************************************************************************
 *
 * sendMessageToTask -- send a message to the task
 *
 * This function sends a TASK_MSG to playDriverPositionTask, printing an error
 * message if this fails.
 *
 * INPUTS
 *		pTaskMsg				-> message to be sent
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/

static META_STATUS sendMessageToTask	(TASK_MSG				   *pTaskMsg)
{
	int						osStatus;

	if ((osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, pTaskMsg, sizeof(*pTaskMsg))) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_sup sendMessageToTask(msgId=%u): NDS_OS_Send_MessageEx returned status %d!",
					  pTaskMsg->msgId,
					  osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * reportInitialPlayRange -- sends the initial allowed range of the playback
 *
 * The initial range is all the playback
 *
 * INPUTS
 *		playConHandle		Handle of the Playing Context
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
static META_STATUS reportInitialPlayRange	(META_CONTEXT	playConHandle)
{
	XI64			zero64;
	XI64			metaMaxPacket;
	META_STATUS		metaStatus;


	XI64SetLong(&zero64, 0, 0);
	MetaUtlSetInvalidUI64(&metaMaxPacket);

	metaStatus = MetaReportVerifierRange(playConHandle, zero64, metaMaxPacket);
	return(metaStatus);
}


/******************************************************************************
 *
 * getMasterContext -- get pointer to a Master Context
 *
 * This function returns a pointer to a Master Context Descriptor, after checking that
 * the Context Handle is valid.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppMasterContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 SUP_MASTER_CONTEXT		  **ppMasterContext)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		*ppMasterContext = NULL;
		return(metaStatus);
	}

	*ppMasterContext = &ContextMasterDesc[contextOff];
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getPlayContext -- get pointer to a Play Context
 *
 * This function returns a pointer to a Play Context Descriptor, after checking that
 * the Context Handle is valid.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppPlayContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 SUP_PLAY_CONTEXT		  **ppPlayContext)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		*ppPlayContext = NULL;
		return(metaStatus);
	}

	*ppPlayContext = &ContextPlayDesc[contextOff];
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupPrintRecordStatus -- show status for a Metadata Master Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		masterConHandle			Metadata Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	MASTER_CONTEXT_INFO			masterConInfo;

	MetaUtlPrintf(moduleDebug, helloString);

	MetaUtlPrintf(moduleDebug, "MetaSupPrRecStat: %u open record, %u close record notification functions.",
				  numOpenRecordNotifyFunctions,
				  numCloseRecordNotifyFunctions);

	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if ((metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "MetaSupPrRecStat(M.con=%x, P.con %x):rec=%x,play=%u,time=%s,pkt=%s",
				  masterConHandle,
				  masterConInfo.playConHandle,
				  pMasterContext->recordAttachCount,
				  pPlayContext->playAttachCount,
				  MetaUtlXi64ToHex(pPlayContext->currentTime, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer2));

	if ((metaStatus = MetaManRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManRecordContextStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * MetaSupPrintPlayStatus -- show status for a Metadata Play Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		playConHandle			Metadata Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	PLAY_CONTEXT_INFO			playConInfo;

	MetaUtlPrintf(moduleDebug, helloString);

	MetaUtlPrintf(moduleDebug, "MetaSupPrPlStat: %u open play, %u close play, %u play notification functions.",
				  numOpenPlayNotifyFunctions,
				  numClosePlayNotifyFunctions,
				  numPlayNotifyFunctions);

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	MetaUtlPrintf(moduleDebug, "MetaSupPrPlStat(P.con=%x, M.con %u):play=%u,time=%s,pkt=%s",
				  playConHandle,
				  playConInfo.masterConHandle,
				  pPlayContext->playAttachCount,
				  MetaUtlXi64ToHex(pPlayContext->currentTime, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer2));

	if ((metaStatus = MetaManPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaManPlayContextStat(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  metaStatus);
	}

	return(META_SUCCESS);
}
