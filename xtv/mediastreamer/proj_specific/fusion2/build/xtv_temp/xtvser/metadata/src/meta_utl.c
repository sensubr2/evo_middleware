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

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_utl.c $"

static const char *helloString		= FILE_NAME;


#include <stdarg.h>
#include <string.h>
#include <stdio.h>		/* to call data formatting functions */
#include "porting.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"

#include "meta_tvc.h"

/*
  This macro uses modulo calculation in order to find the offet in the array
 */
#define CONTEXT_HANDLES_OFFSET(contextHandle)	\
				((META_CONTEXT_OFF) ((contextHandle) % (META_MAX_CONTEXTS)))


/******************** TYPE DEFINITIONS ****************************************/

/*
  Define a type for the header of an allocated block.
	- If the block is in use, it will contain the block's size in bytes.
	- If not, it will contain a link to the next on the free list.
  The block itself immediately follows this header.
 */
typedef union MALLOC_HEAD_TAG
{
	XULONG						blockSize;
	union MALLOC_HEAD_TAG	   *next;
} MALLOC_HEAD;

/*
  Define a type for a header for allocated blocks of a given size.
 */
typedef struct MALLOC_LIST_TAG
{
	XULONG						blockSize;
	unsigned int				numberAllocated;
	MALLOC_HEAD				   *pFreeHead;
	struct MALLOC_LIST_TAG	   *pNextHead;
} MALLOC_LIST_HEAD;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static int fieldIsZero	(const XUCHAR				   *pField,
						 unsigned int					fieldLength);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
  fullModuleDebug may be set to META_MESSAGE_DEBUG to print debug messages
  that we normally don't bother with.
 */
static META_MESSAGE_LEVEL		moduleDebug		= META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		fullModuleDebug	= META_MESSAGE_ALL;

/*
  This value specifies the minimum level of messages to be printed by the Meta
  Manager.  Until it is set by MetaUtlPrintfSetLevel below, no messages will be
  printed.
 */
static META_MESSAGE_LEVEL		MetaMessageLevel = META_MESSAGE_NONE;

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
static const char   *introStrings[] = {"NDS XMD ???  ",  /* undefined			*/
									   "NDS XMD:     ",  /* META_MESSAGE_ALL	*/
									   "NDS XMD DBG: ",  /* META_MESSAGE_DEBUG	*/
									   "NDS XMD ERR: ",  /* META_MESSAGE_ERROR	*/
									   "NDS XMD: "}; /* META_MESSAGE_REQUIRED	*/

/* 
  Define a variable to use for setting and testing for invalid
  values
 */
static XI64			metaInvalidVal;

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaUtlPrintfSetLevel -- Meta Manager print facility level setting
 *
 * This function sets the message printing facility to print messages, on the
 * debug console, only from a specified minimum level.
 *
 * This function should be called at the beginning of the Meta Manager
 * initialization sequence, because until it is, *no* messages will be printed.
 *
 * INPUTS
 *		level				specifies the level, as defined above
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaUtlPrintfSetLevel	(META_MESSAGE_LEVEL		level)
{

	MetaMessageLevel = level;

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlInit -- Meta Manager utilities
 *
 * This function initializes the utilities.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaUtlInit	(void)
{
	int							osStatus;
	META_OS_SEMAPHORE		   *pSemaphore;
	META_CONTEXT_OFF			contextOff;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Initialize the array with invalid entries.
	 */
	for (contextOff = 0; contextOff < META_MAX_CONTEXTS; contextOff++)
	{
		MasterContextInfo[contextOff].masterConHandle	= META_NULL_HANDLE;
		MasterContextInfo[contextOff].contextModes		= META_NULL_MODE;
		MasterContextInfo[contextOff].playbackCounter	= 0;
		MasterContextInfo[contextOff].playConHandle		= META_NULL_HANDLE;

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
		if ((osStatus = NDS_OS_CreateSemaphore(pSemaphore, 1)) != NDS_OS_STATUS_OK)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlInit: NDS_OS_CreateSemaphore returned status %d!",
						  osStatus);
			return(META_FAIL_RTOS);
		}
	}

	/*
	  Create the Context Control Semaphore, initially unavailable.
	  It will be released (via a call to MetaUtlReleaseContextSem) following
	  initialization.
	 */
	if ((osStatus = NDS_OS_CreateSemaphore(&contextControlSem, 0)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlInit: NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	/*
	  Initialize the linked list of headers of allocated blocks.
	 */
	pMallocListHead = NULL;

	/*
	  Initalalize the invalid value variable
	 */
	XI64SetLong(&metaInvalidVal, 0x7fffffff, 0xffffffff);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlAllocMasterContextHandle -- allocate a new Master Context Handle
 *
 * This function assigns a new Master Context Handle, and stores it in the 
 * appropriate entry in the MasterContextInfo array.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pMasterConHandle	if META_SUCCESS, set to new Context Handle
 *		MasterContextInfo	if META_SUCCESS, entry is set
 *
 ******************************************************************************/

META_STATUS MetaUtlAllocMasterContextHandle	(META_CONTEXT	*pMasterConHandle)
{
	META_CONTEXT			nextHandleLimit;
	META_CONTEXT_OFF		contextOff;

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
			MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaUtlAllocMasterContextHandle: allocated context:%x", lastMasterContextHandle);
			return(META_SUCCESS);
		}
	}

	/*
	  There are no unused entries, so return failure.
	 */
	MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlAllocMasterContextHandle: No context handle available to allocate!");
	return(META_FAIL_NO_AVAIL_CONTEXT);
}


/******************************************************************************
 *
 * MetaUtlAllocPlayContextHandle -- allocate a new Play Context Handle
 *
 * This function assigns a new Play Context Handle, and stores it in the 
 * appropriate entry in the PlayContextInfo array.
 *
 * INPUTS
 *		masterConHandle		The Master Context associated with the Play Context
 *		playType			the playback type
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pPlayConHandle		if META_SUCCESS, set to new Context Handle
 *		PlayContextInfo	if META_SUCCESS, entry set to Handle
 *
 ******************************************************************************/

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
			MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaUtlAllocPlayContextHandle: allocated context:%x", lastPlayContextHandle);
			return(META_SUCCESS);
		}
	}

	/*
	  There are no unused entries, so return failure.
	 */
	MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlAllocPlayContextHandle: No context handle available to allocate!");
	return(META_FAIL_NO_AVAIL_CONTEXT);
}


/******************************************************************************
 *
 * MetaUtlDeallocMasterContextHandle -- deallocate a Master Context Handle
 *
 * This function removes a Master Context Handle from its entry in the 
 * MasterContextInfo array.
 *
 * INPUTS
 *		masterConHandle		Master Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		MasterContextInfo		if META_SUCCESS, entry is invalidated
 *
 ******************************************************************************/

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
	   || MasterContextInfo[contextOff].playConHandle	!= META_NULL_HANDLE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR,
			  "MetaUtlDeallocMasterContextHandle(%u): cannot be deallocated since it is still in use",
			  masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  We found the Handle's entry, so invalidate it and return.
	 */
	MasterContextInfo[contextOff].masterConHandle	  = META_NULL_HANDLE;
	
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlDeallocPlayContextHandle -- deallocate a Play Context Handle
 *
 * This function removes a Play Context Handle from its entry in the 
 * PlayContextInfo array.
 *
 * INPUTS
 *		playConHandle		Play Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		PlayContextInfo		if META_SUCCESS, entry is invalidated
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaUtlAcquireContextSem -- acquire Context Semaphore
 *
 * This function acquires a Master Context's semaphore or the Context Control
 * Semaphore.
 *
 * INPUTS
 *		masterConHandle		Master Context number or META_NULL_HANDLE
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		requested semaphore		acquired if META_SUCCESS,
 *								otherwise not
 *
 ******************************************************************************/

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

	if ((osStatus = NDS_OS_RequestSemaphore(semaphore)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR,
					  "MetaUtlAcquireContextSem(%u): NDS_OS_RequestSemaphore returned status %d!",
					  masterConHandle,
					  osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlReleaseContextSem -- release Context Semaphore
 *
 * This function releases a Master Context's semaphore or the Context Control
 * Semaphore.
 *
 * INPUTS
 *		masterConHandle		Master Context number or META_NULL_HANDLE
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		requested semaphore		acquired if META_SUCCESS,
 *
 ******************************************************************************/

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
		if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		semaphore = MasterContextSemaphores[contextOff];
	}

	if ((osStatus = NDS_OS_ReleaseSemaphore(semaphore)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR,
					  "MetaUtlReleaseContextSem(%u): NDS_OS_ReleaseSemaphore returned status %d!",
					  masterConHandle,
					  osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlGetMasterContextInfo -- return a Master Context's Info
 *
 * This function looks up the Master Context Info for a specified Master 
 * Context Handle.
 *
 * INPUTS
 *		masterConHandle		Master Context Handle
 *		shouldAcquire		If XTRUE, the master context semaphore is acquired 
 *							and released, 
 *							If XFALSE, This function assumes that it is called 
 *							with the Master context semaphore already acquired.
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pMasterConInfo	if META_SUCCESS, set to Master Context's Info
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaUtlGetPlayContextInfo -- return a Play Context's Info
 *
 * This function looks up the Play Context Info for a specified Play 
 * Context Handle.
 *
 *** No semaphore is acquired so if the play driver calls with a play context  
 *** for which it has already called to stop play, there may be a race condition 
 *** and the consequence is not clear. The call to stop play will not necessarily
 *** stop the play immediately, only when the attach count at meta_sup reaches 
 *** zero the play is stopped.
 *
 *
 * INPUTS
 *		playConHandle	Play Context Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPlayConInfo		if META_SUCCESS, set to Play Context's Info
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaUtlRecordPlayAttach -- attach to a Master Context, for Record or Play
 *
 * This function "attaches" to a Master Context 
 *
 *** This function assumes that it is called with the Master context 
 *** semaphore already acquired.
 *
 * INPUTS
 *		masterConHandle			Master Context number
 *		contextMode				META_RECORD_MODE or META_PLAY_MODE
 *		playConHandle			If META_RECORD_MODE, the Play Context of the
 *								Master Context.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaUtlRecordPlayAttach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode,
									 META_CONTEXT			playConHandle)
{
	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;

	if(!(contextMode & (META_RECORD_MODE|META_PLAY_MODE)))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlRecordPlayAttach: invalid Mode %u!",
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
			MetaUtlPrintf(META_MESSAGE_ERROR,
						  "MetaUtlecordPlayAttach: the Context %u! is already opened for recording",
						  masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else
		{
			MasterContextInfo[contextOff].contextModes |= META_RECORD_MODE;
			MasterContextInfo[contextOff].playConHandle = playConHandle;
		}
	}

	if(contextMode & META_PLAY_MODE)
	{
		MasterContextInfo[contextOff].contextModes |= META_PLAY_MODE;
		MasterContextInfo[contextOff].playbackCounter++;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaUtlRecordPlayDetach -- detach from a Master Context, for Record or Play
 *
 * This function "detaches" from a Master Context that the caller previously
 * "attached" to.  
 *
 *** This function assumes that it is called with the Master context 
 *** semaphore already acquired.
 *
 * INPUTS
 *		masterConHandle			Master Context number
 *		contextMode				META_RECORD_MODE or META_PLAY_MODE
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaUtlRecordPlayDetach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode)
{
	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;

	if(!(contextMode & (META_RECORD_MODE|META_PLAY_MODE)))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlRecordPlayDetach: invalid Mode %u!",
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
		if (!(MasterContextInfo[contextOff].contextModes & META_RECORD_MODE))
		{
			MetaUtlPrintf(META_MESSAGE_ERROR,
						  "MetaUtlRecordPlayDetach: the Context %u! is not opened for recording",
						  masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else
		{
			MasterContextInfo[contextOff].contextModes &= ~META_RECORD_MODE;
			MasterContextInfo[contextOff].playConHandle = META_NULL_HANDLE;
		}
	}
	
	if(contextMode & META_PLAY_MODE)
	{
		if (   !(MasterContextInfo[contextOff].contextModes & META_PLAY_MODE)
			|| MasterContextInfo[contextOff].playbackCounter <= 0)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR,
						  "MetaUtlRecordPlayDetach: the Context %u! is not opened for playback",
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

/******************************************************************************
 *
 * MetaUtlGetNextPlayContext -- gets the next Play Context associated with the
 *								specified Master Context
 *
 * This function get the next Play Context associated with the specified Master
 * Context start searching from the given offset.
 *
 *** This function assumes that it is called with the Master context
 *** already acquired.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		pOffset				The offset from which Play Contexts should
 *							be searched for.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, 
 *							META_FAIL_NO_AVAIL_CONTEXT if no play context found
 *		pOffset				if META_SUCCESS, the offset of the next Play Context
 *		pPlayConHandle		if META_SUCCESS, the next Play Context
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaUtlGetMasterContextOffset -- return a Master Context's Offset
 *
 * This function looks up the Master Context Offset for a specified Master 
 * Context Handle.
 *
 * INPUTS
 *		masterConHandle	Master Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pContextOff			if META_SUCCESS, set to new Context's Offset
 *
 ******************************************************************************/

META_STATUS MetaUtlGetMasterContextOffset	(META_CONTEXT			masterConHandle,
											 META_CONTEXT_OFF	   *pContextOff)
{
	META_CONTEXT_OFF		contextOff;

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	contextOff = CONTEXT_HANDLES_OFFSET(masterConHandle);
	if (MasterContextInfo[contextOff].masterConHandle != masterConHandle)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR,
					  "MetaUtlGetMasterContextOffset: Invalid context handle %u!",
					  masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  The entry is as it should be, so return the Offset.
	 */
	*pContextOff = contextOff;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlGetPlayContextOffset -- return a Play Context's Offset
 *
 * This function looks up the Play Context Offset for a specified Play 
 * Context Handle.
 *
 * INPUTS
 *		playConHandle	Play Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pContextOff			if META_SUCCESS, set to new Context's Offset
 *
 ******************************************************************************/

META_STATUS MetaUtlGetPlayContextOffset	(META_CONTEXT			playConHandle,
										 META_CONTEXT_OFF	   *pContextOff)
{
	META_CONTEXT_OFF		contextOff;

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	contextOff = CONTEXT_HANDLES_OFFSET(playConHandle);
	if (PlayContextInfo[contextOff].playConHandle != playConHandle)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR,
					  "MetaUtlGetPlayContextOffset: Invalid context handle %u!",
					  playConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  The entry is as it should be, so return the Offset.
	 */
	*pContextOff = contextOff;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * MetaUtlStructToMsbHead -- generate an MSB Header from a structure
 *
 * This function generate an MSB Header for use by MetaUtlStructToMsb in
 * converting a structure to MSB format.  It also returns the lengths of the
 * resulting header and MSB structure.
 *
 * For each field, we store in the header
 *		fieldHandle		1 byte
 *		fieldLength		1 byte
 *
 * INPUTS
 *		pFieldDescs				array of field descriptors,
 *								terminated by one with null fieldHandle
 *		pHeadBuffer				-> where to store the MSB Header
 *		bufferLength			length of pHeadBuffer
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pHeadLength				-> total length of MSB Header, if META_SUCCESS
 *		pMsbLength				-> total length of MSB strings, if META_SUCCESS
 *
 ******************************************************************************/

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
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlStructToMsbHead: Buffer too short!");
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


/******************************************************************************
 *
 * MetaUtlStructToMsb -- convert a structure to MSB format
 *
 * This function converts (some or all of) a structure to MSB format, with each
 * field a separate MSB string.  The strings are stored according to the Field
 * Descriptors; they can be accessed in conjuction with the MSB Header generated
 * by MetaUtlStructToMsbHead above.
 *
 *	- Integer fields are converted to MSB format.
 *	- Variable-length byte string fields are simply copied.
 *
 * INPUTS
 *		pStruct					-> the structure
 *		pFieldDescs				array of field descriptors,
 *								terminated by one with null fieldHandle
 *		pMsbBuffer				-> where to store the MSB strings
 *		bufferLength			length of pMsbBuffer
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/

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
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlStructToMsb: Buffer too short!");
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


/******************************************************************************
 *
 * MetaUtlMsbToStruct -- convert a structure from MSB format
 *
 * This function converts (some or all of) a structure from MSB format, with
 * each field a separate MSB string.
 *
 *	- Integer fields are converted from MSB format.
 *	- Variable-length byte string fields are simply copied.
 *
 * INPUTS
 *		pMsbBuffer				-> MSB strings for the structure
 *		pHeadBuffer				-> MSB Header for the structure
 *		pFieldDescs				array of field descriptors,
 *								terminated by one with null fieldHandle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pStruct					-> the stored fields have been retrieved
 *
 ******************************************************************************/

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlMsbToStruct: Header length %u!",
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
				  bytes are 0.  Otherwise, fall through.
				 */
				case STRUCT_FIELD_TYPE_OPT0:
					if (fieldIsZero(pMsbBuffer, fieldLength))
					{
						break;
					}
				/*
				  We can't ignore this unrecognized field, so return an error.
				 */
				default:
					MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlMsbToStruct: Unrecognized field 0x%02x, length %u!",
								  fieldHandle,
								  fieldLength);
					return(META_FAIL_INVALID_MSB_DATA);
				}
				MetaUtlPrintf(fullModuleDebug, "MetaUtlMsbToStruct: Ignoring unrecognized field 0x%02x, length %u.",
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
						MetaUtlPrintf(fullModuleDebug, "MetaUtlMsbToStruct: Ignoring recognized field 0x%02x length %u > %u.",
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
						MetaUtlPrintf(fullModuleDebug, "MetaUtlMsbToStruct: Ignoring recognized field 0x%02x, length %u > %u.",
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

/******************************************************************************
 *
 * MetaUtlMsbHeadToMsbLen -- convert msb head to msb length
 *
 * This function converts an msb head to the length of msb struct itself.
 *
 * INPUTS
 *		pMsbHead			-> the MSB header struct
 *		msbHeadSize			size of MSB header in bytes
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pMsbLengh			length of the MSB struct
 *
 ******************************************************************************/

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

/******************************************************************************
 *
 * MetaUtlIntToMsb -- convert an integer to MSB format
 *
 * This function converts an integer to a string of bytes, Most Significant
 * Byte first, from native format of the specified length.
 *
 * INPUTS
 *		pInt					-> the native-format integer
 *		pMsbBuffer				-> where to store the MSB string
 *		length					length of both formats
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pMsbBuffer				-> MSB string, if META_SUCCESS
 *
 ******************************************************************************/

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
	case sizeof(XULONG):
		intValue = *((XULONG *) pInt);
		break;
	case sizeof(XI64):
		/*
		  For XI64, recursively call this function to convert the most
		  significant part, and then continue below to convert the least
		  significant.
		 */
		XI64GetLong((XI64 *) pInt, &intHigh, &intValue); 
		if ((status = MetaUtlIntToMsb(&intHigh, pMsbBuffer, sizeof(intHigh))) != META_SUCCESS)
		{
			return(status);
		}
		pMsbBuffer	+= sizeof(intHigh);
		length		-= sizeof(intHigh);
		break;
	default:
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlIntToMsb: invalid integer length %u!",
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


/******************************************************************************
 *
 * MetaUtlMsbToInt -- convert an integer from MSB format
 *
 * This function converts an integer from a string of bytes, Most Significant
 * Byte first, to native format of the specified length.
 *
 * INPUTS
 *		pMsbBuffer				-> the MSB string
 *		msbLength				number of bytes in the MSB string
 *		pInt					-> where to store the native-format integer
 *		intLength				length of the native-format type
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pInt					-> native-format integer, if META_SUCCESS
 *
 ******************************************************************************/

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
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlMsbToInt: Can't fit %u-byte MSB data into %u-byte integer!",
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
	case sizeof(XULONG):
		*((XULONG *) pInt)	= intValue;
		break;
	case sizeof(XI64):
		XI64SetLong((XI64 *) pInt, intHigh, intValue);
		break;
	default:
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlMsbToInt: invalid integer length %u!",
					  intLength);
		return(META_FAIL_INVALID_MSB_DATA);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlXi64ToHex -- convert a 64-bit integer to ASCII hex
 *
 * This function converts a 64-bit integer to an ASCII string of hex digits,
 * suitable for inclusion in a debug message.  The function returns a pointer to
 * the string, excluding leading 0s; either this pointer or the full buffer can
 * be used as a printf argument.
 *
 * INPUTS
 *		int64					the 64-bit integer
 *
 * OUTPUTS
 *		returns				the hex string, excluding leading 0s
 *		hex64					the hex string
 *
 ******************************************************************************/

char *MetaUtlXi64ToHex	(XI64						int64,
						 META_HEX64					hex64)
{
	XLONG						high32;
	XULONG						low32;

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


/******************************************************************************
 *
 * MetaUtlMsecSinceLast -- return time since last call
 *
 * This function returns the elapsed time, in milliseconds, since a previous
 * call.  The time of each call is saved in a static variable allocated by the
 * caller, allowing multiple clients for this function.
 *
 * INPUTS
 *		pLastCallTime			-> time set by this function at previous call
 *
 * OUTPUTS
 *		returns				the number of milliseconds since the last call
 *		pLastCallTime			-> time for next call to this function
 *
 ******************************************************************************/

XULONG MetaUtlMsecSinceLast	(XULONG					   *pLastCallTime)
{
	XULONG						lastCallTime;

	lastCallTime	= *pLastCallTime;
	*pLastCallTime	= (XULONG) NDS_OS_Get_Time_In_Ticks();

	return(((*pLastCallTime - lastCallTime) * 1000) / NDS_OS_Time_Tick_Per_Sec());
}


/******************************************************************************
 *
 * MetaMemAlloc -- allocate a block of memory
 *
 * This function allocates a block of memory of the specified size.  A block is
 * taken from the free list of blocks of that size; if none is available, a new
 * one is allocated by calling MetaMwMemAlloc.  If there is no header for blocks
 * of that size, one is allocated.
 *
 * INPUTS
 *		minAlloc				minimum number of bytes in the block
 *
 * OUTPUTS
 *		returns				META_SUCCESS if block allocated,
 *							failure status if not
 *		ppBuffer				-> allocated block, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaMemAlloc	(XULONG					minAlloc,
							 void				  **ppBuffer)
{
	META_STATUS					status;
	MALLOC_LIST_HEAD		   *pMallocHeader;
	MALLOC_LIST_HEAD		   *pPrevMallocHeader;
	MALLOC_HEAD				   *pMallocBuffer;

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
		MetaUtlPrintf(moduleDebug, "MetaMemAlloc: allocated header for 0x%04x at 0x%08x.",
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
		MetaUtlPrintf(moduleDebug, "MetaMemAlloc: allocated block for 0x%04x at 0x%08x.",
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
		MetaUtlPrintf(fullModuleDebug, "MetaMemAlloc: found free block for 0x%04x at 0x%08x.",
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


/******************************************************************************
 *
 * MetaMemFree -- free a block of memory
 *
 * This function frees a block of memory allocated by MetaMemAlloc, returning it
 * to the free list for its size.  The function also clears the user pointer to
 * the block, to help prevent erroneous use of the block later on.
 *
 * INPUTS
 *		ppBuffer				-> location of pointer to block
 *
 * OUTPUTS
 *		returns				META_SUCCESS if memory freed,
 *							failure status if not
 *		ppBuffer				NULL
 *
 ******************************************************************************/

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaMemFree: No list header for block for 0x%04x!",
					  pMallocBuffer->blockSize);
		return(META_FAILURE);
	}

	MetaUtlPrintf(fullModuleDebug, "MetaMemFree: Freeing block for 0x%04x at 0x%08x.",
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


/******************************************************************************
 *
 * MetaUtlPrintf -- print a formatted message on the debug console
 *
 * This function formats and prints a message on the debug console.  The
 * message is preceded by an introductory string, for easier identification.
 *
 * The function takes a parameter indicating its severity level.  The message is
 * *not* printed unless MetaMessageLevel indicates that messages of that level
 * should be printed.  Because this is a run-time parameter, messages at a
 * given level can be enabled or disabled at run time.
 *
 * INPUTS
 *		messageLevel		severity level of the message
 *		formatString		standard C formatting string
 *		...					arguments to be formatted
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

#ifndef META_NON_DEBUG
META_STATUS MetaUtlPrintf	(META_MESSAGE_LEVEL		messageLevel,
							 const char			   *formatString, ...)
{
	char					printBuffer[200];
	va_list					list;
	const char			   *introString;
	int						sysLogLevel;

	/*
	  Don't print this message if messages at this level aren't being printed.
	 */
	if (messageLevel < MetaMessageLevel)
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

#ifdef XHN_DEMO
	return(MetaMwPrint(printBuffer));
#else
	if (MetaTvCoreGetSysLogLevel(messageLevel, &sysLogLevel) != META_SUCCESS)
	{
		return(META_FAILURE);
	}

	return(MetaMwSysLog(sysLogLevel, printBuffer));
#endif


	
}
#endif

/******************************************************************************
 *
 * MetaUtlSetInvalidUI64 -- set a variable's value to an invalid value
 *
 * This function sets a variable's value to an invalid 64 bit value.
 *
 * INPUTS
 *		varToSet		64 bit variable to set
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaUtlSetInvalidUI64 (XI64 *varToSet)
{
	
	*varToSet = metaInvalidVal;

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaUtlTestInvalidUI64 -- tests whether a variable's value is set
 * to an invalid value
 *
 * This function tests whether a 64 bit variable's value is set to an invalid
 * value
 *
 * INPUTS
 *		varToTest		64 bit variable to test 
 *
 * OUTPUTS
 *		returns			XTRUE if value is invalid, 
 *						XFALSE if value is not invalid
 *
 ******************************************************************************/

XBOOL MetaUtlTestInvalidUI64	(XI64 *varToTest)
{

	if (XI64Equal(varToTest, &metaInvalidVal))
		return(XTRUE);
	else
		return(XFALSE);
}

/******************************************************************************
 *
 * MetaUtlGetAddrAct -- parse string and extract address and activity
 *
 * This function parses the input string and stores in the supplied address and
 * activity strings the relevant sections.  If not found this function returns
 * a failure.
 *
 * INPUTS
 *		pString			string to parse
 *		pAddress		string to hold address part of the string
 *		pActivity		string to hold activity part of the string
 *
 * OUTPUTS
 *		returns			META_SUCCESS if address and activity found, 
 *						META_FAIL_DATA_NOT_IN_BUFFER if failed to find address and activity
 *
 ******************************************************************************/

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
		MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaUtlGetAddrAct: can not find address in string= %s",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlGetAddrAct: failed to locate activity in string=%s (from=%s)",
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

/******************************************************************************
 *
 * MetaUtlGetPath -- parse string and extract path
 *
 * This function parses the input string and stores in the supplied path string
 * the relevant section.  If not found this function returns a failure.
 *
 * INPUTS
 *		pString			string to parse
 *		pPath			string to hold the path part of the string
 *
 * OUTPUTS
 *		returns			META_SUCCESS if address and activity found, 
 *						META_FAIL_DATA_NOT_IN_BUFFER if failed to find address and activity
 *
 ******************************************************************************/

META_STATUS MetaUtlGetPath(const char  *pString,
						   char		   *pPath)
{

	char				   *pLocalPath;

	pLocalPath = strstr(pString, "file://");
	if (pLocalPath == NULL)
	{
		MetaUtlPrintf(META_MESSAGE_DEBUG, "MetaUtlGetAddrAct: can not find path in string= %s",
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

/******************************************************************************
 *
 * MetaUtlGetDisplay -- return if dest_url string is to display
 *
 * This function parses the input dest_url string and returns whether the 
 * destination is to local display.
 *
 * INPUTS
 *		dest_url		dest_url string to parse
 *
 * OUTPUTS
 *		returns			META_SUCCESS if local display is found
 *						META_FAIL_DATA_NOT_IN_BUFFER if failed to find local display
 *
 ******************************************************************************/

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

/******************************************************************************
 *
 * MetaUtlParseUrl -- parse string and attrib and val pair
 *
 * This function parses the input string and returns one pair of attribute and
 * value.  
 *
 *	NOTES:	
 *	
 *	1) The input is overwritten as part of the parsing
 *	2) Caller should initialize cursor with 0
 *	3) For tagname attrib is returned as ""
 *
 *	Tag must be of the form:
 *	Parm1="val1" Parm2="val2" ... ParmN="valN"
 *
 * INPUTS
 *		tag				string to parse
 *
 * OUTPUTS
 *		attribute		pointer to where attribute starts
 *		value			pointer to where value starts
 *		cont			where to continue parsing from for next pair
 *		returns			META_SUCCESS if a pair of attrib/value found
 *						META_FAIL_DATA_NOT_IN_BUFFER if failed to find a pair
 *						META_FAIL_INVALID_STRING if error occured
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaUtlGetPlayBackType -- get the playback type of the playback context
 *
 * INPUTS
 *		contextHandle	playback context
 *
 * OUTPUTS
 *		pPlayType		the playback type of the context
 *
 ******************************************************************************/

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

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaUtlStat -- show status of Meta Manager utilities
 *
 * This function is called, for test purposes, to show the utility's status.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

META_STATUS MetaUtlStat	(int				fullStat)
{
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			contextHandle;
	MALLOC_LIST_HEAD	   *pMallocHeader;
	MALLOC_HEAD			   *pMallocBuffer;
	unsigned int			i;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Print all valid Master Context Handles.
	 */
	for (contextOff = 0; contextOff < META_MAX_CONTEXTS; contextOff++)
	{
		contextHandle = MasterContextInfo[contextOff].masterConHandle;
		if (contextHandle != META_NULL_HANDLE)
		{
			MetaUtlPrintf(moduleDebug, "MetaUtlStat: Master Context %x active for %s%s playback counter %u play handle %x.",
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
			MetaUtlPrintf(moduleDebug, "MetaUtlStat: Play Context %x type %d active associated with master handle %u.",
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
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaUtlStat: Malloc free list length > number allocated %u!",
							  pMallocHeader->numberAllocated);
				break;
			}
			pMallocBuffer = pMallocBuffer->next;
		}
		MetaUtlPrintf(moduleDebug, "MetaUtlStat: %u allocated blocks, %u of them free, of size 0x%04x.",
					  pMallocHeader->numberAllocated,
					  i,
					  pMallocHeader->blockSize);
		pMallocHeader = pMallocHeader->pNextHead;
	}

	return(META_SUCCESS);
}
