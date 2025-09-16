/******************************************************************************
 *
 * meta_utl.c -- Meta Manager utilities source file
 *
 * This file contains utility function used within the Meta Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 14-11-04 15:03 $
 *					 $Revision: 33 $
 *
 ******************************************************************************/

#include <stdarg.h>
#include <string.h>
#include <stdio.h>		/* to call data formatting functions */
#include "porting.h"

/* for XDEBUG API */
#include "xdebug_ng.h"
#include "xporting.h"

#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_srv.h"

#include "meta_tvc.h"
#include "meta_alm.h"
#include "meta_man.h"
#include "meta_ext_rasp.h"

/*
  Define identification string for the Hello message.
 */
#define FILE_NAME			"meta_utl.c"
static const char *helloString		= FILE_NAME;

/*
  This macro uses modulo calculation in order to find the offet in the array
 */
#define CONTEXT_HANDLES_OFFSET(contextHandle)	\
				((META_CONTEXT_OFF) ((contextHandle) % (META_MAX_CONTEXTS)))

/*	
	We don't want the printing of TRACE2 to come out. This causes 
	some platforms to hang or work very slowly.
	Since working with XDEBUG ng, in order to get 
	XDEBUG_LEVEL_API_ENABLE	and XDEBUG_LEVEL_EAPI_ENABLE 
	we had to change the MDI makefile to 
	XDEBUG_LAB_COMPILE_LEVEL which equals TRACE2.

#define	PRINT_TRACE2	1
*/

/* for XDEBUG API */

XDEBUG_DEFINE_VAR(MDI)
XDEBUG_DEFINE_FILE("",MDI)

/******************** TYPE DEFINITIONS ****************************************/

/*
  Define a type for the header of an allocated block.
	- If the block is in use, it will contain the block's size in bytes.
	- If not, it will contain a link to the next on the free list.
  The block itself immediately follows this header.
 */
typedef union _MALLOC_HEAD
{
	XULONG						blockSize;
	union _MALLOC_HEAD	   *next;
} MALLOC_HEAD;

/*
  Define a type for a header for allocated blocks of a given size.
 */
typedef struct _MALLOC_LIST_HEAD
{
	XULONG						blockSize;
	unsigned int				numberAllocated;
	MALLOC_HEAD				   *pFreeHead;
	struct _MALLOC_LIST_HEAD	   *pNextHead;
} MALLOC_LIST_HEAD;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static int fieldIsZero	(const XUCHAR				   *pField,
						 unsigned int					fieldLength);

static META_STATUS getContextOffsetForRealeseSem (META_CONTEXT			contextHandle,
												  META_CONTEXT_OFF     *pContextOff);

#ifndef META_NON_DEBUG
/* for XDEBUG API */
#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)

static META_STATUS getNumOfArgs(const char *formatString, int *numOfArgs);

static META_STATUS printErr1(int numOfArgs, const char *formatString, X10 parm_ptrs);

static META_STATUS printErr2(int numOfArgs, const char *formatString, X10 parm_ptrs);

static META_STATUS printWarn1(int numOfArgs, const char *formatString, X10 parm_ptrs);

static META_STATUS printTrace1(int numOfArgs, const char *formatString, X10 parm_ptrs);


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
#ifdef PRINT_TRACE2
static META_STATUS printTrace2(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif
#endif

/* the two functions below send prints to the serial port and to the disk together.*/
static META_STATUS printTrace1SD(int numOfArgs, const char *formatString, X10 parm_ptrs);

#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
static META_STATUS printTrace2SD(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif

#endif
#endif

/******************** MODULE-LEVEL DATA ***************************************/

/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
  fullModuleDebug may be set to META_MESSAGE_DEBUG to print debug messages
  that we normally don't bother with.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug		= META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		fullModuleDebug	= META_MESSAGE_ALL;
#endif
/*
  This value specifies the minimum level of messages to be printed by the Meta
  Manager.  Until it is set by MetaUtlPrintfSetLevel below, no messages will be
  printed.
 */
#if !((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL))
static META_MESSAGE_LEVEL		MetaMessageLevel = META_MESSAGE_NONE;
#endif
/*
  MasterContextInfo stores all of the Master Context Handles Info currently in
  use. An entry in the array is valid if the context handle does not equal
  META_NULL_HANDLE.
 */
static MASTER_CONTEXT_INFO		MasterContextInfo[META_MAX_CONTEXTS];
static META_CONTEXT				lastMasterContextHandle;

/*
  PlayContextInfo stores all of the Play Context Handles currently in use
  and for each Play Context the associated Master Context is stored.
  An entry in the array is valid if it does not equal META_NULL_HANDLE.
 */
static PLAY_CONTEXT_INFO		PlayContextInfo[META_MAX_CONTEXTS];
static META_CONTEXT				lastPlayContextHandle;


/*
  Define a semaphore to protect access to each Master Context's data and its
  associated play contexts.
 */
static META_OS_SEMAPHORE		MasterContextSemaphores[META_MAX_CONTEXTS];

/*
  Define the Context Control Semaphore, which serves 2 purposes.
	1)	It is first made available following initialization.  A created task
		must wait before accessing its message queue; it does this by acquiring
		the semaphore and immediately (following acquisition) releasing it.
	2)	Thereafter, it is used to protect starting and stopping of Context
		Record and Playback.
 */
static META_OS_SEMAPHORE		contextControlSem;


/* 
  Define a semaphore to synchronize between tasks.
*/
static META_OS_SEMAPHORE		synchSem;

/*
  Define the header for the linked list of headers of allocated blocks.
 */
static MALLOC_LIST_HEAD		   *pMallocListHead;

/*
  Define a format string for MetaUtlXi64ToHex to store an ASCII hex string.
  An error results if the hex string generated will be too long for the
  META_HEX64 type.
 */
static const char			   *hex64Format = "%08x_%08x";

#if (META_HEX64_LENGTH < 18)   /* hex64Format will generated 18-char string */
#error hex64Format string is inconsistent with META_HEX64 length!
#endif

/*
  We define a introduction for each level of message.  Note that the offset of
  each string in this array *must* match the corresponding element in the
  META_MESSAGE_LEVEL enum!
 */
#if !((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL) || (defined META_NON_DEBUG))
static const char   *introStrings[] = {"NDS XMD ???  ",  /* undefined				*/
									   "NDS XMD:     ",  /* META_MESSAGE_ALL		*/
									   "NDS XMD DBG: ",  /* META_MESSAGE_DEBUG		*/
									   "NDS XMD WRN: ",  /* META_MESSAGE_WARN		*/
									   "NDS XMD ERR: ",  /* META_MESSAGE_ERROR		*/
									   "NDS XMD FTL: ",  /* META_MESSAGE_FATAL		*/
									   "NDS XMD: "};	 /* META_MESSAGE_REQUIRED	*/
#endif
/*
  Define a variable to use for setting and testing for invalid
  values
 */
static XI64			metaInvalidVal;

/*
  The global state of the MDI.
 */
static META_CONTROL_STATE	controlState;

/* flag that the flush timer is running */
static XBOOL isTimerRunning = XFALSE;

#ifndef META_NON_DEBUG
static const char   *metaDefStatusStrings[] = {
								"META_SUCCESS",
								"META_FAILURE",
								"META_FAIL_INTERNAL",
								"META_NOT_READY",
								"META_FAIL_FILE_SYSTEM",
								"META_FAIL_NO_AVAIL_CONTEXT",
								"META_FAIL_INVALID_CONTEXT",
								"META_FAIL_RTOS",
								"META_WARN_BEFORE_BEGIN",
								"META_WARN_AFTER_END",
								"META_FAIL_INDEX_ENTRY_NOT_FOUND",
								"META_FAIL_NO_CLIENT_SUPPORT",
								"META_FAIL_WRONG_RANGE_MODE",
								"META_FAIL_RASP_HIGH_LEVEL",
								"META_FAIL_FATAL_CANNOT_OPEN_DEVICE",
								"META_FAIL_FATAL_CANNOT_CLOSE_DEVICE",
								"META_FAIL_FATAL_DEVICE_IO_ERROR",
								"META_FAIL_RASP_STOP_ERROR",
								"META_FAIL_FATAL_DEVICE_FAILURE",
								"META_RASP_OVERFLOW",
								"META_ASYNCHRONOUS",
								"META_IN_USE"
#ifdef XTVSER_FEATURE_SAM
								,
								"META_FAIL_IP_ACCESS_DENIED",
								"META_FAIL_IP_MAX_SESSION_REACHED",
								"META_FAIL_IP_SERVER_ERROR",
								"META_FAIL_IP_NETWORK_DOWN",
								"META_FAIL_IP_REQUEST_TIMEOUT",
								"META_FAIL_IP_CONNECTION_ERROR"
#endif
								};

static const char   *metaSrvStatusStrings[] = {
								"META_STATUS_SRV_BASE",
								"META_FAIL_CONV_STOPPED",
								"META_FAIL_CONV_VER_ABORT",
								"META_FAIL_CONV_VER_TEMP",
								"META_WARN_CONV_UNCHANGED",
								"META_FAIL_CONV_VERIFIER",
								"META_FAIL_CONV_NOT_AVAIL",
								"META_FAIL_NO_RECORD_TIME",
								"META_FAIL_INVALID_SESSION",
								"META_FAIL_WRONG_SESSION",
		                        "META_IN_PROGRESS",
								"META_CP_CONVERTED",
								"META_FAIL_NO_CALLBACK_REG",
								"META_FAIL_CP_NOT_FOUND",
								"META_FAIL_INVALID_PARAM",
								"META_FAIL_NOT_ENOUGH_SPACE",
								"META_FAIL_UNRECOG_REQ_TYPE",
								"META_FAIL_CONVERT_UNAVAIL",
								"META_FAIL_BAD_CP",
								"META_FAIL_CP_UNCHANGED",
								"META_FAIL_INVALID_INPUT_FORMAT"};

static const char   *metaUtlStatusStrings[] = {
								"META_STATUS_INT_BASE",
								"META_FAIL_INVALID_GROUP",
								"META_FAIL_INVALID_VARIABLE",
								"META_FAIL_INVALID_ASSIGNMENT",
								"META_FAIL_INVALID_BUFFER_TYPE",
								"META_FAIL_INVALID_CONTEXT_MODE",
								"META_FAIL_NAME_TOO_LONG",
								"META_FAIL_NAME_BLOCK_FULL",
								"META_FAIL_TOOMANY_GROUP_LEVELS",
								"META_FAIL_TOOMANY_GROUPS",
								"META_FAIL_TOOMANY_VARIABLES",
								"META_FAIL_BUFFER_TOO_SHORT",
								"META_FAIL_BUFFER_NOT_ALLOC",
								"META_FAIL_BUFFER_ALREADY_ALLOC",
								"META_FAIL_DATA_TOO_LONG",
								"META_FAIL_DATA_NOT_IN_BUFFER",
								"META_FAIL_FILE_NOT_OPEN",
								"META_FAIL_FILE_ALREADY_OPEN",
								"META_FAIL_INVALID_TIME",
								"META_FAIL_INVALID_PACKET_NUM",
								"META_FAIL_INVALID_CONNECTION",
								"META_FAIL_TOOMANY_SCR_PIDS",
								"META_FAIL_INVALID_PID",
								"META_FAIL_TOOMANY_ASSIGNMENTS",
								"META_FAIL_INVALID_DESCRIPTOR",
								"META_FAIL_KEY_PERIOD_NO_PECM",
								"META_FAIL_TOOMANY_ECM_PIDS",
								"META_FAIL_INVALID_RASP_NOTIFY",
								"META_FAIL_MSB_BUFFER_TOO_SHORT",
								"META_FAIL_INVALID_MSB_DATA",
								"META_FAIL_TOOMANY_NOTIFY_REG",
								"META_FAIL_INVALID_NOTIFY_REG",
								"META_FAIL_OUT_OF_FILE_RANGE",
								"META_STATUS_FILES_NOT_CUT",
								"META_FAIL_FILE_NOT_FOUND",
								"META_FAIL_NOTHING_WRITTEN",
								"META_FAIL_TOOMANY_CANDIDATES",
								"META_FAIL_SOURCE_URL_NOT_FOUND",
								"META_FAIL_NO_PLAY_TYPE",
								"META_FAIL_INVALID_STRING",
								"META_FAIL_NSL_ERROR",
								"META_FAIL_INVALID_MODULE_ID",
								"META_FAIL_INVALID_KEY_PERIOD",
								"META_FAIL_MORE_DATA_NEEDED",
								"META_FAIL_INVALID_CONDITION",
								"META_FAIL_TOOMANY_BOOKMARKS",
								"META_FAIL_INVALID_VALUE"};

static const char   *metaExtRaspStatusStrings[] = {
								"META_STATUS_EXP_RASP_BASE",
								"META_MAX_RASP_HANDLES_EXCEEDED",	
								"META_INVALID_RASP_HANDLE",			
								"META_MAX_PIDS_EXCEEDED",		
								"META_INVALID_RASP_TYPE"};

#endif /* #ifndef META_NON_DEBUG */

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaUtlPrintfSetLevel	(META_MESSAGE_LEVEL		level)
{
#if !((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL))
	MetaMessageLevel = level;
#endif

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(level);

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlInit	(void)
{
	int							osStatus;
	META_OS_SEMAPHORE		   *pSemaphore;
	META_CONTEXT_OFF			contextOff;

	XDEBUG_DEFINE_FUNC(MetaUtlInit)

	XDEBUG_REGISTER(MDI, XTRUE, NORMAL_DEBUG, helloString, XDEBUG_UNIT_TEST_NONE);

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Initialize the array with invalid entries.
	 */
	for (contextOff = 0; contextOff < META_MAX_CONTEXTS; contextOff++)
	{
		MasterContextInfo[contextOff].masterConHandle	= META_NULL_HANDLE;
		MasterContextInfo[contextOff].contextModes		= META_NULL_MODE;
		MasterContextInfo[contextOff].playbackCounter	= 0;
		MasterContextInfo[contextOff].playConHandle		= META_NULL_HANDLE;
		MasterContextInfo[contextOff].actionType		= META_ACTION_TYPE_UNDEF;
		MasterContextInfo[contextOff].recordState		= META_RECORD_STATE_UNDEF;
		MasterContextInfo[contextOff].contentEncryptionType  = META_CONTENT_ENCRYPTION_TYPE_INVALID;

		PlayContextInfo[contextOff].playConHandle		= META_NULL_HANDLE;
		PlayContextInfo[contextOff].masterConHandle	    = META_NULL_HANDLE;
		PlayContextInfo[contextOff].playType			= META_PLAYBACK_INVALID;
	}
	lastMasterContextHandle = META_BASE_HANDLE - 1;
	lastPlayContextHandle	= META_PLAY_BASE_HANDLE - 1;

	/*
	  Create a semaphore for each Context, initially available.
	 */
	for (pSemaphore = &MasterContextSemaphores[0];
		 pSemaphore < &MasterContextSemaphores[META_MAX_CONTEXTS];
		 pSemaphore++)
	{
		XDEBUG_EXTBEFORE_0(0u, "MetaUtlInit: NDS_OS_CreateSemaphore of context semaphore");

		osStatus = NDS_OS_CreateSemaphore(pSemaphore, 1);
		if (osStatus != NDS_OS_STATUS_OK)
		{
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlInit: NDS_OS_CreateSemaphore returned status %d!",
						  osStatus);
#endif
			XDEBUG_EXTAFTER_1(0u, "MetaUtlInit: NDS_OS_CreateSemaphore of "
						"context semaphore returned status %d!",
						osStatus); 

			return(META_FAIL_RTOS);
		}

		XDEBUG_EXTAFTER_0(0u, "MetaUtlInit:  context semaphore was created succsesfully ");
	}

	/*
	  Create the Context Control Semaphore, initially unavailable.
	  It will be released (via a call to MetaUtlReleaseContextSem) following
	  initialization.
	 */
	XDEBUG_EXTBEFORE_0(0u, "MetaUtlInit: NDS_OS_CreateSemaphore of contextControlSem");

	osStatus = NDS_OS_CreateSemaphore(&contextControlSem, 0);
	if (osStatus != NDS_OS_STATUS_OK)
	{
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlInit: NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
#endif
		XDEBUG_EXTAFTER_1(0u, "MetaUtlInit: NDS_OS_CreateSemaphore of "
					"contextControlSem, returned status %d!",
					osStatus); 

		return(META_FAIL_RTOS);
	}

	XDEBUG_EXTAFTER_0(0u, "MetaUtlInit: contextControlSem was created succsesfully ");


	/*
	  Create the synchSem Semaphore, initially available.
	*/
	XDEBUG_EXTBEFORE_0(0u, "MetaUtlInit: NDS_OS_CreateSemaphore of synchSem");

	osStatus = NDS_OS_CreateSemaphore(&synchSem, 1);
	if (osStatus != NDS_OS_STATUS_OK)
	{
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlInit: NDS_OS_CreateSemaphore of synchSem, returned status %d!",
					  osStatus);
#endif
		XDEBUG_EXTAFTER_1(0u, "MetaUtlInit: NDS_OS_CreateSemaphore of "
					"synchSem, returned status %d!",
					osStatus);

		return(META_FAIL_RTOS);
	}

	XDEBUG_EXTAFTER_0(0u, "MetaUtlInit: synchSem was created succsesfully ");

	/*
	  Initialize the linked list of headers of allocated blocks.
	 */
	pMallocListHead = NULL;

	/*
	  Initalalize the invalid value variable
	 */
	XI64SetLong(&metaInvalidVal, 0x7fffffff, 0xffffffff);

	/*
	  All operations are allowed.
     */
	controlState = META_CONTROL_ACTIVE;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlSetControlState (META_CONTROL_STATE state)
{
	controlState = state;
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlGetControlState (META_CONTROL_STATE *pState)
{
	(*pState) = controlState;
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlCanOpenNewContext (XBOOL *pCanOpen)
{
	META_CONTROL_STATE		state;

	(*pCanOpen) = XTRUE;

	MetaUtlGetControlState (&state);
	if(state >= META_CONTROL_TERMINATING)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "Operation not allowed, terminating!");
		(*pCanOpen) = XFALSE;;
	}
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlCanTerminate	(XBOOL *pCanTerminate)
{
	META_CONTEXT_OFF			contextOff;

	(*pCanTerminate) = XTRUE;

	for(contextOff = 0; contextOff < META_MAX_CONTEXTS; contextOff++)
	{
		/* if the entry is valid, i.e. there is an active recording or playback,
		*/
		if (   (MasterContextInfo[contextOff].masterConHandle != META_NULL_HANDLE)
			|| (PlayContextInfo[contextOff].playConHandle != META_NULL_HANDLE))
		{
			(*pCanTerminate) = XFALSE;
			break;
		}
	}
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlAllocMasterContextHandle	(META_CONTEXT	*pMasterConHandle)
{
	META_CONTEXT			nextHandleLimit;
	META_CONTEXT_OFF		contextOff;

	/* start the recording flush timer first time we allocate a master context */
	if (isTimerRunning == XFALSE)
	{
		/* start here the flush timer.
		It has to be here since the timer envokes MetaSupFlushTimer, which sends a message
		to this task, thus we need to make sure that the task actually exists */
		if (MetaAlmStartFlushTimer() == META_SUCCESS)
		{
			isTimerRunning = XTRUE;
		}
	}

	/*
	  Look for an unused entry in MasterContextInfo, stopping if we find that
	  all are used.
	 */
	nextHandleLimit = lastMasterContextHandle + META_MAX_CONTEXTS;
	while ((++lastMasterContextHandle) <= nextHandleLimit)
	{
		contextOff = CONTEXT_HANDLES_OFFSET(lastMasterContextHandle);
		/*
		  The value at this entry is META_NULL_HANDLE so the entry is unused.
		  Put the new handle here, and also return it.
		 */
		if (MasterContextInfo[contextOff].masterConHandle == META_NULL_HANDLE)
		{
			MasterContextInfo[contextOff].masterConHandle = lastMasterContextHandle;
			*pMasterConHandle = lastMasterContextHandle;
			META_PRINT_1  (META_MESSAGE_DEBUG, "MetaUtlAllocMasterContextHandle: allocated context:%#x", lastMasterContextHandle);
			return(META_SUCCESS);
		}
	}

	/*
	  There are no unused entries, so return failure.
	 */
	META_PRINT_0  (META_MESSAGE_FATAL, "MetaUtlAllocMasterContextHandle: No context handle available to allocate!");
	return(META_FAIL_NO_AVAIL_CONTEXT);
}

/*===========================================================================*/
META_STATUS MetaUtlAllocPlayContextHandle	(META_CONTEXT		masterConHandle,
											 META_CONTEXT	   *pPlayConHandle,
											 META_PLAYBACK_TYPE playType)
{
	META_CONTEXT			nextHandleLimit;
	META_CONTEXT_OFF		contextOff;

	/*
	  Look for an unused entry in PlayContextInfo, stopping if we find that
	  all are used.
	 */
	nextHandleLimit = lastPlayContextHandle + META_MAX_CONTEXTS;
	while ((++lastPlayContextHandle) <= nextHandleLimit)
	{
		contextOff = CONTEXT_HANDLES_OFFSET(lastPlayContextHandle);
		/*
		  The value at this entry is META_NULL_HANDLE so the entry is unused.
		  Put the new handle here, and also return it.
		 */
		if (PlayContextInfo[contextOff].playConHandle == META_NULL_HANDLE)
		{
			PlayContextInfo[contextOff].playConHandle	 = lastPlayContextHandle;
			PlayContextInfo[contextOff].masterConHandle	 = masterConHandle;
			PlayContextInfo[contextOff].playType         = playType;
			*pPlayConHandle = lastPlayContextHandle;
			META_PRINT_1  (META_MESSAGE_DEBUG, "MetaUtlAllocPlayContextHandle: allocated context:%#x", lastPlayContextHandle);
			return(META_SUCCESS);
		}
	}

	/*
	  There are no unused entries, so return failure.
	 */
	META_PRINT_0  (META_MESSAGE_FATAL, "MetaUtlAllocPlayContextHandle: No context handle available to allocate!");
	return(META_FAIL_NO_AVAIL_CONTEXT);
}

/*===========================================================================*/
META_STATUS MetaUtlDeallocMasterContextHandle	(META_CONTEXT		masterConHandle)
{
	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Master Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}

	if(   MasterContextInfo[contextOff].contextModes	!= META_NULL_MODE
	   || MasterContextInfo[contextOff].playbackCounter != 0
	   || MasterContextInfo[contextOff].playConHandle	!= META_NULL_HANDLE
	   || MasterContextInfo[contextOff].actionType		!= META_ACTION_TYPE_UNDEF
	  )
	{
		META_PRINT_1(
			META_MESSAGE_FATAL,
			"MetaUtlDeallocMasterContextHandle(%#x): cannot be deallocated"
			" since it is still in use",
			masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  We found the Handle's entry, so invalidate it and return.
	 */
	MasterContextInfo[contextOff].contentEncryptionType = META_CONTENT_ENCRYPTION_TYPE_INVALID;
	MasterContextInfo[contextOff].masterConHandle	  = META_NULL_HANDLE;	

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlDeallocPlayContextHandle	(META_CONTEXT		playConHandle)
{
	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Play Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((status = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  We found the Handle's entry, so invalidate it and return.
	 */
	PlayContextInfo[contextOff].masterConHandle  = META_NULL_HANDLE;
	PlayContextInfo[contextOff].playConHandle	 = META_NULL_HANDLE;
	PlayContextInfo[contextOff].playType		 = META_PLAYBACK_INVALID;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlAcquireContextSem	(META_CONTEXT			masterConHandle)
{
	META_STATUS				metaStatus;
	int						osStatus;
	META_OS_SEMAPHORE		semaphore;
	META_CONTEXT_OFF		contextOff;

	if (masterConHandle == META_NULL_HANDLE)
	{
		semaphore = contextControlSem;
	}
	else
	{
		if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		semaphore = MasterContextSemaphores[contextOff];
	}

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_2  (
			META_MESSAGE_FATAL,
			"MetaUtlAcquireContextSem(%#x): NDS_OS_RequestSemaphore returned"
			" status %d!",
			masterConHandle,
			osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlReleaseContextSem	(META_CONTEXT			masterConHandle)
{
	META_STATUS				metaStatus;
	int						osStatus;
	META_OS_SEMAPHORE		semaphore;
	META_CONTEXT_OFF		contextOff;

	if (masterConHandle == META_NULL_HANDLE)
	{
		semaphore = contextControlSem;
	}
	else
	{
		if ((metaStatus = getContextOffsetForRealeseSem(masterConHandle, &contextOff)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		semaphore = MasterContextSemaphores[contextOff];
	}

	osStatus = NDS_OS_ReleaseSemaphore(semaphore);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_2  (
			META_MESSAGE_FATAL,
			"MetaUtlReleaseContextSem(%#x): NDS_OS_ReleaseSemaphore returned"
			" status %d!",
			masterConHandle,
			osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlAcquireSynchSem(void)
{
	META_STATUS				metaStatus;
	int						osStatus;

	metaStatus = META_SUCCESS;

	osStatus = NDS_OS_RequestSemaphore(synchSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL,
					  "MetaUtlAcquireSynchSem: "
					  "NDS_OS_RequestSemaphore returned status %d!",
					   osStatus);
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaUtlReleaseSynchSem(void)
{
	META_STATUS			metaStatus;
	int					osStatus;

	metaStatus = META_SUCCESS;

	osStatus = NDS_OS_ReleaseSemaphore(synchSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL,
					  "MetaUtlReleaseSynchSem: "
					  "NDS_OS_ReleaseSemaphore returned status %d!",
					   osStatus);
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextInfo	(META_CONTEXT			masterConHandle,
										 XBOOL					shouldAcquire,
										 MASTER_CONTEXT_INFO    *pMasterConInfo)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	if(shouldAcquire == XTRUE)
	{
		if((metaStatus = MetaUtlAcquireContextSem(masterConHandle)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		if(shouldAcquire == XTRUE)
		{
			MetaUtlReleaseContextSem(masterConHandle);
		}
		return(metaStatus);
	}

	/*
	  The entry is as it should be, so return the Info.
	 */
	*pMasterConInfo = MasterContextInfo[contextOff];

	if(shouldAcquire == XTRUE)
	{
		if((metaStatus = MetaUtlReleaseContextSem(masterConHandle)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlGetPlayContextInfo	(META_CONTEXT			playConHandle,
										 PLAY_CONTEXT_INFO	   *pPlayConInfo)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  The entry is as it should be, so return the Info
	 */
	*pPlayConInfo = PlayContextInfo[contextOff];
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlRecordPlayAttach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode,
									 META_CONTEXT			playConHandle,
									 META_ACTION_TYPE		actionType)
{
	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;

	if(!(contextMode & (META_RECORD_MODE|META_PLAY_MODE)))
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlRecordPlayAttach: invalid Mode %u!",
					  contextMode);
		return(META_FAIL_INVALID_CONTEXT_MODE);
	}

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Updating the mode and play counter
	 */
	if(contextMode & META_RECORD_MODE)
	{
		if (MasterContextInfo[contextOff].contextModes & META_RECORD_MODE)
		{
			META_PRINT_1  (
				META_MESSAGE_FATAL,
				"MetaUtlecordPlayAttach: the Context %#x! is already opened"
				" for recording",
				masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else
		{
			MasterContextInfo[contextOff].contextModes |= META_RECORD_MODE;
			MasterContextInfo[contextOff].playConHandle = playConHandle;
			MasterContextInfo[contextOff].actionType |= actionType;
		}
	}

	if(contextMode & META_PLAY_MODE)
	{
		MasterContextInfo[contextOff].contextModes |= META_PLAY_MODE;
		MasterContextInfo[contextOff].playbackCounter++;
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlRecordPlayDetach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode)
{
	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;

	if(!(contextMode & (META_RECORD_MODE|META_PLAY_MODE)))
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlRecordPlayDetach: invalid Mode %u!",
					  contextMode);
		return(META_FAIL_INVALID_CONTEXT_MODE);
	}

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Updating the mode and play counter. If is META_RECORD_MODE, then this is either regular
	  recording or PDL.  In case of regular recording, we remove META_ACTION_TYPE_RECORD and
	  if it is PDL we remove META_ACTION_TYPE_PDL.
	 */
	if(contextMode & META_RECORD_MODE)
	{
		if (!(MasterContextInfo[contextOff].contextModes & META_RECORD_MODE))
		{
			META_PRINT_1  (
				META_MESSAGE_FATAL,
				"MetaUtlRecordPlayDetach: the Context %#x! is not opened for"
				" recording",
				masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else if(     (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_RECORD)
			      && (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_PDL))
		{
			META_PRINT_1 (META_MESSAGE_FATAL,
						  "MetaUtlRecordPlayDetach: the action type for "
						  "Context %#x is set for both PDL and Record",
						  masterConHandle);
			return(META_FAILURE);
		}
		else
		{
			if (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_RECORD)
			{
				MasterContextInfo[contextOff].actionType &= ~META_ACTION_TYPE_RECORD;
			}
			else if (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_PDL)
			{
				MasterContextInfo[contextOff].actionType &= ~META_ACTION_TYPE_PDL;
			}
			else if (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_BDL)
			{
				MasterContextInfo[contextOff].actionType &= ~META_ACTION_TYPE_BDL;
			}
			else if (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_TRANCODING)
			{
				MasterContextInfo[contextOff].actionType &= ~META_ACTION_TYPE_TRANCODING;
			}
			else
			{
				META_PRINT_2 (META_MESSAGE_ERROR,
							  "MetaUtlRecordPlayDetach: unexpected action type %d"
							  "for Context %#x!",
							  MasterContextInfo[contextOff].actionType,
							  masterConHandle);
				return(META_FAILURE);
			}

			MasterContextInfo[contextOff].contextModes &= ~META_RECORD_MODE;
			MasterContextInfo[contextOff].playConHandle = META_NULL_HANDLE;
		}
	}

	if(contextMode & META_PLAY_MODE)
	{
		if (   !(MasterContextInfo[contextOff].contextModes & META_PLAY_MODE)
			|| MasterContextInfo[contextOff].playbackCounter == 0)
		{
			META_PRINT_1  (
				META_MESSAGE_FATAL,
				"MetaUtlRecordPlayDetach: the Context %#x! is not opened for"
				" playback",
				masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else
		{
			MasterContextInfo[contextOff].playbackCounter--;
			if(MasterContextInfo[contextOff].playbackCounter == 0)
			{
				MasterContextInfo[contextOff].contextModes &= ~META_PLAY_MODE;
			}
		}
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlSetRecordState   	(META_CONTEXT			masterConHandle,
										 META_RECORD_STATE	    recordState)
{
    META_STATUS			status;
	XBOOL				acquiredSem;
	META_CONTEXT_OFF	contextOff;

	acquiredSem = XFALSE;

	META_PRINT_2  (
		moduleDebug, 
		"MetaUtlSetRecordState: Setting record state to %u for context %#x",
        recordState,
		masterConHandle);
	status = MetaUtlAcquireContextSem(masterConHandle);

	if (status == META_SUCCESS)
	{
	   acquiredSem = XTRUE;
	   status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	}

	if (status == META_SUCCESS)
	{
		MasterContextInfo[contextOff].recordState = recordState;
	}
	
	if (acquiredSem == XTRUE)
	{
		status = MetaUtlReleaseContextSem(masterConHandle);
	}

    return (status);
}

/*===========================================================================*/
META_STATUS MetaUtlGetNextPlayContext	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_OFF	   *pOffset,
										 META_CONTEXT		   *pPlayConHandle)
{
	for(; (*pOffset) < META_MAX_CONTEXTS; (*pOffset)++)
	{
		if(PlayContextInfo[*pOffset].masterConHandle == masterConHandle)
		{
			*pPlayConHandle = PlayContextInfo[*pOffset].playConHandle;
			return(META_SUCCESS);
		}
	}

	return(META_FAIL_NO_AVAIL_CONTEXT);
}

/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextOffset	(META_CONTEXT			masterConHandle,
											 META_CONTEXT_OFF	   *pContextOff)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	metaStatus = META_SUCCESS;
	if (META_IS_MASTER_HANDLE(masterConHandle))
	{
		/*
		  Check that the entry at this Handle's Offset contains the Handle.
		  If it doesn't, return failure.
		 */
		contextOff = CONTEXT_HANDLES_OFFSET(masterConHandle);
		if (MasterContextInfo[contextOff].masterConHandle != masterConHandle)
		{
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}

		/*
		  The entry is as it should be, so return the Offset.
		 */
		*pContextOff = contextOff;
	}
	else
	{
		metaStatus = META_FAIL_INVALID_CONTEXT;
	}

	if (metaStatus == META_FAIL_INVALID_CONTEXT)
	{
		META_PRINT_1  (
			META_MESSAGE_FATAL,
			"MetaUtlGetMasterContextOffset: Invalid context handle %#x!",
			masterConHandle);
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaUtlGetPlayContextOffset	(META_CONTEXT			playConHandle,
										 META_CONTEXT_OFF	   *pContextOff)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;
	
	metaStatus = META_SUCCESS;
	if (META_IS_PLAY_HANDLE(playConHandle))
	{
		/*
		  Check that the entry at this Handle's Offset contains the Handle.
		  If it doesn't, return failure.
		 */
		contextOff = CONTEXT_HANDLES_OFFSET(playConHandle);
		if (PlayContextInfo[contextOff].playConHandle != playConHandle)
		{
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}

		/*
		  The entry is as it should be, so return the Offset.
		 */
		*pContextOff = contextOff;
	}
	else
	{
		metaStatus = META_FAIL_INVALID_CONTEXT;
	}

	if (metaStatus == META_FAIL_INVALID_CONTEXT)
	{
		META_PRINT_1  (
				META_MESSAGE_FATAL,
				"MetaUtlGetPlayContextOffset: Invalid context handle %#x!",
				playConHandle);
	}
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaUtlStructToMsbHead	(const STRUCT_FIELD_DESC	   *pFieldDescs,
									 XUCHAR						   *pHeadBuffer,
									 unsigned int					bufferLength,
									 unsigned int				   *pHeadLength,
									 unsigned int				   *pMsbLength)
{

	*pHeadLength	= 0;
	*pMsbLength		= 0;

	while (pFieldDescs->fieldHandle != META_NULL_HANDLE)
	{
		/*
		  Check that there's enough room to store the field handle and length,
		  and then store them.
		 */
		*pHeadLength += 2;
		if (*pHeadLength > bufferLength)
		{
			META_PRINT_0  (META_MESSAGE_FATAL, "MetaUtlStructToMsbHead: Buffer too short!");
			return(META_FAIL_MSB_BUFFER_TOO_SHORT);
		}
		*(pHeadBuffer++) = pFieldDescs->fieldHandle;
		*(pHeadBuffer++) = pFieldDescs->fieldLength;
		/*
		  Update the MSB length and advance to the next Descriptor.
		 */
		*pMsbLength += pFieldDescs->fieldLength;
		pFieldDescs++;
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlStructToMsb	(const void					   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs,
								 XUCHAR						   *pMsbBuffer,
								 unsigned int					bufferLength)
{
	META_STATUS					status;
	XUCHAR					   *pFieldValue;
	int							fieldType;
	unsigned int				fieldLength;

	while (pFieldDescs->fieldHandle != META_NULL_HANDLE)
	{
		pFieldValue = (XUCHAR *) pStruct + pFieldDescs->fieldOffset;
		/*
		  If the field is a variable-length byte string, the first byte	contains
		  length of the remainder of the string.
		 */
		fieldType = pFieldDescs->fieldHandle & STRUCT_FIELD_TYPE_MASK;
		if (fieldType == STRUCT_FIELD_TYPE_VAR)
		{
			fieldLength = *pFieldValue + 1;
		}
		/*
		  If the field is an integer, use the length in the descriptor.
		 */
		else
		{
			fieldLength = pFieldDescs->fieldLength;
		}
		/*
		  Check that there's enough room to store the field.
		 */
		if (bufferLength < fieldLength)
		{
			META_PRINT_0  (META_MESSAGE_FATAL, "MetaUtlStructToMsb: Buffer too short!");
			return(META_FAIL_MSB_BUFFER_TOO_SHORT);
		}
		/*
		  If the field is a variable-length byte string, just copy it.
		 */
		if (fieldType == STRUCT_FIELD_TYPE_VAR)
		{
			memcpy(pMsbBuffer, pFieldValue, fieldLength);
		}
		/*
		  If the field is an integer, convert it to MSB format.
		 */
		else
		{
			if ((status = MetaUtlIntToMsb(pFieldValue, pMsbBuffer, fieldLength)) != META_SUCCESS)
			{
				return(status);
			}
		}
		/*
		  Update the pointers, and advance to the next field.
		 */
		bufferLength	-= fieldLength;
		pMsbBuffer		+= fieldLength;
		pFieldDescs++;
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlMsbToStruct	(const XUCHAR				   *pMsbBuffer,
								 const XUCHAR				   *pHeadBuffer,
								 unsigned int					headLength,
								 void						   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs)
{
	META_STATUS					status;
	const STRUCT_FIELD_DESC	   *pField;
	XUCHAR					   *pFieldValue;
	int							fieldType;
	unsigned int				fieldHandle;
	unsigned int				fieldLength;

	/*
	  If there's no MSB header, that's an error!
	 */
	if (headLength == 0)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlMsbToStruct: Header length %u!",
					  headLength);
		return(META_FAIL_INVALID_MSB_DATA);
	}

	while (headLength >= 2)
	{
		/*
		  Retrieve the field handle, length, and type, from the MSB Header.
		 */
		fieldHandle = *(pHeadBuffer++);
		fieldLength = *(pHeadBuffer++);
		fieldType	= fieldHandle & STRUCT_FIELD_TYPE_MASK;
		headLength -= 2;
		/*
		  If the field is a variable-length byte string, the first byte	contains
		  actual length of the remainder of the string.
		 */
		if (fieldType == STRUCT_FIELD_TYPE_VAR)
		{
			fieldLength = *pMsbBuffer + 1;
		}
		/*
		  Try to find the Descriptor for this field.
		 */
		for (pField = pFieldDescs;;
			 pField++)
		{
			/*
			  If we reached the end of the Descriptors without finding one for
			  this field, see if we can ignore it.  If not, abort.
			 */
			if (pField->fieldHandle == META_NULL_HANDLE)
			{
				switch(fieldType)
				{
				/*
				  If the field is Variable Length String or Optional, it may be
				  ignored.
				 */
				case STRUCT_FIELD_TYPE_VAR:
				case STRUCT_FIELD_TYPE_OPT:
					break;
				/*
				  If the field is Optional If Zero, it may be ignored if all the
				  bytes are 0 or if this is a place holder.  Otherwise, fall through.
				 */
				case STRUCT_FIELD_TYPE_OPT0:
					if (fieldIsZero(pMsbBuffer, fieldLength))
					{
						break;
					}

					/*
					  If this field is a place holder ignore. This is because of HR20
					  code where FIELD_CONTEXT_TRANSPORT_TYPE and
					  FIELD_CONTEXT_VIDEO_ENCODING_TYPE were defined.
					 */
					if (   (fieldHandle == STRUCT_FIELD_OPT0_PLACE_HOLDER1)
						|| (fieldHandle == STRUCT_FIELD_OPT0_PLACE_HOLDER2))
					{
						break;
					}
				/*
				  We can't ignore this unrecognized field, so return an error.
				 */
				default:
					META_PRINT_2  (META_MESSAGE_FATAL, "MetaUtlMsbToStruct: Unrecognized field 0x%02x, length %u!",
								  fieldHandle,
								  fieldLength);
					return(META_FAIL_INVALID_MSB_DATA);
				}
				META_PRINT_2  (fullModuleDebug, "MetaUtlMsbToStruct: Ignoring unrecognized field 0x%02x, length %u.",
							  fieldHandle,
							  fieldLength);
				break;
			}
			/*
			  We found a Descriptor for this field, so try to copy it to the
			  structure.
			 */
			else if (pField->fieldHandle == fieldHandle)
			{
				pFieldValue = (XUCHAR *) pStruct + pField->fieldOffset;
				switch(fieldType)
				{
				/*
				  If the field is a variable-length byte string and it isn't too
				  long to copy into the structure, do so.  If it is too long,
				  treat it as an Optional field and ignore it.
				 */
				case STRUCT_FIELD_TYPE_VAR:
					if (fieldLength <= pField->fieldLength)
					{
						memcpy(pFieldValue, pMsbBuffer, fieldLength);
					}
					else
					{
						META_PRINT_3  (fullModuleDebug, "MetaUtlMsbToStruct: Ignoring recognized field 0x%02x length %u > %u.",
									  fieldHandle,
									  fieldLength,
									  pField->fieldLength);
					}
					break;
				/*
				  If the field is an Optional integer and it's too long to copy
				  into the structure, ignore it.  Otherwise, convert it.
				 */
				case STRUCT_FIELD_TYPE_OPT:
					if ((fieldLength > pField->fieldLength) &&
						!fieldIsZero(pMsbBuffer, (fieldLength - pField->fieldLength)))
					{
						META_PRINT_3  (fullModuleDebug, "MetaUtlMsbToStruct: Ignoring recognized field 0x%02x, length %u > %u.",
									  fieldHandle,
									  fieldLength,
									  pField->fieldLength);
						break;
					}
				/*
				  This field must be an integer.  Convert and copy it into the
				  structure, returning  error if this fails.
				 */
				default:
					if ((status = MetaUtlMsbToInt(pMsbBuffer, fieldLength, pFieldValue, pField->fieldLength)) != META_SUCCESS)
					{
						return(status);
					}
				}
				break;
			}
		}
		/*
		  This field has been processed successfully, one way or another, so
		  move on to the next one.
		 */
		pMsbBuffer += fieldLength;
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlMsbHeadToMsbLen  (XUCHAR				   *pMsbHead,
									 unsigned int			msbHeadSize,
									 unsigned int		   *pMsbLength)
{
	XUCHAR				   *pFieldLength;
	XUCHAR				   *pMsbHeadEnd;
	unsigned int			length;

	length = 0;
	pFieldLength = pMsbHead + 1;
	pMsbHeadEnd = pMsbHead + msbHeadSize;

	while (pFieldLength <= pMsbHeadEnd)
	{
		length += *pFieldLength;
		pFieldLength += 2;
	}

	*pMsbLength = length;
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlIntToMsb	(const void				   *pInt,
							 XUCHAR					   *pMsbBuffer,
							 unsigned int				length)
{
	META_STATUS				status;
	XLONG					intHigh;
	XULONG					intValue;

	/*
	  First convert the integer to a known fixed length.
	 */
	switch (length)
	{
	case sizeof(XUCHAR):
		intValue = (XULONG) *((XUCHAR *) pInt);
		break;
	case sizeof(XUSHORT):
		intValue = (XULONG) *((XUSHORT *) pInt);
		break;
#ifdef ENABLE_LP64_SUPPORT
         case sizeof(int):
                   intValue = (XULONG) *((int *) pInt);
                   break;
#else   
	case sizeof(XULONG):
		intValue = *((XULONG *) pInt);
		break;
#endif        
	case sizeof(XI64):
		/*
		  For XI64, recursively call this function to convert the most
		  significant part, and then continue below to convert the least
		  significant.
		 */
		XI64GetLong((XI64 *) pInt, &intHigh, &intValue);
#ifdef ENABLE_LP64_SUPPORT
                if ((status = MetaUtlIntToMsb(&intHigh, pMsbBuffer, sizeof(int))) != META_SUCCESS)
#else
		if ((status = MetaUtlIntToMsb(&intHigh, pMsbBuffer, sizeof(intHigh))) != META_SUCCESS)
#endif            
		{
			return(status);
		}
#ifdef ENABLE_LP64_SUPPORT        
                pMsbBuffer  += sizeof(int);
                length      -= sizeof(int);
#else
		pMsbBuffer	+= sizeof(intHigh);
		length		-= sizeof(intHigh);
#endif        
		break;
	default:
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlIntToMsb: invalid integer length %u!",
					  length);
		return(META_FAILURE);
	}

	/*
	  Now copy the integer into the string, starting from the *least* signficant
	  byte and from the *end* of the string.
	 */
	pMsbBuffer += length;
	while (length-- > 0)
	{
		*(--pMsbBuffer)	= (XUCHAR) (intValue & 0xFF);
		intValue	= intValue >> 8;
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlMsbToInt	(const XUCHAR			   *pMsbBuffer,
							 unsigned int				msbLength,
							 void					   *pInt,
							 unsigned int				intLength)
{
	META_STATUS				status;
	XLONG					intHigh;
	XULONG					intValue;

	/*
	  If the MSB string is longer than the integer, it can be converted only if
	  the excess bytes are all 0.
	 */
	if (msbLength > intLength)
	{
		if (!fieldIsZero(pMsbBuffer, (msbLength - intLength)))
		{
			META_PRINT_2  (META_MESSAGE_FATAL, "MetaUtlMsbToInt: Can't fit %u-byte MSB data into %u-byte integer!",
						  msbLength,
						  intLength);
			return(META_FAIL_MSB_BUFFER_TOO_SHORT);
		}
		pMsbBuffer	+= msbLength - intLength;
		msbLength	 = intLength;
	}

	/*
	  For XI64, recursively call this function to convert the most
	  significant part, and then continue below to convert the least
	  significant.
	 */
	if (msbLength > sizeof(intValue))
	{
		if ((status = MetaUtlMsbToInt(pMsbBuffer, (msbLength - sizeof(intValue)), &intHigh, sizeof(intHigh))) != META_SUCCESS)
		{
			return(status);
		}
		pMsbBuffer	+= msbLength - sizeof(intValue);
		msbLength	 = sizeof(intValue);
	}
	else
	{
		intHigh = 0;
	}

	/*
	  Copy the string to an integer, starting from the *most* signficant byte
	  and from the *start* of the string.
	 */
	intValue = 0;
	while (msbLength-- > 0)
	{
		intValue = (intValue << 8) + (XULONG) *(pMsbBuffer++);
	}

	/*
	  Now convert the integer to the specified length.
	 */
	switch (intLength)
	{
	case sizeof(XUCHAR):
		*((XUCHAR *) pInt)	= (XUCHAR) intValue;
		break;
	case sizeof(XUSHORT):
		*((XUSHORT *) pInt)	= (XUSHORT) intValue;
		break;
#ifdef ENABLE_LP64_SUPPORT   
        case sizeof(int):
                *((int *) pInt)	= intValue;
                 break;
#else
	case sizeof(XULONG):
		*((XULONG *) pInt)	= intValue;
		break;
#endif        
	case sizeof(XI64):
		XI64SetLong((XI64 *) pInt, intHigh, intValue);
		break;
	default:
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlMsbToInt: invalid integer length %u!",
					  intLength);
		return(META_FAIL_INVALID_MSB_DATA);
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlGetFieldOffset	(const XUCHAR				   *pHeadBuffer,
									 unsigned int					headLength,
									 XUCHAR							reqFieldHandle,
									 unsigned int				   *pOffset)
{
	unsigned int				fieldHandle;
	unsigned int				fieldLength;
	unsigned int				accumLength;

	accumLength = 0;

	while (headLength >= 2)
	{
		/*
		  Retrieve the field handle and length from the MSB Header.
		 */
		fieldHandle = *(pHeadBuffer++);
		fieldLength = *(pHeadBuffer++);
		headLength -= 2;

		if (fieldHandle == reqFieldHandle)
		{
			*pOffset = accumLength;
			return(META_SUCCESS);
		}
		accumLength += fieldLength;
	}

	return(META_FAIL_INVALID_DESCRIPTOR);
}

/*===========================================================================*/
char *MetaUtlXi64ToHex	(XI64						int64,
						 META_HEX64					hex64)
{
	XLONG						high32;
	XULONG						low32;

	/*
	  Don't do any calculation in non-debug version since it won't be printed
	  anyhow. This is done in order to improve performance (the call to sprintf
	  is not performed in such a case).
	  We put a terminator ('\0') in this case just to make sure that no harm
	  will done because of not calling sprintf.
	 */
#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)
	#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_NONE)
		hex64[0] = '\0';
		return(hex64);
	#endif
#else  /* applied when XDEBUG is not used */
	/*
	  In non-debug version the message level is META_MESSAGE_REQUIRED
	  or META_MESSAGE_NONE.
	 */
	if (MetaMessageLevel >= META_MESSAGE_REQUIRED)
	{
		hex64[0] = '\0';
		return(hex64);
	}
#endif

	XI64GetLong(&int64, &high32, &low32);
	sprintf(hex64, hex64Format, high32, low32);

	/*
	  If there are leading 0s, point to the last one.
	 */
	if (*hex64 == '0')
	{
		while (*(++hex64) == '0') ;
		--hex64;
	}

	return(hex64);
}

/*===========================================================================*/
XULONG MetaUtlMsecSinceLast	(XULONG					   *pLastCallTime)
{
	XULONG						lastCallTime;

	lastCallTime	= *pLastCallTime;
	*pLastCallTime	= (XULONG) NDS_OS_Get_Time_In_Ticks();

	return(((*pLastCallTime - lastCallTime) * 1000) / NDS_OS_Time_Tick_Per_Sec());
}

/*===========================================================================*/
META_STATUS MetaMemAlloc	(XULONG					minAlloc,
							 void				  **ppBuffer)
{
	META_STATUS					status;
	MALLOC_LIST_HEAD		   *pMallocHeader;
	MALLOC_LIST_HEAD		   *pPrevMallocHeader;
	MALLOC_HEAD				   *pMallocBuffer;

	META_PRINT_2  (moduleDebug, "MetaMemAlloc(minAlloc=%d, **pBuffer=%#x) starts.", minAlloc, ppBuffer);

	/*
	  Find the list header, if it already exists, for blocks of this size.
	 */
	pMallocHeader		= pMallocListHead;
	pPrevMallocHeader	= NULL;

	while ((pMallocHeader != NULL) &&
		   (pMallocHeader->blockSize < minAlloc))
	{
		pPrevMallocHeader	= pMallocHeader;
		pMallocHeader		= pMallocHeader->pNextHead;
	}

	/*
	  If no list header for this size was found, allocate one and insert it into
	  the list.
	 */
	if ((pMallocHeader == NULL) ||
		(pMallocHeader->blockSize > minAlloc))
	{
		if ((status = MetaMwMemAlloc(sizeof(*pMallocHeader), (void **) &pMallocHeader)) != META_SUCCESS)
		{
			MetaUtlStat(1);
			return(status);
		}
		pMallocHeader->blockSize		= minAlloc;
		pMallocHeader->numberAllocated	= 0;
		pMallocHeader->pFreeHead		= NULL;
		if (pPrevMallocHeader == NULL)
		{
			pMallocHeader->pNextHead	= pMallocListHead;
			pMallocListHead				= pMallocHeader;
		}
		else
		{
			pMallocHeader->pNextHead		= pPrevMallocHeader->pNextHead;
			pPrevMallocHeader->pNextHead	= pMallocHeader;
		}
		META_PRINT_2  (moduleDebug, "MetaMemAlloc: allocated header for 0x%04x at 0x%08x.",
					  minAlloc,
					  (XULONG) pMallocHeader);
	}

	if (pMallocHeader->pFreeHead == NULL)
	{
		/*
		  There are no free blocks of this size, so get a new one, allowing
		  space for the header.
		 */
		if ((status = MetaMwMemAlloc((pMallocHeader->blockSize + sizeof(*pMallocBuffer)), (void **)(&pMallocBuffer))) != META_SUCCESS)
		{
			MetaUtlStat(1);
			return(status);
		}
		pMallocHeader->numberAllocated++;
		META_PRINT_2  (moduleDebug, "MetaMemAlloc: allocated block for 0x%04x at 0x%08x.",
					  pMallocHeader->blockSize,
					  (XULONG) pMallocBuffer);
	}
	else
	{
		/*
		  There is a free block, so remove it from the list.
		 */
		pMallocBuffer				= pMallocHeader->pFreeHead;
		pMallocHeader->pFreeHead	= pMallocBuffer->next;
		META_PRINT_2  (fullModuleDebug, "MetaMemAlloc: found free block for 0x%04x at 0x%08x.",
					  pMallocHeader->blockSize,
					  (XULONG) pMallocBuffer);
	}

	/*
	  Store the block size, for use by MetaMemFree later.
	 */
	pMallocBuffer->blockSize = pMallocHeader->blockSize;

	/*
	  Return a pointer to the block, immediately following the header.
	 */
	*ppBuffer = ++pMallocBuffer;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaMemFree		(void				  **ppBuffer)
{
	MALLOC_LIST_HEAD	   *pMallocHeader;
	MALLOC_HEAD			   *pMallocBuffer;

	/*
	  Get a pointer to the block header.
	 */
	if (*ppBuffer == NULL)
	{
		return(META_FAILURE);
	}
	pMallocBuffer = (MALLOC_HEAD *) *ppBuffer;
	pMallocBuffer--;

	/*
	  Find the list header for blocks of this size.
	 */
	pMallocHeader = pMallocListHead;
	while ((pMallocHeader != NULL) &&
		   (pMallocHeader->blockSize < pMallocBuffer->blockSize))
	{
		pMallocHeader = pMallocHeader->pNextHead;
	}

	/*
	  If no list header for this size was found, that's an error.
	 */
	if ((pMallocHeader == NULL) ||
		(pMallocHeader->blockSize > pMallocBuffer->blockSize))
	{
		return(META_FAILURE);
	}

	META_PRINT_2  (fullModuleDebug, "MetaMemFree: Freeing block for 0x%04x at 0x%08x.",
				  pMallocHeader->blockSize,
				  (XULONG) pMallocBuffer);

	/*
	  Add the block to the free list.
	 */
	pMallocBuffer->next			= pMallocHeader->pFreeHead;
	pMallocHeader->pFreeHead	= pMallocBuffer;

	*ppBuffer = NULL;

	return(META_SUCCESS);
}

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaUtlPrintf	(META_MESSAGE_LEVEL		messageLevel,
							 const char			   *formatString, ...)
{
#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)
	META_STATUS		status;
	va_list			args;
	X10				parm_ptrs;
	int				numOfArgs;
	int				i;
#else /* applied when XDEBUG is not used */
	char					printBuffer[200];
	va_list					list;
	const char			   *introString;
#ifdef HR20
	int						sysLogLevel;
#endif
#endif /* applied when XDEBUG is not used */

#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)

		status = META_SUCCESS;

	/* Debug level is XDEBUG_LEVEL_TRACE2 or greater, all MDI debug is printed */
	#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)

		if (messageLevel >= META_MESSAGE_ALL)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}

#ifdef PRINT_TRACE2
			/*	
				We don't want the printing of TRACE2 to come out. This causes 
				some platforms to hang or work very slowly.
				Since working with XDEBUG ng, in order to get 
				XDEBUG_LEVEL_API_ENABLE	and XDEBUG_LEVEL_EAPI_ENABLE 
				we had to change the MDI makefile to 
				XDEBUG_LAB_COMPILE_LEVEL which equals TRACE2.
			*/
			if (messageLevel == META_MESSAGE_ALL)
			{
				status = printTrace2(numOfArgs, formatString, parm_ptrs);
			}
			else 
#endif
			if (   messageLevel == META_MESSAGE_DEBUG
				|| messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_WARN)
			{
				status = printWarn1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_TRACE1, all MDI debug except META_MESSAGE_ALL
	  is printed 
	*/
	#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE1)

		if (messageLevel >= META_MESSAGE_DEBUG)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}

			if (   messageLevel == META_MESSAGE_DEBUG
				|| messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_WARN)
			{
				status = printWarn1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_WARN1/XDEBUG_LEVEL_WARN2, only META_MESSAGE_REQUIRED,
	  META_MESSAGE_FATAL, META_MESSAGE_ERR and META_MESSAGE_WARN are printed 
	*/
	#if (   XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_WARN1 \
		 && XDEBUG_CONFIG_COMPILE_LEVEL < XDEBUG_LEVEL_TRACE1)

		if (messageLevel >= META_MESSAGE_WARN)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}	

			if (messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_WARN)
			{
				status = printWarn1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_ERR2, only META_MESSAGE_REQUIRED,
	  META_MESSAGE_ERR, META_MESSAGE_FATAL are printed
	*/
	#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR2)

		if (messageLevel >= META_MESSAGE_ERROR)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}	

			if (messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_ERR1, only META_MESSAGE_REQUIRED,
	  and META_MESSAGE_FATAL are printed
	*/
	#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR1)

		if (messageLevel >= META_MESSAGE_FATAL)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}

			if (messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

		return(status);

#else  /* applied when XDEBUG is not used */

	/*
	  Don't print this message if messages at this level aren't being printed.
	 */
	if (	(messageLevel < MetaMessageLevel)
		|| (messageLevel==META_MESSAGE_NONE)	 )
	{
		return(META_SUCCESS);
	}

	/*
	  Select the appropriate introductory string.
	 */
	if (messageLevel < META_MESSAGE_NONE)
	{
		introString = introStrings[messageLevel];
	}
	else
	{
		introString = introStrings[0];
	}

	strcpy(printBuffer, introString);
	va_start(list, formatString);
	if (vsprintf((printBuffer + strlen(introString)), formatString, list) < 0)
	{
		return(META_FAILURE);
	}

#ifdef HR20
	if (MetaTvCoreGetSysLogLevel(messageLevel, &sysLogLevel) != META_SUCCESS)
	{
		return(META_FAILURE);
	}

	return(MetaMwSysLog(sysLogLevel, printBuffer));
#else
	return(MetaMwPrint(printBuffer));
#endif

#endif /* applied when XDEBUG is not used */
}

/*===========================================================================*/
META_STATUS MetaUtlPrintToSerialAndDisk	(META_MESSAGE_LEVEL		messageLevel,
										 const char			   *formatString, ...)
{

#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)
	META_STATUS		status;
	va_list			args;
	X10				parm_ptrs;
	int				numOfArgs;
	int				i;
#else /* applied when XDEBUG is not used */
	char					printBuffer[200];
	va_list					list;
	const char			   *introString;
#ifdef HR20
	int						sysLogLevel;
#endif
#endif /* applied when XDEBUG is not used */

#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)

		status = META_SUCCESS;

	/* Debug level is XDEBUG_LEVEL_TRACE2 or greater, all MDI debug is printed */
	#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)

		if (messageLevel >= META_MESSAGE_ALL)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}

			if (messageLevel == META_MESSAGE_ALL)
			{
				status = printTrace2SD(numOfArgs, formatString, parm_ptrs);
			}
			else if (   messageLevel == META_MESSAGE_DEBUG
					 || messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1SD(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_WARN)
			{
				status = printWarn1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_TRACE1, all MDI debug except META_MESSAGE_ALL
	  is printed 
	*/
	#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE1)

		if (messageLevel >= META_MESSAGE_DEBUG)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}

			if (   messageLevel == META_MESSAGE_DEBUG
				|| messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1SD(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_WARN)
			{
				status = printWarn1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}
		
			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_WARN1/XDEBUG_LEVEL_WARN2, only META_MESSAGE_REQUIRED,
	  META_MESSAGE_FATAL, META_MESSAGE_ERR and META_MESSAGE_WARN are printed 
	*/
	#if (   XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_WARN1 \
		 && XDEBUG_CONFIG_COMPILE_LEVEL < XDEBUG_LEVEL_TRACE1)

		if (messageLevel >= META_MESSAGE_WARN)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}	

			if (messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1SD(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_WARN)
			{
				status = printWarn1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_ERR2, only META_MESSAGE_REQUIRED,
	  META_MESSAGE_ERR, META_MESSAGE_FATAL are printed
	*/
	#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR2)

		if (messageLevel >= META_MESSAGE_ERROR)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}	

			if (messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1SD(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_ERROR)
			{
				status = printErr2(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}

			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

	/* 
	  Debug level is XDEBUG_LEVEL_ERR1, only META_MESSAGE_REQUIRED,
	  and META_MESSAGE_FATAL are printed
	*/
	#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR1)

		if (messageLevel >= META_MESSAGE_FATAL)
		{
			getNumOfArgs(formatString, &numOfArgs);
			va_start(args, formatString);

			for (i = 0; i < numOfArgs; i++)
			{
				parm_ptrs[i] = va_arg(args, char *);
			}

			if (messageLevel == META_MESSAGE_REQUIRED)
			{
				status = printTrace1SD(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_FATAL)
			{
				status = printErr1(numOfArgs, formatString, parm_ptrs);
			}
			else if (messageLevel == META_MESSAGE_NONE)
			{
				status = META_SUCCESS;
			}
		
			va_end(args);
		}
		else
		{
			status = META_SUCCESS;
		}
	#endif

		return(status);

#else  /* applied when XDEBUG is not used */

	/*
	  Don't print this message if messages at this level aren't being printed.
	 */
	if (	(messageLevel < MetaMessageLevel)
		|| (messageLevel==META_MESSAGE_NONE)	 )
	{
		return(META_SUCCESS);
	}

	/*
	  Select the appropriate introductory string.
	 */
	if (messageLevel < META_MESSAGE_NONE)
	{
		introString = introStrings[messageLevel];
	}
	else
	{
		introString = introStrings[0];
	}

	strcpy(printBuffer, introString);
	va_start(list, formatString);
	if (vsprintf((printBuffer + strlen(introString)), formatString, list) < 0)
	{
		return(META_FAILURE);
	}

#ifdef HR20
	if (MetaTvCoreGetSysLogLevel(messageLevel, &sysLogLevel) != META_SUCCESS)
	{
		return(META_FAILURE);
	}

	return(MetaMwSysLog(sysLogLevel, printBuffer));
#else
	return(MetaMwPrint(printBuffer));
#endif
#endif /* applied when XDEBUG is not used */

}
#endif /* #ifndef META_NON_DEBUG */

/*===========================================================================*/
META_STATUS MetaUtlSetInvalidUI64 (XI64 *varToSet)
{

	*varToSet = metaInvalidVal;

	return(META_SUCCESS);
}

/*===========================================================================*/
XBOOL MetaUtlTestInvalidUI64	(XI64 *varToTest)
{

	if (XI64Equal(varToTest, &metaInvalidVal))
		return(XTRUE);
	else
		return(XFALSE);
}

/*===========================================================================*/
#ifdef HR20
META_STATUS MetaUtlGetAddrAct(const char   *pString,
							  char		   *pAddress,
							  char		   *pActivity)
{

	char				   *pAddr;
	char				   *pAct;
	META_NET_PEER_ADDRESS	addr;
	META_NET_ACTIVITY		act;

	pAddr = strstr(pString, "nsl://");
	if (pAddr == NULL)
	{
		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaUtlGetAddrAct: can not find address in string= %s",
					  pString);
		return META_FAIL_DATA_NOT_IN_BUFFER;
	}

	/*
	  -1 for removing \0 char
	*/
	pAddr += sizeof("nsl://") - 1;
	strcpy(addr, pAddr);


	/* obtain actviity */
	pAct = strstr(addr,":");
	if (pAct == NULL)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaUtlGetAddrAct: failed to locate activity in string=%s (from=%s)",
					  &addr,
					  pString);
		return META_FAIL_DATA_NOT_IN_BUFFER;
	}

	pAct += 1;
	strcpy(act, pAct);

	pAct = strchr(addr, ':');
	*pAct = '\0';

	if (pAddress != NULL)
	{
		strcpy(pAddress, addr);
	}

	if (pActivity != NULL)
	{
		strcpy(pActivity, act);
	}

	return META_SUCCESS;
}
#endif

/*===========================================================================*/
#ifdef HR20
META_STATUS MetaUtlGetPath(const char  *pString,
						   char		   *pPath)
{

	char				   *pLocalPath;

	pLocalPath = strstr(pString, "file://");
	if (pLocalPath == NULL)
	{
		META_PRINT_1  (META_MESSAGE_DEBUG, "MetaUtlGetAddrAct: can not find path in string= %s",
					  pString);
		return META_FAIL_DATA_NOT_IN_BUFFER;
	}

	/*
	  -1 for removing \0 char
	*/
	pLocalPath += sizeof("file://") - 1;

	if (pPath != NULL)
	{
		strcpy(pPath, pLocalPath);
	}

	return META_SUCCESS;
}
#endif

/*===========================================================================*/
#ifdef HR20
META_STATUS MetaUtlGetDisplay(const char		   *dest_url)
{

	if (strcmp(dest_url, "localhost") == 0)
	{
		return (META_SUCCESS);
	}
	else
	{
		return META_FAIL_DATA_NOT_IN_BUFFER;
	}
}
#endif

/*===========================================================================*/
#ifdef HR20
META_STATUS MetaUtlParseUrl(char  *url,
							char  *attrib,
							char  *value,
							char **cont)
{
	char	*pCh;
	char	*pCh1;
	int		found;

	found = sscanf(url, "%s", attrib);
	if (found != 1)
	{
		return(META_FAIL_INVALID_STRING);
	}

	pCh = strchr(attrib, '=');
	if (pCh != NULL)
	{
		*pCh = '\0';
	}

	pCh = strchr(url, '=');
	if (pCh == NULL)
	{
		return(META_FAIL_DATA_NOT_IN_BUFFER);
	}

	pCh = strchr(pCh, '"');
	if (pCh == NULL)
	{
		return(META_FAIL_DATA_NOT_IN_BUFFER);
	}

	pCh1 = strchr(pCh+1,'"');
	if (pCh1 == NULL)
	{
		return(META_FAIL_INVALID_STRING);
	}

	/*
	  copy value string including closing " char
	*/
	strncpy(value, pCh+1, pCh1 - pCh);

	/*
	  replace " char with \0
	*/
	pCh = strchr(value,'"');
	if (pCh == NULL)
	{
		return(META_FAIL_INVALID_STRING);
	}
	*pCh = '\0';

	*cont = pCh1 + 1;

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaUtlGetPlaybackType(META_CONTEXT			contextHandle,
							   META_PLAYBACK_TYPE	   *pPlayType)
{

	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/* DD_MERGE: ensure context is playback (not record) */

	if ((status = MetaUtlGetPlayContextOffset(contextHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}

	*pPlayType = PlayContextInfo[contextOff].playType;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlSetContentEncryptionType(META_CONTEXT masterConHandle,
											META_CONTENT_ENCRYPTION_TYPE	encryptionType)
{
	META_STATUS				status = META_SUCCESS;
	META_CONTEXT_OFF		contextOff;	
	
	if ((status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) == META_SUCCESS )
	{
		if(META_CONTENT_ENCRYPTION_TYPE_INVALID == MasterContextInfo[contextOff].contentEncryptionType)
		{
			MasterContextInfo[contextOff].contentEncryptionType = encryptionType;		
		}
		else
		{
			META_PRINT_0(META_MESSAGE_FATAL, "Trying to update encryption type in middle of recording/playback");
		}
	}
	return status;
}


/*===========================================================================*/
META_STATUS MetaUtlGetContentEncryptionType(META_CONTEXT masterConHandle,
											META_CONTENT_ENCRYPTION_TYPE	*pEncryptiontype)
{
	META_STATUS				status = META_SUCCESS;
	META_CONTEXT_OFF		contextOff;

	if ((status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) == META_SUCCESS)
	{
		*pEncryptiontype = MasterContextInfo[contextOff].contentEncryptionType;
	}

	return status;
	
}

/*===========================================================================*/
META_STATUS MetaUtlFlushAll(void)
{
	META_STATUS metaStatus = META_SUCCESS;
	META_STATUS tempStatus;
	/* NOTE: This is static variable, it is only initialized to 0 when the MDI loads, and then keeps
	it's value between the function calls. It is in fact a GLOBAL variable by nature, but is only
	recognized in the scope of this function */
	static META_CONTEXT_OFF		contextOff = 0;

	/*
	  Look for every entry in MasterContextInfo, calling MetaManFlushRecord for
	  the next master context, verifiying it's an active recording and that
	  MDI files are generated.
	*/
	if ((contextOff % META_MAX_CONTEXTS) == 0)
		contextOff = 0;

	if (   (MasterContextInfo[contextOff].masterConHandle != META_NULL_HANDLE) 
		&& (MasterContextInfo[contextOff].contextModes & META_RECORD_MODE)
		&& (META_ARE_FILES_USED_IN_REC(MasterContextInfo[contextOff].actionType))
		)
	{
		/* the master context is valid and recording - flush it */
		if ((tempStatus = MetaManFlushRecord(MasterContextInfo[contextOff].masterConHandle)) != META_SUCCESS)
		{
			/* remember last error, if any */
			metaStatus = tempStatus;
		}
	}
	contextOff++;

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_ERROR, "MetaUtlFlushAll returns status = %d", metaStatus);
	}
	return (metaStatus);
}

#ifndef META_NON_DEBUG
/*===========================================================================*/
const char *MetaUtlStatusToString(int statString)
{
	const char	*returnStatString;

	/*meta_def status starts in 0 = META_SUCCESS*/
	if (statString < META_STATUS_INT_BASE)
	{
		returnStatString = metaDefStatusStrings[statString];
	}
	else if (statString < META_STATUS_SRV_BASE)
	{
		/*meta_utl status starts in 0x100 = META_STATUS_INT_BASE*/
		returnStatString = metaUtlStatusStrings[statString-META_STATUS_INT_BASE];
	}
 	else if (statString < META_STATUS_EXP_RASP_BASE)
	{
		/*meta_srv status starts in 0x200 = META_STATUS_SRV_BASE*/
		returnStatString = metaSrvStatusStrings[statString-META_STATUS_SRV_BASE];
	}
	else
	{
		/*meta_ext_rasp status starts in 0x300 = META_STATUS_EXT_RASP_BASE*/
		returnStatString = metaExtRaspStatusStrings[statString-META_STATUS_EXP_RASP_BASE];
	}

	return (returnStatString);
}
#endif

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * fieldIsZero -- check whether field contains all zeros
 *
 * This function is called to determine whether or not all the bytes in a field
 * are zero.
 *
 * INPUTS
 *		pField					-> field to check
 *		fieldLength				number of bytes in the field
 *
 * OUTPUTS
 *		returns				True if the bytes are all zero,
 *							False if not
 *
 ******************************************************************************/
static int fieldIsZero	(const XUCHAR				   *pField,
						 unsigned int					fieldLength)
{

	while (fieldLength-- > 0)
	{
		if (*(pField++) != '\0')
		{
			return(0);
		}
	}

	return(1);
}

/******************************************************************************
 *
 * getContextOffsetForRealeseSem -- getContextOffset for MetaUtlReleaseContextSem
 *
 * This function looks up the Context Offset for a specified Context Handle.
 * Even if the context handle has been dealocated an offset is returned since
 * the semaphore must be released.
 *
 * INPUTS
 *		contextHandle		Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pContextOff			if META_SUCCESS, set to new Context's Offset
 *
 ******************************************************************************/

static META_STATUS getContextOffsetForRealeseSem (META_CONTEXT			contextHandle,
												  META_CONTEXT_OFF     *pContextOff)
{
	META_CONTEXT_OFF  contextOff;

	 /*
	   Check that the entry at this Handle's Offset contains the Handle.
	   If the context handle has been already dealocated, still release the
	   semaphore.
	   When a context is deallocated in MetaUtlDeallocMasterContextHandle, the context
	   handle is assigned with a META_NULL_HANDLE value.
	   If both conditions don't apply, return failure.
	  */

	 contextOff = CONTEXT_HANDLES_OFFSET(contextHandle);

	 if (   (MasterContextInfo[contextOff].masterConHandle != contextHandle)
		  && (MasterContextInfo[contextOff].masterConHandle != META_NULL_HANDLE))
	 {
		META_PRINT_1(
			META_MESSAGE_ERROR, 
			"getContextOffsetForRealeseSem: Invalid context handle %#x!",
			contextHandle);
		return(META_FAIL_INVALID_CONTEXT);
	 }

	 if (MasterContextInfo[contextOff].masterConHandle == META_NULL_HANDLE)
	 {
		META_PRINT_1(
			moduleDebug,
			"getContextOffsetForRealeseSem, release semaphore when context"
			" handle has already been dealocated. contextHandle = %#x",
			contextHandle);
	 }

	 /*
	   The entry is as it should be, so return the Offset.
	  */
	*pContextOff = contextOff;
	return(META_SUCCESS);
}

#ifndef META_NON_DEBUG
/* for XDEBUG API */
#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)

/******************************************************************************
 *
 * getNumOfArgs -- get the number of arguments (%) in the given format string
 *
 * If there are more than 10 argument, numOfArgs is set to 10.
 *
 * INPUTS
 *		formatString		standard C formatting string
 *		numOfArgs			number of arguments (% in the format string)
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
static META_STATUS getNumOfArgs(const char *formatString, int *numOfArgs)
{
	XDEBUG_DEFINE_FUNC(-)

	(*numOfArgs) = 0;
	while((*formatString) != '\0')
	{
		/*
		  In order to print %, %% is used, and thus in case of %% the counter
		  is not increased.
		 */
		if((*formatString) == '%')
		{
			if((*(formatString+1)) != '%')
			{
				(*numOfArgs)++;
			}
			/*
			  Increasing the pointer in case of %%, so that the next % will not
			  be considered as a single %.
			 */
			else
			{
				formatString++;
			}
		}
		formatString++;
	}

	if((*numOfArgs) > 10)
	{
		XDEBUG_ERROR_0(0u, "getNumOfArgs: too many arguments in formatString, setting numOfArgs to 10");
		(*numOfArgs) = 10;
	}
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * printErr1 -- print a formatted message using the XDEBUG_ERR1 API
 *
 * INPUTS
 *		numOfArgs			number of arguments (% in the format string)
 *		formatString		standard C formatting string
 *		parm_ptrs			the	arguments
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printErr1(int numOfArgs, const char *formatString, X10 parm_ptrs)
{
	XDEBUG_DEFINE_FUNC(-)
	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;
	switch(numOfArgs)
	{
		case 0:
			XDEBUG_ERROR_0(0u, format);
			break;
		case 1:
			XDEBUG_ERROR_1(0u, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_ERROR_2(0u, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_ERROR_3(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_ERROR_4(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_ERROR_5(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_ERROR_6(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_ERROR_7(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_ERROR_8(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_ERROR_9(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_ERROR_10(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								  parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARNING_1(0u, "printErr1: too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * printErr2 -- print a formatted message using the XDEBUG_ERR2 API
 *
 * INPUTS
 *		numOfArgs			number of arguments (% in the format string)
 *		formatString		standard C formatting string
 *		parm_ptrs			the	arguments
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printErr2(int numOfArgs, const char *formatString, X10 parm_ptrs)
{
	XDEBUG_DEFINE_FUNC(-)
	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;
	switch(numOfArgs) 
	{
		case 0:
			XDEBUG_ERROR_0(0u, format);
			break;
		case 1:
			XDEBUG_ERROR_1(0u, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_ERROR_2(0u, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_ERROR_3(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_ERROR_4(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_ERROR_5(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_ERROR_6(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4], 
								 parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_ERROR_7(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_ERROR_8(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_ERROR_9(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_ERROR_10(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								  parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARNING_1(0u, "printErr2: too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * printWarn1 -- print a formatted message using the XDEBUG_WARN1 API
 *
 * INPUTS
 *		numOfArgs			number of arguments (% in the format string)
 *		formatString		standard C formatting string
 *		parm_ptrs			the	arguments
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printWarn1(int numOfArgs, const char *formatString, X10 parm_ptrs)
{
	XDEBUG_DEFINE_FUNC(-)
	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;
	switch(numOfArgs) 
	{
		case 0:
			XDEBUG_WARNING_0(0u, format);
			break;
		case 1:
			XDEBUG_WARNING_1(0u, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_WARNING_2(0u, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_WARNING_3(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_WARNING_4(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_WARNING_5(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_WARNING_6(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4], 
								 parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_WARNING_7(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_WARNING_8(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_WARNING_9(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_WARNING_10(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								  parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARNING_1(0u, "printWarn1: too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * printTrace1 -- print a formatted message using the XDEBUG_TRACE1 API
 *
 * INPUTS
 *		numOfArgs			number of arguments (% in the format string)
 *		formatString		standard C formatting string
 *		parm_ptrs			the	arguments
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printTrace1(int numOfArgs, const char *formatString, X10 parm_ptrs)
{
	XDEBUG_DEFINE_FUNC(-)
	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_LOW_REPORT_0(0u, format);
			break;
		case 1:
			XDEBUG_LOW_REPORT_1(0u, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_LOW_REPORT_2(0u, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_LOW_REPORT_3(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_LOW_REPORT_4(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_LOW_REPORT_5(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_LOW_REPORT_6(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_LOW_REPORT_7(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_LOW_REPORT_8(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_LOW_REPORT_9(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_LOW_REPORT_10(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARNING_1(0u, "printTrace1: too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
#ifdef PRINT_TRACE2
/******************************************************************************
 *
 * printTrace2 -- print a formatted message using the XDEBUG_TRACE2 API
 *
 * INPUTS
 *		numOfArgs			number of arguments (% in the format string)
 *		formatString		standard C formatting string
 *		parm_ptrs			the	arguments
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printTrace2(int numOfArgs, const char *formatString, X10 parm_ptrs)
{
	XDEBUG_DEFINE_FUNC(-)
	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_HIGH_REPORT_0(0u, format);
			break;
		case 1:
			XDEBUG_HIGH_REPORT_1(0u, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_HIGH_REPORT_2(0u, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_HIGH_REPORT_3(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_HIGH_REPORT_4(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_HIGH_REPORT_5(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_HIGH_REPORT_6(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_HIGH_REPORT_7(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_HIGH_REPORT_8(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_HIGH_REPORT_9(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_HIGH_REPORT_10(0u, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARNING_1(0u, "printTrace2: too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif
#endif
/******************************************************************************
 *
 * printTrace1SD -- print a formatted message using the XDEBUG_FLD_LOG_N API
 *
 * INPUTS
 *		numOfArgs			number of arguments (% in the format string)
 *		formatString		standard C formatting string
 *		parm_ptrs			the	arguments
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printTrace1SD(int numOfArgs, const char *formatString, X10 parm_ptrs)
{
	XDEBUG_DEFINE_FUNC(-)
	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG, format);
			break;
		case 1:
			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_LOW_REPORT_5(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_LOW_REPORT_6(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_LOW_REPORT_7(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_LOW_REPORT_8(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_LOW_REPORT_9(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_LOW_REPORT_10(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARNING_1(0u, "printTrace1SD: too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
/******************************************************************************
 *
 * printTrace2SD -- print a formatted message using the XDEBUG_LAB_LOG_N API
 *
 * INPUTS
 *		numOfArgs			number of arguments (% in the format string)
 *		formatString		standard C formatting string
 *		parm_ptrs			the	arguments
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS printTrace2SD(int numOfArgs, const char *formatString, X10 parm_ptrs)
{
	XDEBUG_DEFINE_FUNC(-)
	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG, format);
			break;
		case 1:
			XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_HIGH_REPORT_3(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_HIGH_REPORT_4(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_HIGH_REPORT_5(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_HIGH_REPORT_6(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_HIGH_REPORT_7(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_HIGH_REPORT_8(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_HIGH_REPORT_9(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_HIGH_REPORT_10(XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARNING_1(0u, "printTrace2SD: too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif

#endif /* for XDEBUG API */
#endif /* #ifndef META_NON_DEBUG */

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaUtlStat	(int				fullStat)
{
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			contextHandle;
	MALLOC_LIST_HEAD	   *pMallocHeader;
	MALLOC_HEAD			   *pMallocBuffer;
	unsigned int			i;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fullStat);
	
	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Print all valid Master Context Handles.
	 */
	for (contextOff = 0; contextOff < META_MAX_CONTEXTS; contextOff++)
	{
		contextHandle = MasterContextInfo[contextOff].masterConHandle;
		if (contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_5  (moduleDebug, "MetaUtlStat: Master Context %#x active for %s%s playback counter %u play handle %#x.",
						  contextHandle,
						  (MasterContextInfo[contextOff].contextModes & META_RECORD_MODE) ? "w" : " ",
						  (MasterContextInfo[contextOff].contextModes & META_PLAY_MODE) ? "r" : " ",
						  MasterContextInfo[contextOff].playbackCounter,
						  MasterContextInfo[contextOff].playConHandle);
		}
	}

	/*
	  Print all valid Play Context Handles.
	 */
	for (contextOff = 0; contextOff < META_MAX_CONTEXTS; contextOff++)
	{
		contextHandle = PlayContextInfo[contextOff].playConHandle;
		if (contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_3(
				moduleDebug, 
				"MetaUtlStat: Play Context %#x type %d active associated with"
				" master handle %#x.",
				contextHandle,
				PlayContextInfo[contextOff].playType,
				PlayContextInfo[contextOff].masterConHandle);
		}
	}

	/*
	  For each size block, print the numbers of allocated and free blocks.
	 */
	pMallocHeader = pMallocListHead;
	while (pMallocHeader != NULL)
	{
		i = 0;
		pMallocBuffer = pMallocHeader->pFreeHead;
		while (pMallocBuffer != NULL)
		{
			if (i++ >= pMallocHeader->numberAllocated)
			{
				/*
				  The number of free blocks is greater than the number
				  allocated, so the free list must have been corrupted!
				 */
				META_PRINT_1  (META_MESSAGE_FATAL, "MetaUtlStat: Malloc free list length > number allocated %u!",
							  pMallocHeader->numberAllocated);
				break;
			}
			pMallocBuffer = pMallocBuffer->next;
		}
		META_PRINT_3  (moduleDebug, "MetaUtlStat: %u allocated blocks, %u of them free, of size 0x%04x.",
					  pMallocHeader->numberAllocated,
					  i,
					  pMallocHeader->blockSize);
		pMallocHeader = pMallocHeader->pNextHead;
	}

	return(META_SUCCESS);
}
