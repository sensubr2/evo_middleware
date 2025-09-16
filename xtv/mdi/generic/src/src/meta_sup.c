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

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_sup.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "porting.h"
/* for XDEBUG API */
#include "xdebug_ng.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_fil.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_man.h"
#include "meta_sup.h"
#include "meta_rsp.h"
#include "meta_srv.h"
#include "meta_sri.h"
#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */
#ifdef META_SUPPORT_STORE_DRM_DATA
#include "meta_sublicense_index.h"
#endif

XDEBUG_DEFINE_FILE("meta_sup",MDI)

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Aharon Rozenhaus, and may be changed in the future as needed.
 */
#define TASK_PRIORITY			NDS_OS_PRIORITY_08
#ifdef XTVSER_CONFIG_MIN_STACK_20K
#define TASK_STACK_SIZE			20000
#else
#define TASK_STACK_SIZE			8000
#endif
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
typedef struct _TASK_MSG
{
	enum
	{
		MSG_SET_POS_BY_PACKET,
		MSG_PMT_ASSIGN_NOTIFY,
		MSG_TERM_NOTIFY,
		MSG_REPORT_PACKET,
		MSG_REQUEST_RANGE,
		MSG_SET_PLAY_RANGE_MODE,
		MSG_ADVISE_RANGE,
		MSG_REPORT_SPEED,
		MSG_GET_PMT_ONLY,
		MSG_FLUSH_ALL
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
		struct
		{
			int							playbackSpeed;
			XBOOL						bResetRequestRange;
		}							speedData;
		META_PLAYBACK_RANGE_MODE	playRangeMode;
		struct
		{
			char						pmtVarName[MAX_VAR_NAME]; 
		META_PACKET_NUM              pmtReqPkt;
		}				getPmtMsg;
	}							perMsgData;
} TASK_MSG;

typedef struct _SUP_FILES_CLOSED_NOTIFY
{
	META_FN_FILES_CLOSED_NOTIFY	fnFilesClosedNotify;
	unsigned int				contextMode; /* currently not used as record mode is assumed */
} SUP_FILES_CLOSED_NOTIFY;

typedef struct _SUP_MASTER_CONTEXT
{
	META_CONTEXT				masterConHandle;
	XCONNECTION					connectionHandle;
	unsigned int				recordAttachCount;
	META_FN_RECORD_START_NOTIFY	fnRecordStartNotify;
	META_FN_RECORD_STOP_NOTIFY	fnRecordStopNotify;
	META_FN_ERROR_NOTIFY		fnRecordErrorNotify;
	SUP_FILES_CLOSED_NOTIFY		filesClosedNotify;
	META_ERROR_REASON			lastError;
} SUP_MASTER_CONTEXT;

typedef struct _SUP_PLAY_CONTEXT
{
	META_CONTEXT				playConHandle;
	unsigned int				playAttachCount;
	META_FN_ERROR_NOTIFY		fnPlaybackErrorNotify;
	META_FN_RANGE_NOTIFY		fnPlaybackRangeNotify;
	META_PACKET_NUM				currentPacket;
	META_TIME					currentTime;
	META_PLAYBACK_RANGE_MODE	rangeMode;
	XBOOL						isRangeReported;
	XBOOL						isDataOnlyPlayback;
} SUP_PLAY_CONTEXT;

typedef struct _TERM_DESC
{
	META_FN_TERM_NOTIFY			fnTermNotify;
	void					   *pNotifyData;
} TERM_DESC;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static NDS_OS_MAIN_FUNCTION			playDriverPositionTask;

static META_STATUS fnReportPlaybackPacket	(META_CONTEXT			playConHandle,
											 META_PACKET_NUM		packetNumber);
static META_STATUS handleTermNotify	(void);

static META_STATUS sendMessageToTask	(TASK_MSG				   *pTaskMsg);

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 SUP_MASTER_CONTEXT		  **ppMasterContext);

static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 SUP_PLAY_CONTEXT		  **ppPlayContext);

static META_STATUS reportInitialPlayRange	(META_CONTEXT	playConHandle);

static META_STATUS getSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
											 XI64				backupFileLength,
											 META_TIME		   *pLastTime,
											 META_PACKET_NUM   *pLastPacket);


/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
#endif

static const STB_RECORD_PARAMS	   *pStandardRecordParams;
static const STB_RECORD_PARAMS	   *pStandardPDLParams;
static const STB_PLAY_PARAMS	   *pStandardPlayParams;

static META_OS_PROCESS_HANDLE		playPositionProcessHandle;

static META_FN_OPEN_REC_NOTIFY		afnOpenRecordNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numOpenRecordNotifyFunctions		= 0;
static META_FN_CLOSE_NOTIFY			afnCloseRecordNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numCloseRecordNotifyFunctions		= 0;

static META_FN_OPEN_PLAY_NOTIFY		afnOpenPlayNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numOpenPlayNotifyFunctions		= 0;
static META_FN_CLOSE_NOTIFY			afnClosePlayNotifyFunction[MAX_OPEN_CLOSE_NOTIFY];
static int							numClosePlayNotifyFunctions		= 0;

#ifdef HR20
static META_FN_MIN_JUMP_HANDLER		MinJumpHandlerFunction			= NULL;
static META_FN_POL_BY_PACKET_NUM	PolByPacketNumHandlerFunction	= NULL;
#endif
#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
static META_FN_CONVERT_HANDLER		ConvertHandlerFunction		= NULL;
static META_FN_CONVERT_END			ConvertEndFunction			= NULL;
static META_FN_CONVERT_PROG			ConvertProgressFunction		= NULL;
#endif
static META_PLAY_NOTIFY_FUNCS	   *aPlayNotifyFunctions[MAX_PLAY_NOTIFY];
static int							numPlayNotifyFunctions		= 0;
static META_RECORD_NOTIFY_FUNCS	   *aRecordNotifyFunctions[MAX_RECORD_NOTIFY];
static int							numRecordNotifyFunctions	= 0;

static SUP_MASTER_CONTEXT			ContextMasterDesc[META_MAX_CONTEXTS];
static SUP_PLAY_CONTEXT				ContextPlayDesc[META_MAX_CONTEXTS];

/*
  The data relevant for termination.
 */
static TERM_DESC		termDescriptor;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaSupportInit	(const STB_RECORD_PARAMS				   *pStbStdRecordParams,
							 const STB_RECORD_PARAMS				   *pStbStdPDLParams,
							 const STB_PLAY_PARAMS				   *pStbStdPlayParams)
{
	META_STATUS					metaStatus;
	int							osStatus;
	int							i;

	XDEBUG_DEFINE_FUNC(MetaSupportInit)

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  First, initialize module data.
	 */
	pStandardRecordParams	= pStbStdRecordParams;
	pStandardPDLParams		= pStbStdPDLParams;
	pStandardPlayParams		= pStbStdPlayParams;
	for (i = 0; i < META_MAX_CONTEXTS; i++)
	{
		ContextMasterDesc[i].masterConHandle	= META_NULL_HANDLE;
		ContextMasterDesc[i].recordAttachCount	= 0;
		ContextMasterDesc[i].fnRecordStartNotify = NULL;
		ContextMasterDesc[i].fnRecordStopNotify = NULL;
		ContextMasterDesc[i].fnRecordErrorNotify = NULL;
		ContextMasterDesc[i].filesClosedNotify.fnFilesClosedNotify = NULL;
		ContextMasterDesc[i].lastError = META_ERROR_REASON_NO_ERROR;
	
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
	XDEBUG_EXTBEFORE_0(0u, 
						"Calling NDS_OS_CreateProcess for playPosition task");
	osStatus = NDS_OS_CreateProcess("playPosition",
										 playDriverPositionTask,
										 TASK_PRIORITY,
										 TASK_STACK_SIZE,
										 TASK_QUEUE_LENGTH,
										 sizeof(TASK_MSG),
						                 &playPositionProcessHandle);
	XDEBUG_EXTAFTER_1(0u, 
						"Returned from calling NDS_OS_CreateProcess for playPosition task with status %u",
						osStatus);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupportInit: NDS_OS_CreateProcess returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	termDescriptor.fnTermNotify = NULL;
	termDescriptor.pNotifyData	= NULL;

	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaRegAppRecordNotify: Can't register open notification %u!",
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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaRegAppRecordNotify: Can't register close notification %u!",
						  numCloseRecordNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnCloseRecordNotifyFunction[numCloseRecordNotifyFunctions++] = fnCloseRecordNotify;
	}

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaRegAppPlayNotify: Can't register open notification %u!",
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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaRegAppPlayNotify: Can't register close notification %u!",
						  numClosePlayNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnClosePlayNotifyFunction[numClosePlayNotifyFunctions++] = fnClosePlayNotify;
	}

	return(META_SUCCESS);
}

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaRegConvertHandler	(META_FN_CONVERT_HANDLER	fnConvertHandler)
{

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (ConvertHandlerFunction != NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaRegConvertHandler: Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	ConvertHandlerFunction = fnConvertHandler;
	return(META_SUCCESS);
}
#endif

#if (!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaRegMinJumpHandler	(META_FN_MIN_JUMP_HANDLER	fnMinJumpHandler)
{

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (MinJumpHandlerFunction != NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaRegMinJumpHandler: Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	MinJumpHandlerFunction = fnMinJumpHandler;
	return(META_SUCCESS);
}
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaRegGetPolByPacketNumHandler	(META_FN_POL_BY_PACKET_NUM	fnPolByPacketNumHandler)
{

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (PolByPacketNumHandlerFunction != NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaRegGetPolByPacketNumHandler: Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	PolByPacketNumHandlerFunction = fnPolByPacketNumHandler;
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaRegPlayNotify	(META_PLAY_NOTIFY_FUNCS	   *pPlayNotifyFuncs)
{

	if (numPlayNotifyFunctions >= MAX_PLAY_NOTIFY)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaRegPlayNotify: Can't register play notification %u!",
					  numPlayNotifyFunctions);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aPlayNotifyFunctions[numPlayNotifyFunctions++] = pPlayNotifyFuncs;

	return(META_SUCCESS);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaRegRecordNotify	(META_RECORD_NOTIFY_FUNCS	   *pRecordNotifyFuncs)
{

	if (numRecordNotifyFunctions >= MAX_RECORD_NOTIFY)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaRegRecordNotify: Can't register play notification %u!",
					  numRecordNotifyFunctions);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aRecordNotifyFunctions[numRecordNotifyFunctions++] = pRecordNotifyFuncs;

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaSupRegTermNotify	(META_FN_TERM_NOTIFY	fnTermNotify,
									 void				   *pNotifyData)
{
	int						osStatus;
	TASK_MSG				taskMsg;
	META_CONTROL_STATE		state;

	/*
	  If this function is called when a termination notify function is pending, 
	  this is an error.
    */
	if(termDescriptor.fnTermNotify != NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "Calling MetaSupSetTermNotify for a second time!");
		MIL_LOG_0(META_IN_USE, TERMINATE_MDI__);
		return(META_IN_USE);
	}
	termDescriptor.fnTermNotify	= fnTermNotify;
	termDescriptor.pNotifyData	= pNotifyData;

	/*
	  Setting the control state such that no new operations will begin
	 */
	MetaUtlGetControlState (&state);
	if(state < META_CONTROL_TERMINATING)
	{
		MetaUtlSetControlState (META_CONTROL_TERMINATING);
	}

	taskMsg.msgId = MSG_TERM_NOTIFY;

	/*
	  Now send the message to the Task, for it to process the request.
	 */
	osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, 
									 &taskMsg, 
									 sizeof(taskMsg));
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupRegTermNotify: NDS_OS_Send_MessageEx returned status %d!",
					  osStatus);
		MIL_LOG_0(META_FAIL_RTOS, TERMINATE_MDI__);
		return(META_FAIL_RTOS);
	}

	/*
	  The notification is received via the callback function and thus it is 
	  asynchronous.
     */
	return(META_ASYNCHRONOUS);
}

/*===========================================================================*/
META_STATUS MetaSupRegFileClosedNotify	(
							META_CONTEXT				masterConHandle,
							META_FN_SUP_FILES_CLOSED_NOTIFY	fnFilesClosedNotify)
{
	META_STATUS			metaStatus;
	SUP_MASTER_CONTEXT	*pMasterContext;

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->filesClosedNotify.fnFilesClosedNotify =  fnFilesClosedNotify;
	}

	return(metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupStartRecord	(XCONNECTION					*pConnectionHandle,
								 META_FILE_DIR					directoryHandle,
								 META_PACKET_NUM				appendOffset,
								 META_FN_RECORD_START_NOTIFY    fnRecordStartNotify,
								 META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify,
								 META_FN_ERROR_NOTIFY			fnErrorNotify,
								 META_ACTION_TYPE				actionType,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT					*pMasterConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_FN_OPEN_REC_NOTIFY	   *pfnNotifyFunction;
	META_CONTEXT				masterConHandle;
	MASTER_CONTEXT_INFO			masterConInfo;
	XBOOL						canOpen;
	XCONNECTION					xconHandle;
	const STB_RECORD_PARAMS	   *pStbRecParams;
#if (defined (META_BUILD_LEGACY) && defined (META_BDL))
	META_ACTION_TYPE			updatedActionType;
#endif

	/*
	  If the MDI is terminating, do not start a recording.
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		return(META_FAILURE);
	}

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

#if (defined (META_BUILD_LEGACY) && defined (META_BDL))
	if (META_ACTION_TYPE_RECORD == actionType)
	{
		/* verifying that the type is really recording, but not BDL */
		tempStatus = MetaSrvUpdateXconType(*pConnectionHandle, &updatedActionType);
		if (META_SUCCESS == tempStatus)
		{
			actionType = updatedActionType;
		}
		else
		{
			META_PRINT_3 (
						META_MESSAGE_ERROR,
						"MetaSupStartRecord: [xcon=%#x, dirHandle=%#x] "
						"MetaSrvUpdateXconType failed. return status %#x, assuming regular recording",
						*pConnectionHandle,
						directoryHandle,
						tempStatus);
		}
	}
#endif

	switch (actionType)
	{
		case META_ACTION_TYPE_RECORD:
		case META_ACTION_TYPE_TRANCODING:
			pStbRecParams = pStandardRecordParams;
			break;
	
  		case META_ACTION_TYPE_PDL:
			pStbRecParams = pStandardPDLParams;
			break;

		case META_ACTION_TYPE_BDL:
			pStbRecParams = NULL;
			break;

		default:
			META_PRINT_1(
				META_MESSAGE_ERROR, 
				"MetaSupStartRecord: Invalid actionType passed: %d",
				actionType);
			MetaUtlReleaseContextSem(META_NULL_HANDLE);
			return (META_FAILURE);
	}

	/*** START of Critical Section ***/

	if (XI64Equal0(&appendOffset))
	{
		metaStatus = MetaManStartRecord(directoryHandle,
										pStbRecParams,
										actionType,
										contentEncryptionType,
										&masterConHandle);
	}
	else
	{
		metaStatus = MetaManAppendRecord(directoryHandle,
										 pStbRecParams,
										 appendOffset,
      									 actionType,
										 contentEncryptionType,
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
		META_PRINT_2  (moduleDebug, "MetaSupStartRecord(con=%#x); rec=%#x",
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
		if (	(pConnectionHandle)
			||	(actionType == META_ACTION_TYPE_PDL)
			||	(actionType == META_ACTION_TYPE_TRANCODING))
		{
			MetaUtlSetInvalidUI64(&pPlayContext->currentPacket);
			MetaUtlSetInvalidUI64(&pPlayContext->currentTime);
			if (pConnectionHandle)
			{
				xconHandle = *pConnectionHandle;
				pMasterContext->connectionHandle = *pConnectionHandle;
			}
			else
			{
				xconHandle = 0; /* this parameter won't be used */
			}
			for (pfnNotifyFunction  = &afnOpenRecordNotifyFunction[numOpenRecordNotifyFunctions-1];
				 pfnNotifyFunction >= &afnOpenRecordNotifyFunction[0];
				 pfnNotifyFunction--)
			{
				(**pfnNotifyFunction) (masterConHandle, xconHandle, directoryHandle);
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

/*===========================================================================*/
META_STATUS MetaSupStartPlayback	(XCONNECTION			   *pConnectionHandle,
									 META_FILE_DIR			    src_url,
									 const char				   *dest_url,
									 META_FN_ERROR_NOTIFY		fnErrorNotify,
									 META_FN_RANGE_NOTIFY		fnRangeNotify,
									 XBOOL					    isMinimalReq,
									 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
									 META_CONTEXT			   *pPlayConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_FN_OPEN_PLAY_NOTIFY   *pfnNotifyFunction;
	META_CONTEXT				playConHandle;
	XBOOL						canOpen;
	PLAY_CONTEXT_INFO			playConInfo;
	MASTER_CONTEXT_INFO         masterConInfo;
	META_ENCODING_STREAM_TYPE	encodingType;
	META_ENTRY_TYPE				typeAllEnts;
	XBOOL						bNeedToRollback;
	XBOOL						bNotifyWereCalled;

	/*
	  If the MDI is terminating, do not start a playback.
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		return(META_FAILURE);
	}

	metaStatus = META_SUCCESS;
	bNeedToRollback = XFALSE;
	bNotifyWereCalled = XFALSE;

	/* initialized to prevent false compiler warning */
	typeAllEnts = META_ENTRY_TYPE_UNDEFINED;

	/*
	  NOTE: A temporary patch. (PVOD NDSqc00107472)
	*/
	if (pConnectionHandle != NULL)
	{
		int maxDelay, leftDelay, delay, i;
        int maxDelayInSeconds = 5;
		int currentNumOfPlaybacks;

		maxDelay	= maxDelayInSeconds * (int)NDS_OS_Time_Tick_Per_Sec() ; /* max limit of sleep */
		leftDelay	= maxDelay;
		/*Stephane - For test only*/
		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaSupStartPlayback: original leftDelay = %d",
					leftDelay);
		delay		= maxDelay/25; /* 25 is the largest number which ticks per sec is divisible with, on every platform */
		
		/* Loop until there is an available context or time-out */
		while (XTRUE)
		{
			currentNumOfPlaybacks = 0;
			/* Looping on all of the descriptors */
			for (i = 0; i < META_MAX_CONTEXTS; ++i)
			{
				if (ContextPlayDesc[i].playAttachCount > 0)
				{
					/* 
						Check if this is really an active playback or this is the context of the minimal 
						playback of an active record.
					*/
					if ((metaStatus = MetaUtlGetPlayContextInfo (ContextPlayDesc[i].playConHandle, &playConInfo)) != META_SUCCESS)
					{
						META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupStartPlayback: MetaUtlGetPlayContextInfo return = %d",
							metaStatus);
						break;
					}
					if ((metaStatus = MetaUtlGetMasterContextInfo (playConInfo.masterConHandle, XTRUE, &masterConInfo))!= META_SUCCESS)
					{
						META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupStartPlayback: MetaUtlGetMasterContextInfo return = %d",
							metaStatus);
						break;
					}
					if (ContextPlayDesc[i].playConHandle != masterConInfo.playConHandle)
					{
					currentNumOfPlaybacks++;
				}
			}
			}
			if (metaStatus != META_SUCCESS)
			{
				return (metaStatus);
			}
			/*Stephane - For test only*/
			META_PRINT_1  (META_MESSAGE_DEBUG, "MetaSupStartPlayback: currentNumOfPlay = %d",
							currentNumOfPlaybacks);

			/* If we cannot start a new playback, sleep */
			if (currentNumOfPlaybacks >= VER_MAX_PLAY_CONTEXTS)
			{
				META_PRINT_0  (META_MESSAGE_FATAL, "MetaSupStartPlayback: Need to sleep");
                
				/*
				  If we reached the max limit of sleep - we don't want to sleep anymore 
				*/
				if (leftDelay <= 0)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupStartPlayback: Cannot sleep more than %d seconds, returning error", maxDelayInSeconds);
					return(META_FAILURE);
				}

				/* Let's delay */
				leftDelay -= delay;
				/*Stephane - For test only*/
				META_PRINT_1  (META_MESSAGE_DEBUG, "MetaSupStartPlayback: leftDelay = %d",
							leftDelay);
				NDS_OS_Time_Delay(delay);

			}
			else
			{
				break;
			}
		}
	}

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*** START of Critical Section ***/

	if (isMinimalReq == XFALSE)
	{
		metaStatus = MetaManStartPlay(src_url,
									  dest_url,
									  pStandardPlayParams,
									  XFALSE,
									  contentEncryptionType,
									  &playConHandle);
	}
	else
	{
		metaStatus = MetaManStartPlay(src_url,
									  dest_url,
									  NULL,
									  XFALSE,
									  contentEncryptionType,
									  &playConHandle);
	}

	/*
	  If we started successfully, get the Context Descriptor and initialize
	  the attachment count.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(playConHandle, &pPlayContext);

		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_2  (moduleDebug, "MetaSupStartPlayback(con=%#x); play=%u.",
						  playConHandle,
						  pPlayContext->playAttachCount);
			pPlayContext->playConHandle		= playConHandle;
			pPlayContext->playAttachCount	= 1;
			pPlayContext->rangeMode = META_PLAYBACK_RANGE_MODE_NORMAL;
			pPlayContext->isRangeReported	= XFALSE;

			/*
			  Save the notification functions.
			 */
			pPlayContext->fnPlaybackErrorNotify	= fnErrorNotify;
			pPlayContext->fnPlaybackRangeNotify	= fnRangeNotify;

			/*
			  Initialize current position.
			*/
			MetaUtlSetInvalidUI64(&pPlayContext->currentPacket);
			MetaUtlSetInvalidUI64(&pPlayContext->currentTime);

			/*
			  Unless this is a data-only Playback,
				-- call each of the open notification functions, in reverse order of
				   registration.
			 */
			if (pConnectionHandle)
			{
				pPlayContext->isDataOnlyPlayback = XFALSE;
				for (pfnNotifyFunction  = &afnOpenPlayNotifyFunction[numOpenPlayNotifyFunctions-1];
					 pfnNotifyFunction >= &afnOpenPlayNotifyFunction[0];
					 pfnNotifyFunction--)
				{
					(**pfnNotifyFunction) (playConHandle, *pConnectionHandle, src_url, dest_url);
				}
				bNotifyWereCalled = XTRUE;
			}
			else
			{
				pPlayContext->isDataOnlyPlayback = XTRUE;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaSrvGetEncodingType(playConHandle, &encodingType);
		}

		if (metaStatus == META_SUCCESS)
		{
			/*	When META_BUILD_ES_PES_INDEXING is defined - 
				MPEG2 encoding does not necessarily mean that 
				all entries in index file are time base entries.
				In addition, need to check for PTS - whether or not saved 
				in the index file (for example MPEG4 and Audio only
				can have PTS entries if META_BUILD_ES_PES_INDEXING).
				In case META_BUILD_ES_PES_INDEXING is defined we set typeAllEnts to 
				META_ENTRY_TYPE_UNDEFINED so that meta_ind will use its 
				heuristic code to decide the type of all entries.
			*/
			switch (encodingType)
			{
				case META_ENCODING_STREAM_MPEG2:
#ifdef META_BUILD_ES_PES_INDEXING
				typeAllEnts = META_ENTRY_TYPE_UNDEFINED;
#else
				typeAllEnts = META_ENTRY_TYPE_TIME;
#endif
				break;
				case META_ENCODING_STREAM_AVC:
				case META_ENCODING_STREAM_HEVC:
#ifdef META_BUILD_ES_PES_INDEXING
				typeAllEnts = META_ENTRY_TYPE_UNDEFINED;
#else
				typeAllEnts = IFRAME_RECORD_ENTRY_TYPES;
#endif
				break;
				case META_ENCODING_STREAM_UNDEF:
					typeAllEnts = META_ENTRY_TYPE_UNDEFINED;
				break;
				case META_ENCODING_STREAM_AUDIO:
#ifdef META_BUILD_ES_PES_INDEXING
				typeAllEnts = META_ENTRY_TYPE_UNDEFINED;
#else
				typeAllEnts = META_ENTRY_TYPE_TIME;
#endif				
				break;
				default:
					META_PRINT_1(
							META_MESSAGE_FATAL, 
							"MetaSupStartPlayback unknown encoding type=%d",
							encodingType);
					metaStatus = META_FAIL_INVALID_VALUE;
					break;
			}
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaIndexInitTypeAllEnts(playConHandle, typeAllEnts);
			}
		}
		
		if (metaStatus != META_SUCCESS)
		{
			bNeedToRollback = XTRUE;
		}
	}

	if (	(bNeedToRollback == XTRUE)
		&&	(bNotifyWereCalled == XFALSE)
		)
	{
		/*	in case of error after calling to MetaManStartPlay WITHOUT
			calling start playback notifications - 
			need to rollback by calling MetaManStopPlayback.
			It should be done inside the critical section
		*/
		META_PRINT_5(
				META_MESSAGE_ERROR, 
				"MetaSupStartPlayback failed, calling MetaManStopPlay to do rollback. "
				"xcon=%#x, dir=%s, isMinimal=%s. metaStatus=%s [%u]",
				*pConnectionHandle,
				src_url,
				isMinimalReq==XTRUE?"true":"false",
				MetaUtlStatusToString(metaStatus),
				metaStatus);

		pPlayContext->playAttachCount 	= 0;
		pPlayContext->playConHandle		= META_NULL_HANDLE;
		
		MetaManStopPlay (playConHandle);

		pPlayContext->fnPlaybackErrorNotify = NULL;
		pPlayContext->fnPlaybackRangeNotify = NULL;
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}

	if (	(bNeedToRollback == XTRUE)
		&&	(bNotifyWereCalled == XTRUE)
		)
	{
		/*	in case of error after calling to MetaManStartPlay AND
			calling start playback notifications - 
			need to rollback by calling MetaSupStopPlayback (so the stop notification 
			will be called and the context will be deallocated only when the attach
			counter will be zero.
			It should be done outside the critical section
		*/		
		META_PRINT_5(
				META_MESSAGE_ERROR, 
				"MetaSupStartPlayback failed, calling MetaSupStopPlayback to do rollback. "
				"xcon=%#x, dir=%s, isMinimal=%s. metaStatus=%s [%u]",
				*pConnectionHandle,
				src_url,
				isMinimalReq==XTRUE?"true":"false",
				MetaUtlStatusToString(metaStatus),
				metaStatus);

		MetaSupStopPlayback(playConHandle);
	}

	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	*pPlayConHandle = playConHandle;
	return(META_SUCCESS);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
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

	if ((metaStatus = MetaUtlAcquireSynchSem()) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = MetaUtlReleaseSynchSem()) != META_SUCCESS)
	{
		return(metaStatus);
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

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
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
	XBOOL						canOpen;

	if (ConvertHandlerFunction == NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaSupStartConversion: No Conversion Function registered!");
		return(META_FAIL_CONV_NOT_AVAIL);
	}

	/*
	  If the MDI is terminating, do not start a PECM conversion
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		return(META_FAILURE);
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
		META_PRINT_2  (moduleDebug, "MetaSupStartConversion(con=%#x); rec=%u",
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
/*===========================================================================*/
META_STATUS MetaSupTruncateByPacketByDir(META_FILE_DIR		directoryHandle,
									META_PACKET_NUM		truncateOffset,
									META_TIME		   *pLastTime)
{
	META_STATUS			metaStatus;
	META_STATUS			tempStatus;
	META_CONTEXT		masterConHandle;
	XI64				zero64;
	META_FILE_OFF		fileLength;
	META_TIME			lastTime;
	META_PACKET_NUM		lastPacket;
#ifndef META_NON_DEBUG
	META_HEX64              hex64Buffer1;
#endif
	META_PTS			invalidPts;


    META_PRINT_1(moduleDebug,
				 "MetaSupTruncateByPacketByDir: truncate offset %s",
                  MetaUtlXi64ToHex(truncateOffset, hex64Buffer1));

	XI64SetLong(&zero64, 0, 0);
	MetaUtlSetInvalidUI64(&invalidPts);

	/*** START of Critical Section ***/


	
	/* check if DESC2 file exists */
	metaStatus = MetaGetFileLengthByDir(
								META_BUFFER_FILE_NUM(META_DESC2_FILE,1),
								directoryHandle,
								&fileLength);

	/*
	  DESC2 file exists => the recording was not stopped properly, so we should
	  rename the backup file to the descriptor file.

	  This should NOT happen since MetaSupGetSafeLastTimeAndPacket should have
	  already been called.
	 */
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_0(META_MESSAGE_WARN,
					 "MetaSupTruncateByPacketByDir: backup file exists");

		metaStatus = getSafeLastTimeAndPacket(directoryHandle, fileLength, &lastTime, &lastPacket);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_1(
				META_MESSAGE_ERROR,
				"MetaSupTruncateByPacketByDir: getSafeLastTimeAndPacket returned"
				" error = %d",
						  metaStatus);
			return(metaStatus);
		}

		/* if last safe time is before the truncate offset, return error */
		if (!XI64GE(&lastPacket, &truncateOffset))
		{
			META_PRINT_1(
				META_MESSAGE_ERROR,
				"MetaSupTruncateByPacketByDir: last safe time is before the"
				" truncation offset",
						  metaStatus);
			return(metaStatus);
		}
	}

	/* Perform the truncation itself */
	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* 
	Currently Evolution is not using this API MetaSupTruncateByPacketByDir, so we are passing
	content encryption type as CA by default.
	In case if in future, this API will be used, then caller has to pass teh encryption type
	*/

	if ((metaStatus = MetaManAppendRecord(
								directoryHandle,
								pStandardRecordParams,
								truncateOffset,
								META_ACTION_TYPE_RECORD,
								META_CONTENT_ENCRYPTION_TYPE_CA, 
								&masterConHandle)) != META_SUCCESS)
	{
		/* this recording is unrecoverable */
		META_PRINT_1(
			META_MESSAGE_ERROR,
			"MetaSupTruncateByPacketByDir: MetaManAppendRecord returned error = %d",
					  metaStatus);
		MetaUtlReleaseContextSem(META_NULL_HANDLE);
		return(metaStatus);
	}

	/* Add index entry at truncate point; continue on error though */
	if ((metaStatus =  MetaIndexRecordEntry	(masterConHandle,
											 zero64,  /* time */
											 zero64,  /* offset */
											 META_ENTRY_TYPE_TIME,
											 0,
											 invalidPts)) != META_SUCCESS)

	{
		META_PRINT_1  (
			META_MESSAGE_ERROR, 
			"MetaSupTruncateByPacketByDir: MetaIndexRecordEntry returned error = %d",
			metaStatus);
	}

	/* Get the time */
	if ((metaStatus = MetaIndexGetTimeByMaster(masterConHandle,
											   truncateOffset,
											   &lastTime)) != META_SUCCESS)
	{
		META_PRINT_1(
			META_MESSAGE_ERROR,
			"MetaSupTruncateByPacketByDir: MetaIndexGetTimeByMaster returned"
			" error = %d",
					  metaStatus);
	}

	if ((tempStatus = MetaManStopRecord(masterConHandle)) != META_SUCCESS)
	{
		META_PRINT_1(
			META_MESSAGE_ERROR,
			"MetaSupTruncateByPacketByDir: MetaManStopRecord returned error = %d",
					  metaStatus);
		metaStatus = tempStatus;
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}

	if(pLastTime)
	{
		*pLastTime = lastTime;
        META_PRINT_1(moduleDebug,
			         "MetaSupTruncateByPacketByDir: last time %s",
                      MetaUtlXi64ToHex(lastTime, hex64Buffer1));
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupGetSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
											 META_TIME		   *pLastTime,
											 META_PACKET_NUM   *pLastPacket)
{
	META_STATUS				metaStatus;
	META_TIME				zero64;
#ifndef META_NON_DEBUG
	META_HEX64              hex64Buffer1;
	META_HEX64              hex64Buffer2;
#endif
	META_FILE_OFF			fileLength;
	META_TIME				lastTime;
	META_PACKET_NUM			lastPacket;

	XI64SetLong(&zero64, 0, 0);



   META_PRINT_0  (moduleDebug, "MetaSupGetSafeLastTimeAndPacket: was called");


	/* check if DESC2 file exists */
	metaStatus = MetaGetFileLengthByDir(
								META_BUFFER_FILE_NUM(META_DESC2_FILE,1),
								directoryHandle,
								&fileLength);


   META_PRINT_1  (moduleDebug, "MetaSupGetSafeLastTimeAndPacket: MetaGetFileLengthByDir returned  metaStatus =%d",metaStatus);

	/*
	  DESC2 file exists => the recording was not stopped properly, so we should
	  rename the backup file to the descriptor file, take a 1-minute step back
	  to ensure that the data is coherent and perform truncate in order to
	  synchronize between the index/assignment/value file with the descriptor
	  file.
	 */
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_0  (moduleDebug, "MetaSupGetSafeLastTimeAndPacket: backup file exists");

		metaStatus = getSafeLastTimeAndPacket(directoryHandle, fileLength, &lastTime, &lastPacket);
		if (metaStatus != META_SUCCESS)
		{
            META_PRINT_1  (META_MESSAGE_ERROR, "MetaSupGetSafeLastTimeAndPacket: getSafeLastTimeAndPacket returned error = %d",
						  metaStatus);
			return(metaStatus);
		}

		/*
		  If last safe packet is greater than 0, perform truncate in order to
		  synchronize between the index/assignment/value file with the
		  descriptor file.
		*/
		if (!XI64GE(&zero64, &lastPacket))
		{
			if ((metaStatus = MetaSupTruncateByPacketByDir(directoryHandle,
                                                      lastPacket,
													  &lastTime)) != META_SUCCESS)
			{
				META_PRINT_1  (META_MESSAGE_ERROR, 
							"MetaSupGetSafeLastTimeAndPacket: "
							"MetaSupTruncateByPacketByDir returned error %d",
							  metaStatus);
				return(metaStatus);
			}
		}
	}
	else
	{
		/* 
			xme doesn't exist: There are two possibilities:
			1) recording ended properly
			2) the recording was interrupted (power failure) before the first flush
			To differentiate between the two cases, check if xmd exists and its size
			(in case 2, it should be size 0
		*/
		metaStatus = MetaGetFileLengthByDir(
									META_BUFFER_FILE_NUM(META_DESC_FILE,1),
									directoryHandle,
									&fileLength);
		/* if file exists and is non-zero length */
		if (	(metaStatus == META_SUCCESS)
			&&	(!XI64Equal0(&fileLength))
		   )
		{

		if ((metaStatus = MetaSupConvertFileTime(
											directoryHandle,
											META_ORIGIN_END,
											zero64,
											&lastTime,
											&lastPacket)) != META_SUCCESS)
		{
            META_PRINT_1  (META_MESSAGE_ERROR, "MetaSupGetSafeLastTimeAndPacket: MetaSupConvertFileTime returned error %d",
						  metaStatus);
			return(metaStatus);
		}
	}
		else
		{
			/* 
				The recording was so short that there was not even a single flush.
				Return lastTime and lastPacket of 0
			*/
			META_PRINT_0(moduleDebug, "MetaSupGetSafeLastTimeAndPacket: xme does not exist "
							"and xmd is empty. Setting lastTime and lastPacket to 0");
			XI64SetLong(&lastTime, 0, 0);
			XI64SetLong(&lastPacket, 0, 0);
		}
	}

	if(pLastTime)
	{
		*pLastTime = lastTime;
	}
	if(pLastPacket)
	{
		*pLastPacket = lastPacket;
	}

    META_PRINT_2  (moduleDebug,
    			  "MetaSupGetSafeLastTimeAndPacket: last time %s , last packet %s",
				  pLastTime?MetaUtlXi64ToHex(*pLastTime, hex64Buffer1):"null",
				  pLastPacket?MetaUtlXi64ToHex(*pLastPacket, hex64Buffer2):"null");

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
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
	XBOOL						canOpen;

	/*
	  If the MDI is terminating, do not attach to a recording.
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		return(META_FAILURE);
	}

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
/*
	Due to Limitation in MDI, currently content encryption type is decided based on #define.
	In future if this neeeds to be extended to support for CA an dDRM recording runtime, 
	we need pass encryption type from the caller.
*/
#ifdef META_SUPPORT_STORE_DRM_DATA
		metaStatus = MetaManAppendRecord(directoryHandle,
										 pStandardRecordParams,
										 appendOffset,
										 META_ACTION_TYPE_RECORD,										 
										 META_CONTENT_ENCRYPTION_TYPE_DRM, /*encryption type is only required during start of record session*/
										 &masterConHandle);
#else
		metaStatus = MetaManAppendRecord(directoryHandle,
										 pStandardRecordParams,
										 appendOffset,
										 META_ACTION_TYPE_RECORD,										 
										 META_CONTENT_ENCRYPTION_TYPE_CA, /*encryption type is only required during start of record session*/
										 &masterConHandle);

#endif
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
		META_PRINT_2  (moduleDebug, "MetaSupAttachRecordData(con=%#x); rec=%u.",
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
/*===========================================================================*/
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
	XBOOL						canOpen;

	/*
	  If the MDI is terminating, do not attach to a playback.
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		return(META_FAILURE);
	}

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
		/*
		  This play context will use minimal buffers.
		  For this function only the index buffer is used.
		*/
		metaStatus = MetaManStartPlay(directoryHandle, dest_url, NULL, XTRUE,META_CONTENT_ENCRYPTION_TYPE_INVALID,&playConHandle);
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
		META_PRINT_1  (moduleDebug, "MetaSupConvertFileTime(con=%#x)",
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
/*===========================================================================*/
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
#ifdef META_BUILD_HN 
		sprintf(src_url, "file://%s", (char *) directoryHandle);
#else
		sprintf(src_url, "%s", (char *) directoryHandle);
#endif
		/*
		  This play context will use minimal buffers.
		  For this function the assignments and values buffers are used.
		  Since Transport type is only 4 bytes. These buffers are enough.
		*/
		metaStatus = MetaManStartPlay((META_FILE_DIR)&src_url, dest_url, NULL, XFALSE,META_CONTENT_ENCRYPTION_TYPE_INVALID, &playConHandle);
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

		metaStatus = MetaSupGetTransportPacketSize(playConHandle, pLen);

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
/*===========================================================================*/
META_STATUS MetaSupGetTransportPacketSize(META_CONTEXT		playConHandle,
										  unsigned int		*pLen)
{
	META_STATUS					metaStatus;
	META_TRANSPORT_STREAM_TYPE	transportStreamType;

	metaStatus = META_SUCCESS;

		metaStatus = MetaSrvGetTransportType(playConHandle, &transportStreamType);

		if (metaStatus == META_SUCCESS)
		{
			switch (transportStreamType)
			{
				case META_TRANSPORT_STREAM_DSS:
					*pLen = 130;
					break;
				case META_TRANSPORT_STREAM_MPEG2:
					*pLen = 188;
					break;
				default:
				META_PRINT_1  (META_MESSAGE_ERROR, "MetaSupGetTransportPacketSize unknown transport type=%d",
							transportStreamType);
					metaStatus = META_FAIL_INVALID_VALUE;
					break;
			}

			META_PRINT_2  (moduleDebug, "MetaSupGetTransportPacketSize(con=%#x) len %u",
							  playConHandle,
							  *pLen);
		}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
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
	XBOOL   					bNotAllTimeBase;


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
#ifdef META_BUILD_HN
		sprintf(src_url, "file://%s", (char *) directoryHandle);
#else
		sprintf(src_url, "%s", (char *) directoryHandle);
#endif
		/*
		  This play context will use minimal buffers.
		  For this function the assignments and values buffers are used.
		  Since Encoding type is only 4 bytes. These buffers are enough.
		*/
		metaStatus = MetaManStartPlay((META_FILE_DIR)&src_url, dest_url, NULL, XFALSE,META_CONTENT_ENCRYPTION_TYPE_INVALID, &playConHandle);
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

		metaStatus = MetaSrvGetEncodingType(playConHandle, &encodingType);

		if (metaStatus == META_SUCCESS)
		{
			switch (encodingType)
			{
				case META_ENCODING_STREAM_MPEG2:
					*pVEncType = XSTREAM_ENCODING_TYPE_VIDEO_H262;
					break;
				case META_ENCODING_STREAM_AVC:
					*pVEncType = XSTREAM_ENCODING_TYPE_VIDEO_H264;
					break;
				case META_ENCODING_STREAM_HEVC:
					*pVEncType = XSTREAM_ENCODING_TYPE_VIDEO_H265;
					break;
				case META_ENCODING_STREAM_AUDIO:
					*pVEncType = XSTREAM_ENCODING_TYPE_UNDEF;
					META_PRINT_0(
						META_MESSAGE_FATAL,
						"MetaSupGetVideoEncodingTypeByDir: META_ENCODING_STREAM_AUDIO, "
						"return XSTREAM_ENCODING_TYPE_UNDEF");
				break;
				case META_ENCODING_STREAM_UNDEF:
					/*
						In case of old recordings, where the encoding type was not 
						saved, call a heuristic code to determine the encoding type.
						DTV is not supported!!!
					*/
					metaStatus = MetaIndexCheckIfAllTimeBase(playConHandle, &bNotAllTimeBase);
					if (metaStatus == META_SUCCESS)
					{
						if (bNotAllTimeBase == XTRUE)
						{
							/*
								Not all entries are time base - consider it as MPEG4 
							*/
							*pVEncType = XSTREAM_ENCODING_TYPE_VIDEO_H264;
						}
						else
						{
							/*
								All entries are time base - consider it as MPEG2
							*/
							*pVEncType = XSTREAM_ENCODING_TYPE_VIDEO_H262;
							META_PRINT_0(
								META_MESSAGE_FATAL,
								"MetaSupGetVideoEncodingTypeByDir: not all entries "
								"are time base, consider it as MPEG2");
						}
					}
					else
					{
						META_PRINT_1(
							META_MESSAGE_FATAL,
							"MetaSupGetVideoEncodingTypeByDir: "
							"MetaIndexCheckIfAllTimeBase failed, "
							"unknown encoding type=%d",
							encodingType);
						metaStatus = META_FAIL_INVALID_VALUE;
					}
					break;
				default:
					META_PRINT_1  (
						META_MESSAGE_FATAL, 
						"MetaSupGetVideoEncodingTypeByDir: unknown encoding type=%d",
						encodingType);
					metaStatus = META_FAIL_INVALID_VALUE;
					break;
			}
			META_PRINT_2  (moduleDebug, "MetaSupGetVideoEncodingTypeByDir(con=%#x) encoding type %u",
						  playConHandle,
						  *pVEncType);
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

#ifdef META_SUPPORT_STORE_DRM_DATA

#ifndef META_NON_DEBUG
const char* printsublicencebuffer(uint8_t *sublicense_buffer,int data_length)
{
	/* we need (DRM_CLIENT_SUBLICENSE_INDEX_LEN*6) because: */
	/* DRM_CLIENT_SUBLICENSE_INDEX_LEN is 32 byte */
	/* and for each byte we need 6 byte(4 hex char, one comma, one space)*/
    /* for ex : 0 -->  "0x00, " */
    /* 1 -->  "0x01, " */
    /* ... */
    static char sublicense_buffer_for_to_string[(32 * 6) + 1];
    uint32_t i;
    int num_bytes_writen = 0;

    if(NULL == sublicense_buffer)
    {
        return "UNDEFINED";
    }

    memset(sublicense_buffer_for_to_string,0,sizeof(sublicense_buffer_for_to_string));

    for(i=0; i < data_length; i++)
    {
        num_bytes_writen += sprintf(sublicense_buffer_for_to_string + num_bytes_writen ,"0x%x, ",sublicense_buffer[i]);
    }

    /* -2 is to remove the last ", " */
    sublicense_buffer_for_to_string[num_bytes_writen - 2] = 0;

    return sublicense_buffer_for_to_string;
}
#endif

META_STATUS MetaSupGetSubLicenseByDir(META_FILE_DIR         directoryHandle,
                                      META_TIME             playPosition,
                                      SUBLICENSE_ASSIGNMENT *pAssignment)
{
    META_STATUS         metaStatus;
	META_STATUS			tempStatus;
    META_CONTEXT        playConHandle;
    META_URL            dest_url;
    META_TIME           pNewTime;
    META_PACKET_NUM     pPacketNumber;
#ifndef META_NON_DEBUG
    META_HEX64          hex64Buffer;
    META_HEX64          hex64Buffer2;
#endif

    /*
      Start minimal play context to fetch the sublicense data.
    */
    strcpy(dest_url, "localhost");
    if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
    {
        return(metaStatus);
    }
    /*** START of Critical Section ***/
    metaStatus = MetaManStartPlay((char *)directoryHandle,
                              dest_url,
                              NULL,
                              XFALSE,
                              META_CONTENT_ENCRYPTION_TYPE_DRM,
                              &playConHandle);
    /*
      If we've got a minimal Play Context, convert play position to packet number.
    */
    if (META_SUCCESS == metaStatus)
    {
        XI64SetLong(&pNewTime, 0, 0);
        XI64SetLong(&pPacketNumber, 0, 0);
        metaStatus = MetaSupConvertTime(playConHandle,
                                        META_ORIGIN_RECORD_BEGIN,
                                        playPosition,
                                        &pNewTime,
                                        &pPacketNumber);

        META_PRINT_3 (moduleDebug, "MetaSupConvertTime returns stat(%s) Packet (%s) at time (%s)\n",
                MetaUtlStatusToString(metaStatus),
                MetaUtlXi64ToHex(pPacketNumber, hex64Buffer),
                MetaUtlXi64ToHex(pNewTime, hex64Buffer2));

        if ( (metaStatus == META_SUCCESS)
            || (metaStatus == META_WARN_AFTER_END)
            || (metaStatus == META_WARN_BEFORE_BEGIN))
        {
            metaStatus = META_SUCCESS;
        }


        if (META_SUCCESS == metaStatus)
        {
            /*Open Meta sublicense Index */
            metaStatus = MetaSubLicense_OpenIndex(playConHandle);
            if (META_SUCCESS == metaStatus)
            {
                metaStatus = MetaSubLicense_GetAssignmentByPacket(playConHandle,pPacketNumber,pAssignment);
				
                META_PRINT_3 (moduleDebug,"sublicense len=%d,sublicense buffer=%s,status(%s)",
	                                    pAssignment->data_length,
	                                    printsublicencebuffer(pAssignment->pData,pAssignment->data_length),
	                                    MetaUtlStatusToString(metaStatus));

                MetaSubLicense_CloseIndex(playConHandle);
            }
            else
            {
                META_PRINT_0(META_MESSAGE_FATAL,"MetaSupGetSubLicenseByDir :: "
                                                "MetaSubLicense_OpenIndex failed, ");
                metaStatus = META_FAILURE;
            }
        }
        else
        {
            META_PRINT_0(META_MESSAGE_FATAL,"MetaSupGetSubLicenseByDir ::MetaSupConvertTime failed, ");
            metaStatus = META_FAILURE;
        }

        MetaManStopPlay(playConHandle);
    }
    else
    {
        META_PRINT_0(META_MESSAGE_FATAL,"MetaSupGetSubLicenseByDir :: MetaSupStartPlayback failed, ");
        metaStatus = META_FAILURE;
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
/*===========================================================================*/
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
/*===========================================================================*/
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

	/* clear the error status if any of the recording */
	pMasterContext->lastError = META_ERROR_REASON_NO_ERROR;
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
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
	  Only if this is not data only playback
	 */
	if (pPlayContext->isDataOnlyPlayback == XFALSE)
	{
	for (pfnNotifyFunction = &afnClosePlayNotifyFunction[0];
		 pfnNotifyFunction < &afnClosePlayNotifyFunction[numClosePlayNotifyFunctions];
		 pfnNotifyFunction++)
	{
		(**pfnNotifyFunction) (playConHandle);
	}
	}

	if ((metaStatus = MetaPlayDetach(playConHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaSupStopConversion	(META_CONTEXT			masterConHandle,
									 XBOOL					resumeLater)
{

	if (ConvertHandlerFunction == NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaSupStopConversion: No Conversion Function registered!");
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
/*===========================================================================*/
META_STATUS MetaAbortRecord	(META_CONTEXT			masterConHandle,
							 META_ERROR_TYPE		errorType,
							 META_STATUS			errorStatus,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				timeMilli,
							 META_ERROR_REASON		errorReason)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_6  (META_MESSAGE_FATAL, "MetaAbortRecord(con=%#x,typ=%u,stat=%u,pkt=%s,tim=%s, error=%d)",
				  masterConHandle,
				  errorType,
				  errorStatus,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				  MetaUtlXi64ToHex(timeMilli, hex64Buffer2),
				  errorReason);

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* save the latest error for future query */	
	pMasterContext->lastError = errorReason;
	/*
	  Perhaps we should have a way of deriving packetNumber and/or time, if not
	  supplied to us.  For now, just set to zero.
	 */
	if (MetaUtlTestInvalidUI64(&packetNumber))
	{
		XI64SetLong(&packetNumber, 0, 0);
	}
	if (MetaUtlTestInvalidUI64(&timeMilli))
	{
		XI64SetLong(&timeMilli, 0, 0);
	}

	/*
	  If an event notification function has been registered, call it.
	  Make sure that the function is called only once for a given session.
	 */
	if (pMasterContext->fnRecordErrorNotify)
	{
		(*pMasterContext->fnRecordErrorNotify) (masterConHandle, errorType, errorStatus, packetNumber, timeMilli);
	}

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaSupGetLastError (META_CONTEXT	contextHandle,
								 META_ERROR_REASON *pErrorReason)
{
	SUP_MASTER_CONTEXT *pMasterContext;
	META_STATUS metaStatus;

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(pErrorReason);
#endif

	META_PRINT_2  (moduleDebug, "MetaSupGetLastError(mcon=%#x,pErrorReason=%#x)",
		contextHandle,
		pErrorReason);

	if ((metaStatus = getMasterContext(contextHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_ERROR, "MetaSupGetLastError(mcon=%#x,pErrorReason=%#x) - cannot get the master context",
			contextHandle,
			pErrorReason);
		return metaStatus;
	}

	return (pMasterContext->lastError);
}

/*===========================================================================*/
META_STATUS MetaAbortPlay	(META_CONTEXT			playConHandle,
							 META_ERROR_TYPE		errorType,
							 META_STATUS			errorStatus,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				timeMilli)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	META_PRINT_5  (META_MESSAGE_FATAL, "MetaAbortPlay(con=%#x,typ=%u,stat=%u,pkt=%s,tim=%s)",
				  playConHandle,
				  errorType,
				  errorStatus,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				  MetaUtlXi64ToHex(timeMilli, hex64Buffer2));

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
	if (MetaUtlTestInvalidUI64(&timeMilli))
	{
		XI64SetLong(&timeMilli, 0, 0);
	}

	/*
	  If an event notification function has been registered, call it.
	  Make sure that the function is called only once for a given session.
	 */
	if (pPlayContext->fnPlaybackErrorNotify)
	{
		(*pPlayContext->fnPlaybackErrorNotify) (playConHandle, errorType, errorStatus, packetNumber, timeMilli);
		pPlayContext->fnPlaybackErrorNotify = NULL;
	}

	return(META_SUCCESS);
}

#ifdef HR20
/*===========================================================================*/
META_STATUS MetaSupAdviseRange	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		rangeStart,
								 META_PACKET_NUM		rangeLength)
{
	TASK_MSG				taskMsg;
	SUP_PLAY_CONTEXT	   *pPlayContext;
	META_STATUS				metaStatus;

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if (pPlayContext->rangeMode != META_PLAYBACK_RANGE_MODE_ADVISE)
	{
		return(META_FAIL_WRONG_RANGE_MODE);
	}


	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId								= MSG_ADVISE_RANGE;
	taskMsg.playConHandle						= playConHandle;
	taskMsg.perMsgData.adviseRange.rangeStart   = rangeStart;
	taskMsg.perMsgData.adviseRange.rangeLength	= rangeLength;
	return(sendMessageToTask(&taskMsg));
}

#endif
/*===========================================================================*/
#ifdef HR20
META_STATUS MetaSupSetPlaybackRangeMode	(META_CONTEXT				playConHandle,
										 META_PLAYBACK_RANGE_MODE	mode)
{
	TASK_MSG				taskMsg;
	SUP_PLAY_CONTEXT	   *pPlayContext;
	META_STATUS				metaStatus;

	/*
	  Get the Context, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	pPlayContext->rangeMode = mode;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId								= MSG_SET_PLAY_RANGE_MODE;
	taskMsg.playConHandle						= playConHandle;
	taskMsg.perMsgData.playRangeMode			= mode;
	return(sendMessageToTask(&taskMsg));
}
#endif

/*===========================================================================*/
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

/*===========================================================================*/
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
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
#ifdef HR20
	int						refPol;
	int						pol;
	META_PACKET_NUM			refPolStartPacketNum;
	META_PACKET_NUM			refPolEndPacketNum;
	META_PACKET_NUM			polStartPacketNum;
	META_PACKET_NUM			polEndPacketNum;
	META_PACKET_NUM			frameEndPacketNum;
	XI64					one64;
	unsigned int			i;
#endif


	META_PRINT_3  (META_MESSAGE_DEBUG, "MetaSupGetNextEntriesByTypePacketNum entering playCon=%#x packetNum=%s entryCount=%d",
			playConHandle,
			MetaUtlXi64ToHex(*pPacketNum, hex64Buffer),
			requestedEntryCount);

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
#ifdef HR20
			case META_CONDITION_ADVISE_SCAN_MODE:

				META_PRINT_2  (META_MESSAGE_DEBUG, "MetaSupGetNextEntriesByTypePacketNum condition ADVISE_SCAN_MODE base=%s minEntries=%d",
						MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer),
						pCondition->conditionParams.scanMode.minEntryCount);

				/* the 'real' function does not return status */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, pCondition->conditionParams.scanMode.basePacketNumber, &refPol, &refPolStartPacketNum, &refPolEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetNextEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer));
					return (metaStatus);
				}
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, &pol, &polStartPacketNum, &polEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetNextEntriesByTypePacketNum failed to get pol for packet num =%s",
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
#endif
			default:
				META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetNextEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
		}
	}

	if ((metaStatus = MetaSupGetNextEntriesByType (playConHandle,
											requestedEntryCount,
											type,
											*pPacketNum,
											pEntryArray,
										    pReturnedEntryCount)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetNextEntriesByTypePacketNum: MetaSupGetNextEntriesByType ret %d",
					metaStatus);
	}
	else
	{
		META_PRINT_3  (moduleDebug, "MetaSupGetNextEntriesByTypePacketNum req %u, ret %u; first packet %s.",
					   requestedEntryCount,
					   *pReturnedEntryCount,
					   ((*pReturnedEntryCount > 0) ? MetaUtlXi64ToHex(pEntryArray[0].packetNum, hex64Buffer) : "-"));
	}

	*pPopulatedEntryCount = *pReturnedEntryCount;

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
#ifdef HR20
			case META_CONDITION_ADVISE_SCAN_MODE:
				/* newPositionPcktNum may have changed so update polEndPacketNum */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, NULL, NULL, &polEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetNextEntriesByTypePacketNum failed to get pol end for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				for (i = 0; i < *pReturnedEntryCount; i++)
				{
					XI64SetLong(&frameEndPacketNum, 0, pEntryArray[i].frameLength);
					XI64Add(&frameEndPacketNum, &frameEndPacketNum, &pEntryArray[i].packetNum);
					/* if frame ends after key period ends, truncate number of returned frames */
					if (!XI64GE(&polEndPacketNum, &frameEndPacketNum))
					{
						/* i = number of valid entries until now, not including currently insected frame */
						*pReturnedEntryCount = i;
						break;
					}
				}

				break;
#endif
			default:
				META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetNextEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
		}
	}

		/* check if need to remove some entries due to added conditions */
	return(metaStatus);

}

/*===========================================================================*/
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
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
#ifdef HR20
	int						refPol;
	int						pol;
	META_PACKET_NUM			refPolStartPacketNum;
	META_PACKET_NUM			refPolEndPacketNum;
	META_PACKET_NUM			polStartPacketNum;
	META_PACKET_NUM			polEndPacketNum;
	XI64					one64;
	unsigned int			i;
#endif


	META_PRINT_3  (META_MESSAGE_DEBUG, "MetaSupGetPreviousEntriesByTypePacketNum entering playCon=%#x packetNum=%s entryCount=%d",
			playConHandle,
			MetaUtlXi64ToHex(*pPacketNum, hex64Buffer),
			requestedEntryCount);

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
#ifdef HR20
			case META_CONDITION_ADVISE_SCAN_MODE:

				META_PRINT_2  (META_MESSAGE_DEBUG, "MetaSupGetPreviousEntriesByTypePacketNum condition ADVISE_SCAN_MODE base=%s minEntries=%d",
						MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer),
						pCondition->conditionParams.scanMode.minEntryCount);

				/* the 'real' function does not return status */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, pCondition->conditionParams.scanMode.basePacketNumber, &refPol, &refPolStartPacketNum, &refPolEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer));
					return (metaStatus);
				}
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, &pol, &polStartPacketNum, &polEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol for packet num =%s",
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
#endif
			default:
				META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetPreviousEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
		}
	}

	if ((metaStatus = MetaSupGetPreviousEntriesByType (playConHandle,
													requestedEntryCount,
													type,
													*pPacketNum,
													pEntryArray,
												    pReturnedEntryCount)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetPreviousEntriesByTypePacketNum: MetaSupGetNextEntriesByType ret %d",
					metaStatus);
	}

	META_PRINT_3  (moduleDebug, "MetaSupGetPreviousEntriesByTypePacketNum req %u, ret %u; first packet %s.",
				requestedEntryCount,
				*pReturnedEntryCount,
				((*pReturnedEntryCount > 0) ? MetaUtlXi64ToHex(pEntryArray[0].packetNum, hex64Buffer) : "-"));

	*pPopulatedEntryCount = *pReturnedEntryCount;

	if (pCondition != NULL)
	{
		/* adjust starting place for query due to added conditions */
		switch (pCondition->conditionType)
		{
#ifdef HR20
			case META_CONDITION_ADVISE_SCAN_MODE:
				/* newPositionPcktNum may have changed so update polEndPacketNum */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, NULL, &polStartPacketNum, NULL)) != META_SUCCESS)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol start for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				for (i = 0; i < *pReturnedEntryCount; i++)
				{
					/* if frame starts before key period starts, truncate number of returned frames */
					if (!XI64GE(&pEntryArray[i].packetNum, &polStartPacketNum))
					{
						/* i = number of valid entries until now, not including currently insected frame */
						*pReturnedEntryCount = i;
						break;
					}
				}

				break;
#endif
			default:
				META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupGetPreviousEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
		}
	}

		/* check if need to remove some entries due to added conditions */
	return(metaStatus);

}

/*===========================================================================*/
META_STATUS MetaSupNotifyPlaySpeedReport	(META_CONTEXT		playConHandle,
											 int				playbackSpeed,
											 XBOOL				bResetRequestRange)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId						= MSG_REPORT_SPEED;
	taskMsg.playConHandle				= playConHandle;
	taskMsg.perMsgData.speedData.playbackSpeed		= playbackSpeed;
	taskMsg.perMsgData.speedData.bResetRequestRange	= bResetRequestRange;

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
 * Note: This function is defined only in the c file and not in the header file
 * (it is called by meta_srv module using extern) => TODO - change it to public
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
META_STATUS MetaSchedAssignNotify	(META_CONTEXT			playConHandle,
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
	return(sendMessageToTask(&taskMsg));
}

/*===========================================================================*/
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
	if ((metaStatus = sendMessageToTask(&taskMsg)) != META_SUCCESS)
	{
		return(metaStatus);
	}

        return(META_SUCCESS);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupSetPlaybackTime	(META_CONTEXT			playConHandle,
									 META_TIME				timeMilli,
									 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;
	META_PLAYBACK_TYPE			playType;

	if ((metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  fail on need to update variables for client (or invalid) playbacks
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaSupSetPlaybackTime: called on Context=%#x playback type=%d!",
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

	metaStatus = MetaIndexGetOffset(playConHandle, timeMilli, &taskMsg.perMsgData.packetNumber);

	if (( metaStatus != META_SUCCESS)
		&& (metaStatus != META_WARN_AFTER_END)
		&& (metaStatus != META_WARN_BEFORE_BEGIN))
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
	  Set the current packet number and time.
	 */
	NDS_OS_Enter_Critical();
	pPlayContext->currentPacket	= taskMsg.perMsgData.packetNumber;
	pPlayContext->currentTime	= timeMilli;
	NDS_OS_Exit_Critical();
	if ((metaStatus = sendMessageToTask(&taskMsg)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if (pPacketNumber)
	{
		*pPacketNumber = taskMsg.perMsgData.packetNumber;
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupSetPlaybackTimeByType   (META_CONTEXT			playConHandle,
											META_TIME				timeMilli,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry)
{
	META_STATUS					metaStatus;
	int							osStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;
	META_ENTRY					entry;
	META_PLAYBACK_TYPE			playType;

	if ((metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  fail on need to update variables for client (or invalid) playbacks
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaSupSetPlaybackTimeByType: called on Context=%#x playback type=%d!",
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
	metaStatus = MetaIndexGetEntryByTimeType(playConHandle, timeMilli, type, &entry);

	if (   metaStatus != META_SUCCESS
		&& metaStatus != META_WARN_BEFORE_BEGIN
		&& metaStatus != META_WARN_AFTER_END)
	{
		return(metaStatus);
	}

	taskMsg.perMsgData.packetNumber = entry.packetNum;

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

	/*
	  Now send the message to the Task, for it to process the request.
	 */
	osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, 
									 &taskMsg, 
									 sizeof(taskMsg));
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupSetPlaybackTimeType: NDS_OS_Send_MessageEx returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	if(pEntry)
	{
		(*pEntry) = entry;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupGetPlaybackTimeByType   (META_CONTEXT            playConHandle,
											META_TIME				timeMilli,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry)
{

	META_STATUS					metaStatus;
    SUP_PLAY_CONTEXT         *pPlayContext;
	META_PLAYBACK_TYPE			playType;

	if (!pEntry)
	{
		META_PRINT_0  (META_MESSAGE_ERROR, "MetaSupGetPlaybackTimeType is called with NULL entry!");
		return(META_SUCCESS);
	}

	if ((metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  fail on need to update variables for client (or invalid) playbacks
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
        META_PRINT_2  (META_MESSAGE_ERROR, "MetaSupGetPlaybackTimeByType: called on Context=%#x playback type=%d!",
					  playConHandle,
					  playType);
		return(META_FAIL_NO_CLIENT_SUPPORT);
	}

	/*
      Get the play Context, returning failure on error.
	 */
    if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

    metaStatus = MetaIndexGetEntryByTimeType(playConHandle, timeMilli, type, pEntry);

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupGetNextEntriesByType  (META_CONTEXT		playConHandle,
										  unsigned int		requestedEntryCount,
										  META_ENTRY_TYPE	type,
										  META_PACKET_NUM   packetNumber,
										  META_ENTRY		*pEntryArray,
										  unsigned int		*pReturnedEntryCount)
{

	META_PLAYBACK_TYPE			playType;
	META_STATUS					metaStatus;

	if ((metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  fail on need to update variables for client (or invalid) playbacks
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaSupGetNextEntriesByType: called on Context=%#x playback type=%d!",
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
/*===========================================================================*/
META_STATUS MetaSupGetPreviousEntriesByType    (META_CONTEXT		playConHandle,
											    unsigned int		requestedEntryCount,
												META_ENTRY_TYPE		type,
												META_PACKET_NUM     packetNumber,
												META_ENTRY			*pEntryArray,
												unsigned int		*pReturnedEntryCount)
{
	META_PLAYBACK_TYPE			playType;
	META_STATUS					metaStatus;

	if ((metaStatus = MetaUtlGetPlaybackType(playConHandle, &playType)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  fail on need to update variables for client (or invalid) playbacks
	*/
	if ((playType != META_PLAYBACK_STANDALONE) &&
		(playType != META_PLAYBACK_SERVER))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaSupGetPreviousEntriesByType: called on Context=%#x playback type=%d!",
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
/*===========================================================================*/
META_STATUS MetaSupConvertTime	(META_CONTEXT			playConHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS				status;
	META_STATUS             endStatus;
	META_TIME				absoluteTime;
	META_PACKET_NUM			basePacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	META_PACKET_NUM         pktNum;
	XBOOL					bOriginEndWithZero;

	bOriginEndWithZero = XFALSE;
	endStatus = META_SUCCESS;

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
		status = MetaIndexGetLastRecordedPacketAndTime(
									playConHandle,
									&pktNum,
									&absoluteTime);
		/*	
			If convert was called with origin end and offset=0,
			no need to convert because	we have the right values 
			from calling MetaIndexGetLastRecordedPacketAndTime.
		*/
		if (XI64Equal0(&timeOffset))
		{
			bOriginEndWithZero = XTRUE;
		}
		 		
		if (status != META_SUCCESS)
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
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupConvertTime: Invalid time origin %d!",
					  timeOrigin);
		return(META_FAIL_INVALID_TIME);
	}

	if (bOriginEndWithZero == XFALSE)
	{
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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaSupConvertTime: Invalid time origin %d!",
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
	}

	/*
      Return the time and packet number, as requested.
	 */
	if (pNewTime)
	{
		*pNewTime = absoluteTime;
	}

	if (pPacketNumber)
	{
		*pPacketNumber = pktNum;
    }

	META_PRINT_4  (moduleDebug, 
				   "MetaSupConvertTime returning status=%d(=%s) time=%s, packet=%s.",
				   endStatus,
				   MetaUtlStatusToString(endStatus),
				   ((pNewTime) ? MetaUtlXi64ToHex(*pNewTime, hex64Buffer) : "-"),
				   ((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "-"));

	return(endStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupConvertPacket (META_CONTEXT        playConHandle,
                                  META_PACKET_NUM     packetNumber,
                                  META_TIME          *pTime,
                                  META_PACKET_NUM    *pNewPacketNumber)
{
	META_STATUS				status;
	META_STATUS				tmpStatus;
	META_PACKET_NUM         pktNum;
	META_TIME               timeMilli;
	META_PACKET_NUM			recInitialPkt;
	META_TIME				recInitialTime;
	MASTER_CONTEXT_INFO		masterConInfo;
	PLAY_CONTEXT_INFO		playConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	status = MetaIndexGetTime(playConHandle, packetNumber, &timeMilli);

	if (   (status != META_SUCCESS)
		&& (status != META_WARN_AFTER_END)
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}

	if (   (status == META_WARN_AFTER_END)
		|| (status == META_WARN_BEFORE_BEGIN))
	{
		tmpStatus = MetaIndexGetOffset(playConHandle, timeMilli, &pktNum);
		if (   (tmpStatus != META_SUCCESS)
			&& (tmpStatus != META_WARN_AFTER_END)
			&& (tmpStatus != META_WARN_BEFORE_BEGIN) )
		{
			return(tmpStatus);
		}
	}
	else
	{
		pktNum = packetNumber;
	}

	tmpStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if (tmpStatus != META_SUCCESS)
	{
		return (tmpStatus);
	}

	tmpStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XTRUE, &masterConInfo);
	if (tmpStatus != META_SUCCESS)
	{
		return (tmpStatus);
	}

	if (masterConInfo.actionType == META_ACTION_TYPE_RECORD)
	{
		/*	(MSCQ990313) 
			In case we are playing in Near Live in append and we are called to MetaConvertPacket where
			the following conditions exist:
			1. As a result of the truncate in append, lastRecordedEntry is BEFORE the append offset.
			2. The requested packet to convert is after the append point.
			3. No new index entry was yet recorded - meaning the returned convert packet is
			   smaller than the append offset AND the status is AFTER_END.
		*/
		XI64SetLong(&recInitialPkt, 0, 0);
		XI64SetLong(&recInitialTime, 0, 0);
		tmpStatus = MetaIndexGetRecordInitialPktAndTime(playConInfo.masterConHandle, &recInitialPkt, &recInitialTime);
		if (	(tmpStatus == META_SUCCESS)	
			&&	(!XI64Equal0(&recInitialPkt))
			&&	(XI64GE(&packetNumber, &recInitialPkt))
			&&	(	(!XI64GE(&pktNum, &recInitialPkt))
				 &&	(status == META_WARN_AFTER_END) 
				 )
			)
		{
			timeMilli = recInitialTime;
			pktNum = recInitialPkt;

			META_PRINT_2  (moduleDebug, 
				"convert packet was called with packet>appendPkt but lastRecordedEntry<appendPkt, "
				"returning META_WARN_AFTER_END and the append point: time=%s, packet=%s.",
				MetaUtlXi64ToHex(timeMilli, hex64Buffer),
				MetaUtlXi64ToHex(pktNum, hex64Buffer2));


			if (XI64Equal(&packetNumber, &recInitialPkt))
			{
				status = META_SUCCESS;
			}
		}
	}

	if(pTime)
	{
		 *pTime = timeMilli;
	}

	if(pNewPacketNumber)
	{
		*pNewPacketNumber = pktNum;
	}

	META_PRINT_3  (moduleDebug, "MetaSupConvertPacket returning (status=%d, time=%s, packet=%s)",
		status,
		(pTime ? MetaUtlXi64ToHex(*pTime, hex64Buffer) : "-"),
		(pNewPacketNumber ? MetaUtlXi64ToHex(*pNewPacketNumber, hex64Buffer2) : "-"));

	return(status);
}
#endif

/*===========================================================================*/
META_STATUS MetaSupConvertPtsToTimeAndPacket (
						META_CONTEXT        	playConHandle,
					   	META_PTS               	*pPts,
					   	META_PLAYBACK_ORIGIN     origin,					   
					   	META_TIME           	*pTimeOffset, /* time relative to origin (pos/neg) */
					   	META_PACKET_NUM     	*pPacketOffset, /* packet relative to origin (pos/neg) */
					   	XBOOL               	isSearchForward, /* XTRUE=search forwards, XFALSE=backward */
					   	XULONG					maxSearchTime, /* how long to search from origin point */
					   	META_TIME          		*pOutTime,
					   	META_PACKET_NUM    		*pOutPacketNumber)
{
	META_STATUS 			metaStatus;
	META_PACKET_NUM			searchStartPkt;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(pTimeOffset);
	UNUSED_ARGUMENT(pPacketOffset);

	metaStatus = META_SUCCESS;

	/* First get the origin point from where to search */
	if (origin == META_PLAYBACK_ORIGIN_INJECTION_POSITION)
	{
		/*
			The playback position returned by MetaSupGetPlaybackPosition is
			the injection position
		*/
		metaStatus = MetaSupGetPlaybackPosition(playConHandle, &searchStartPkt, NULL);	

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_2( META_MESSAGE_ERROR, "MetaSupGetPlaybackPosition con=%#x returned status = %d",
						  playConHandle,
						  metaStatus);
		}
		else
		{
			/*
				In the future, when pTimeOffset and pPacketOffset are used,
				add/subtract it from searchStartPkt before passing the
				value to MetaIndexConvertPtsToTimeAndPacket			
			*/
			metaStatus = MetaIndexConvertPtsToTimeAndPacket (
													playConHandle,
						   							pPts,
						   							searchStartPkt, 
						  	 						isSearchForward,
						   							maxSearchTime, 
						   							pOutTime,
						   							pOutPacketNumber);
		}
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_1( META_MESSAGE_ERROR, "MetaIndexConvertPtsToTimeAndPacket returned status = %d",
						  metaStatus);
		}
	}
	else
	{
		META_PRINT_1( META_MESSAGE_WARN, "origin = %d not currently supported",
					  origin);

		metaStatus = META_FAIL_INVALID_PARAM;
	}

	return (metaStatus);
}


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupConvertFilePacket   (META_FILE_DIR				directoryHandle,
										META_PACKET_NUM		        packetNumber,
										META_TIME                  *pTime,
										META_PACKET_NUM            *pNewPacketNum)

{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	int							startPlayContext;
	META_CONTEXT				masterConHandle;
	META_CONTEXT				playConHandle;
	META_CONTEXT_OFF			contextOff;
	META_URL					dest_url;
	XBOOL						canOpen;

	/*
	  If the MDI is terminating, do not attach to a playback.
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		return(META_FAILURE);
	}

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
		metaStatus = MetaManStartPlay(directoryHandle, dest_url, NULL, XTRUE,META_CONTENT_ENCRYPTION_TYPE_INVALID, &playConHandle);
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
		META_PRINT_1 (moduleDebug, 
					  "MetaSupConvertFilePacket(con=%#x)",
					  playConHandle);

		metaStatus = MetaSupConvertPacket(playConHandle, packetNumber, pTime, pNewPacketNum);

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

/*===========================================================================*/
#ifdef HR20
META_STATUS MetaSupGetAdviseModeMinJump	(META_CONTEXT			playConHandle,
										 META_TIME			   *pMinJump)
{
	META_STATUS		metaStatus;

	if (MinJumpHandlerFunction == NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaSupGetAdviseModeMinJump: No Conversion Function registered!");
		return(META_FAIL_CONV_NOT_AVAIL);
	}

	metaStatus = (*MinJumpHandlerFunction) (playConHandle, pMinJump);
	return(metaStatus);
}
#endif

/*===========================================================================*/
#ifdef HR20
META_STATUS MetaSupGetPolByPacketNum	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM	    refPacketNumber,
										 int				   *pPolarity,
										 META_PACKET_NUM	   *pKeyPeriodStart,
										 META_PACKET_NUM	   *pKeyPeriodEnd)
{
	META_STATUS		metaStatus;

	if (PolByPacketNumHandlerFunction == NULL)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaSupGetPolByPacketNum: No get polarity by packet number Function registered!");
		return(META_FAILURE);
	}

	metaStatus = (*PolByPacketNumHandlerFunction) (playConHandle, refPacketNumber, pPolarity, pKeyPeriodStart, pKeyPeriodEnd);
	return(metaStatus);

}
#endif

/*===========================================================================*/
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
/*===========================================================================*/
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
		META_PRINT_2  (moduleDebug, "fnRecordStart: %u(con=%#x)",
					pMasterContext->fnRecordStartNotify,
					masterConHandle);

		(*pMasterContext->fnRecordStartNotify) (masterConHandle);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaReportRecordStopped	(META_CONTEXT			masterConHandle)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	META_FILE_DIR				directoryHandle;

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
		META_PRINT_2  (moduleDebug, "fnRecordStop: %u(con=%#x)",
					pMasterContext->fnRecordStopNotify,
					masterConHandle);

		(*pMasterContext->fnRecordStopNotify) (masterConHandle);
	}

	if (pMasterContext->filesClosedNotify.fnFilesClosedNotify)
	{
		META_PRINT_1  (
				moduleDebug, 
			"fnRecordStop, (con=%#x): notify client files are close",
			masterConHandle);

		(*(pMasterContext->filesClosedNotify.fnFilesClosedNotify))
								(masterConHandle,
								 pMasterContext->connectionHandle);
	}

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaReportVerifierRange	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		startPacketNumber,
									 META_PACKET_NUM		endPacketNumber)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_PACKET_NUM				currentPacketNumber;
	META_TIME					currentTime;
	META_TIME				   *pCurrentTime;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif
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

		META_PRINT_4  (moduleDebug, "fnRange: %s:%s, pkt=%s, tim=%s",
					  MetaUtlXi64ToHex(startPacketNumber, hex64Buffer),
					  MetaUtlXi64ToHex(endPacketNumber, hex64Buffer2),
					  MetaUtlXi64ToHex(currentPacketNumber, hex64Buffer3),
					  MetaUtlXi64ToHex(currentTime, hex64Buffer4));

		(*pPlayContext->fnPlaybackRangeNotify) (playConHandle, startPacketNumber, endPacketNumber, currentPacketNumber, currentTime);
		pPlayContext->isRangeReported = XTRUE;
	}

	return(META_SUCCESS);
}
/*===========================================================================*/
META_STATUS MetaReportClosedRange(META_CONTEXT          playConHandle)
{
    META_STATUS                 metaStatus;
    SUP_PLAY_CONTEXT           *pPlayContext;
    META_PACKET_NUM             currentPacketNumber;
    META_TIME                   currentTime;
    META_TIME                  *pCurrentTime;
    META_PLAYBACK_TYPE          playType;
    META_PACKET_NUM         contextStart;
    META_PACKET_NUM         contextEnd;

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

        MetaUtlSetInvalidUI64(&contextStart);
        MetaUtlSetInvalidUI64(&contextEnd);

        META_PRINT_0  (moduleDebug,
                       "reportClosedRange: notifying closed range to client and setting context as closed inf-inf");

        (*pPlayContext->fnPlaybackRangeNotify) (playConHandle, contextStart, contextEnd, currentPacketNumber, currentTime);
    }

    return(META_SUCCESS);
}

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaRepConversionProgress	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		conversionPacket,
										 META_STATUS			conversionStatus)
{
	META_TIME					conversionTime;

	/*
	  Convert the packet number to time, and call the Conversion Progress
	  notification function (if any).
	 */
	if (ConvertProgressFunction != NULL)
	{
		if (MetaIndexGetTimeByMaster(masterConHandle, conversionPacket, &conversionTime) != META_SUCCESS)
		{
			XI64SetLong(&conversionTime, 0, 0);
		}
		(*ConvertProgressFunction) (masterConHandle, conversionTime, conversionStatus);
	}

	return(META_SUCCESS);
}
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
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
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaRepConversionEnd: invalid handle %u!",
					  masterConHandle);
	}
	else
	{
	META_PRINT_2  (moduleDebug, "MetaRepConversionEnd(con=%#x); rec=%u.",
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
/*===========================================================================*/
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
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaRecordAttach: invalid handle %u!",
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
	META_PRINT_3  (moduleDebug, "MetaRecordAttach(con=%#x); rec=%u play=%u.",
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

/*===========================================================================*/
META_STATUS MetaPlayAttach	(META_CONTEXT			playConHandle)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get a pointer to the Context.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaPlayAttach: invalid handle %u!",
					  playConHandle);
	}
	else
	{
		META_PRINT_2  (moduleDebug, "MetaPlayAttach(con=%#x); play=%u.",
					  playConHandle,
					  pPlayContext->playAttachCount);

		pPlayContext->playAttachCount++;
	}

	return(metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaRecordDetach: invalid handle %u!",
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
		META_PRINT_3  (moduleDebug, "MetaRecordDetach(M.con=%#x); rec=%u, play=%u.",
					  masterConHandle,
					  pMasterContext->recordAttachCount,
					  pPlayContext->playAttachCount);

		if (   pMasterContext->recordAttachCount == 0
			|| pPlayContext->playAttachCount == 0)
		{
			META_PRINT_2  (META_MESSAGE_FATAL, "MetaRecordDetach: No Record/play attachments to M.Con %#x P.Con %#x!",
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
				/*	Since MetaManStopRecord was already called - it means that MetaReportRecordStopped
					was already called as well and fnFilesClosedNotify was called (if relevant).
					Now it can be set to NULL	*/
				pMasterContext->filesClosedNotify.fnFilesClosedNotify = NULL;
				/*
				  If no context is active and we are in the middle of termination, notify 
				  the caller.
				 */
				handleTermNotify();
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

/*===========================================================================*/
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
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaPlayDetach: invalid handle %u!",
						  playConHandle);
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		META_PRINT_3  (moduleDebug, "MetaPlayDetach(con=%#x); rec=%u, play=%u.",
					  playConHandle,
					  pMasterContext->recordAttachCount,
					  pPlayContext->playAttachCount);

		if (pPlayContext->playAttachCount == 0)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaPlayDetach: No Play attachments to context %#x!",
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
				 /*
				  If no context is active and we are in the middle of termination, notify 
				  the caller.
				 */
				handleTermNotify();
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
				 /*
				  If no context is active and we are in the middle of termination, notify 
				  the caller.
				 */
				handleTermNotify();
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

/*===========================================================================*/
META_STATUS MetaSupGetPmtByTime		(META_CONTEXT			contextHandle,
									 const char				*pmtVariableName,
									 int					timeOrigin,
									 META_TIME				timeOffset)
{
	META_STATUS					metaStatus;
	META_STATUS                 convertStatus; 
	TASK_MSG					taskMsg;

	META_TIME				absoluteTime;
	META_PACKET_NUM         reqPkt;


	META_PRINT_1  (moduleDebug, "MetaSupGetPmtByTime(con=%#x)", contextHandle);
	
	/*
	  Convert the time to an absolute time.
	 */
	convertStatus = MetaSupConvertTime(contextHandle, timeOrigin, timeOffset, &absoluteTime, &reqPkt);

	if ( (convertStatus != META_SUCCESS) 
			&& (convertStatus != META_WARN_AFTER_END)	
			&& (convertStatus != META_WARN_BEFORE_BEGIN))
	{
		return(convertStatus);
	}

	taskMsg.msgId = MSG_GET_PMT_ONLY;
	taskMsg.playConHandle = contextHandle;
	strcpy(taskMsg.perMsgData.getPmtMsg.pmtVarName, pmtVariableName);
	taskMsg.perMsgData.getPmtMsg.pmtReqPkt = reqPkt;

	if ((metaStatus = sendMessageToTask(&taskMsg)) != META_SUCCESS)
	{
	   return(metaStatus);
	}
	else
	{
		return(convertStatus);
	}

}

/*===========================================================================*/
META_STATUS MetaSupFlushTimer(void)
{
	TASK_MSG taskMsg;

	taskMsg.msgId = MSG_FLUSH_ALL;
	return(sendMessageToTask(&taskMsg));
}

/*===========================================================================*/
META_STATUS MetaSupFlushRecord(META_CONTEXT		masterConHandle)
{
	return (MetaManFlushRecord(masterConHandle));
}

/*===========================================================================*/
META_STATUS MetaSupGetBeginAndEndAnsiTimeByDir (
										META_FILE_DIR	 directoryHandle,
										XULONG			*pBeginningAnsiTimeSec,
										XULONG			*pEndAnsiTimeSec)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	int							startPlayContext;
	META_CONTEXT				masterConHandle;
	META_CONTEXT				playConHandle;
	META_TIME			    	timeOffset;
	META_PACKET_NUM				cutPacket;
	META_URL					dest_url;
	META_CONTEXT_OFF			contextOff;
	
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
		strcpy(dest_url, "localhost");
		metaStatus = MetaManStartPlay(directoryHandle, dest_url, NULL, XFALSE,META_CONTENT_ENCRYPTION_TYPE_INVALID, &playConHandle);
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
		META_PRINT_1(moduleDebug, "MetaSupGetBeginAndEndAnsiTime(con=%#x)",
					 playConHandle);

		/* get the cutpoint */
		XI64SetLong(&timeOffset, 0, 0);
		metaStatus = MetaSupConvertTime(playConHandle, META_ORIGIN_FILE_BEGIN, timeOffset, NULL, &cutPacket);
		if (metaStatus == META_WARN_BEFORE_BEGIN)
		{
			META_PRINT_1(
				moduleDebug, 
				"MetaSupGetBeginAndEndAnsiTime(con=%#x) "
				"setting status to META_SUCCESS",
				playConHandle);
			metaStatus = META_SUCCESS;
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaSrvGetBeginAndEndAnsiTime (playConHandle, 
                                                        cutPacket, 
				                                        pBeginningAnsiTimeSec,
				                                        pEndAnsiTimeSec);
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
	TASK_MSG					taskMsg;
	META_PLAY_NOTIFY_FUNCS	  **ppPlayNotifyFunctions;
	META_FN_PL_POS_NOTIFY		fnPlayPositionNotify;
	META_FN_PL_RANGE_MODE_NOTIFY	fnPlayRangeModeNotify;
	META_FN_PL_RANGE_NOTIFY		fnPlayRangeNotify;
	META_FN_PL_SPEED_NOTIFY		fnPlaySpeedNotify;
	META_FN_PL_ADVISE_RANGE_NOTIFY	fnPlayAdviseRangeNotify;
	int							creationComplete;
	META_PLAYBACK_TYPE			playType;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(dummy);

	/*
	  Wait for the Context Control Semaphore to be released, before starting.
	 */
	creationComplete = (MetaUtlAcquireContextSem(META_NULL_HANDLE) == META_SUCCESS) &&
					   (MetaUtlReleaseContextSem(META_NULL_HANDLE) == META_SUCCESS);
	META_PRINT_0  (moduleDebug, "playDriverPositionTask starting ...");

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
				META_PRINT_1  (META_MESSAGE_FATAL, "playDriverPositionTask: failed to get playback type",
							taskMsg.playConHandle);
				break;
			}

			if (playType != META_PLAYBACK_CLIENT)
			{
				if (MetaVarSetPlayPacket(taskMsg.playConHandle, taskMsg.perMsgData.packetNumber) != META_SUCCESS)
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
		case MSG_TERM_NOTIFY:
			handleTermNotify();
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
					(*fnPlaySpeedNotify) 
								(taskMsg.playConHandle,
							 	 taskMsg.perMsgData.speedData.playbackSpeed,
								 taskMsg.perMsgData.speedData.bResetRequestRange);
				}
			}
			break;
		case MSG_GET_PMT_ONLY:
			if (MetaSrvGetPmtByTime(taskMsg.playConHandle, 
									taskMsg.perMsgData.getPmtMsg.pmtReqPkt, 
									taskMsg.perMsgData.getPmtMsg.pmtVarName)!= META_SUCCESS)
			{
				META_PRINT_0  (META_MESSAGE_ERROR, "MetaSrvGetPmtByTime: failed to get PMT");
			}
			break;
		case MSG_FLUSH_ALL:
			/* flush_all message */
			if (MetaUtlFlushAll()!= META_SUCCESS)
			{
				META_PRINT_0  (META_MESSAGE_ERROR, "MetaUtlFlushAll: failed");
			}
			break;
		default:
			META_PRINT_1  (META_MESSAGE_FATAL, "playDriverPositionTask: Invalid message ID %u!",
						  taskMsg.msgId);
			break;
		}
	}

	/*
	  An error occurred.  Report it and go into an infinite loop.
	 */
	META_PRINT_0  (META_MESSAGE_FATAL, "playDriverPositionTask fatal error!");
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
 * handleTermNotify -- if there is a termination request, handle it
 *
 * If there is a termination request and no context is active, notify the caller
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						other failure status otherwise
 *
 ******************************************************************************/
static META_STATUS handleTermNotify	(void)
{
	XBOOL canTerminate;

	if(termDescriptor.fnTermNotify != NULL)
	{
		MetaUtlCanTerminate	(&canTerminate);
		if(canTerminate == XTRUE)
		{
			MetaUtlSetControlState (META_CONTROL_TERMINATED);
			(*termDescriptor.fnTermNotify)(termDescriptor.pNotifyData);
			termDescriptor.fnTermNotify = NULL;
			termDescriptor.pNotifyData	= NULL;
		}
	}

	MIL_LOG_0(META_SUCCESS, TERMINATE_MDI__);

	return(META_SUCCESS);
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

	osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, 
									 pTaskMsg, 
									 sizeof(*pTaskMsg));
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_sup sendMessageToTask(msgId=%u): NDS_OS_Send_MessageEx returned status %d!",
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
	XI64				zero64;
	XI64				metaMaxPacket;
	META_STATUS			metaStatus;
	META_STATUS			tempStatus;
	SUP_PLAY_CONTEXT   *pPlayContext;

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return (metaStatus);
	}

	if (pPlayContext->isRangeReported == XFALSE)
	{
		XI64SetLong(&zero64, 0, 0);
		MetaUtlSetInvalidUI64(&metaMaxPacket);

		metaStatus = MetaReportVerifierRange(playConHandle, zero64, metaMaxPacket);
	}

	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}
	return(metaStatus);
}

/******************************************************************************
 *
 * getSafeLastTimeAndPacket  -- Get a recording's safe time and packet
 *
 * This function receives the recorded file directory, and returns the “safe”
 * time and packet of the recording.
 *
 * *** It is assumed that we need to use the backup descriptor file. ***
 *
 * First the backup descriptor file is renamed to the descriptor file and then
 * it will return the actual duration minus two flush periods (i.e.: if the
 * (duration is 1 hour, and flush timer is fired every 30 seconds, the function
 * will return 59 minutes).
 *
 * INPUTS
 *		directoryHandle		: The recording directory.
 *		backupFileLength	  The length of the backup file	
 *
 * OUTPUTS
 *		pLastTime	: The time of the last safe MDI index (in milliseconds from the
 *					  beginning of the recording)
 *		pLastPacket	: Packet corresponding the last time.
 *		returns		META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
static META_STATUS getSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
											 XI64				backupFileLength,
										     META_TIME		   *pLastTime,
										     META_PACKET_NUM   *pLastPacket)
{
	META_STATUS				metaStatus;
	META_TIME				timeOffset;
	META_TIME				safeTimeBack;

	XI64SetLong(&timeOffset, 0, 0);

	metaStatus = META_SUCCESS;

	/* 
		if backup file is empty, don't copy it and don't call MetaSupConvertFileTime, 
		rather set last time and packet to be 0
	*/
	if (!XI64Equal0(&backupFileLength))
	{
	/* rename the backup file to be the descriptor file */
	metaStatus = MetaRecoverFileByDir(
							directoryHandle,
							META_BUFFER_FILE_NUM(META_DESC2_FILE,1),
							META_BUFFER_FILE_NUM(META_DESC_FILE,1));
	if (metaStatus != META_SUCCESS)
	{

		META_PRINT_1  (META_MESSAGE_ERROR, "getSafeLastTimeAndPacket: MetaRecoverFileInDir returned error = %d",
					  metaStatus);
		return(metaStatus);
	}

	if ((metaStatus = MetaSupConvertFileTime(directoryHandle,
											 META_ORIGIN_END,
											 timeOffset,
											 pLastTime,
											 pLastPacket)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_ERROR, "getSafeLastTimeAndPacket: MetaSupConvertFileTime(1) returned error %d",
					  metaStatus);
		return(metaStatus);
	}
	}
	else
	{
		XI64SetLong(pLastTime, 0, 0);
		XI64SetLong(pLastPacket, 0, 0);
		return(metaStatus);
	}

	XI64SetLong(&safeTimeBack, 0, 2*META_FLUSH_PERIOD);
	/*
	  if pLastTime is more than 2 flush periods, calculate safe time and
	  packet.
	*/
	if (!XI64GE(&safeTimeBack, pLastTime))
	{

		XI64Sub(&timeOffset, pLastTime, &safeTimeBack);
		if ((metaStatus = MetaSupConvertFileTime(
									directoryHandle,
									META_ORIGIN_RECORD_BEGIN,
									timeOffset,
									pLastTime,
									pLastPacket)) != META_SUCCESS)
		{
			META_PRINT_1  (META_MESSAGE_ERROR, "getSafeLastTimeAndPacket: MetaSupConvertFileTime(2) returned error %d",
						  metaStatus);
			return(metaStatus);
		}
	}
	else
	{
		/* pLastTime is less or equal than 2 flush periods => set to 0 both time and packet */
		XI64SetLong(pLastTime, 0, 0);
		XI64SetLong(pLastPacket, 0, 0);
	}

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
/*===========================================================================*/
META_STATUS MetaSupPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	META_PRINT_2  (moduleDebug, "MetaSupPrRecStat: %u open record, %u close record notification functions.",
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

	META_PRINT_6  (moduleDebug, "MetaSupPrRecStat(M.con=%#x, P.con %#x):rec=%u,play=%u,time=%s,pkt=%s",
				  masterConHandle,
				  masterConInfo.playConHandle,
				  pMasterContext->recordAttachCount,
				  pPlayContext->playAttachCount,
				  MetaUtlXi64ToHex(pPlayContext->currentTime, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer2));

	if ((metaStatus = MetaManRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaManRecordContextStat(%u,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaSupPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	PLAY_CONTEXT_INFO			playConInfo;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	META_PRINT_3  (moduleDebug, "MetaSupPrPlStat: %u open play, %u close play, %u play notification functions.",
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

	META_PRINT_5  (moduleDebug, "MetaSupPrPlStat(P.con=%#x, M.con %#x):play=%u,time=%s,pkt=%s",
				  playConHandle,
				  playConInfo.masterConHandle,
				  pPlayContext->playAttachCount,
				  MetaUtlXi64ToHex(pPlayContext->currentTime, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer2));

	if ((metaStatus = MetaManPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaManPlayContextStat(%u,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  metaStatus);
	}

	return(META_SUCCESS);
}
