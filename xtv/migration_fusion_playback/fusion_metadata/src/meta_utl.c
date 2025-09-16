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

#if (!defined META_BUILD_MHA) || (defined META_BUILD_CUNIT)
#include "porting.h"
#else
#include "MHA_porting.h"
#endif

#include "meta_def_nds.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_srv.h"
#include "meta_tvc.h"
#include "meta_sup.h"
#include "meta_man.h"
#include "meta_alm.h"
#include "meta_ind.h"
#include "meta_mem.h"
#include "meta_params.h"

/* for XDEBUG API */
#if (defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)
	#include "xporting.h"
	#include "xdebug.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_UTL_FILE_ID, "META_UTL");

/*
  Define identification string for the Hello message.
 */
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_utl.c"
static const char *helloString		= FILE_NAME;
#endif


#define INVALID_CONTEXT_OFFSET_TO_FLUSH		0XffU
#define INVALID_FLUSH_TIME_SEC				0U

/*
  This macro uses modulo calculation in order to find the offet in the array
 */
#define CONTEXT_HANDLES_OFFSET(contextHandle)	\
				((META_CONTEXT_OFF) ((contextHandle) % (*PMaxContexts)))


#define INCREMENT_AND_WRAP_CYCLIC_COUNTER(conter, size)	\
	conter++;											\
	if ((conter % size) == 0U)							\
	{													\
		conter = 0U;									\
	}

/* in order to enable full module debug (trace)*/
#if 0
#define META_FULL_MODULE_DEBUG
#undef META_PRINT_TRACE_0
#undef META_PRINT_TRACE_1
#undef META_PRINT_TRACE_2
#undef META_PRINT_TRACE_3
#undef META_PRINT_TRACE_4
#undef META_PRINT_TRACE_5
#undef META_PRINT_TRACE_6
#undef META_PRINT_TRACE_7
#undef META_PRINT_TRACE_8
#define META_PRINT_TRACE_0(text)									XDEBUG_TRACE1_0(text)
#define META_PRINT_TRACE_1(text, p1)								XDEBUG_TRACE1_1(text, p1)
#define META_PRINT_TRACE_2(text, p1, p2)							XDEBUG_TRACE1_2(text, p1, p2)
#define META_PRINT_TRACE_3(text, p1, p2, p3)						XDEBUG_TRACE1_3(text, p1, p2, p3)
#define META_PRINT_TRACE_4(text, p1, p2, p3, p4)					XDEBUG_TRACE1_4(text, p1, p2, p3, p4)
#define META_PRINT_TRACE_5(text, p1, p2, p3, p4, p5)				XDEBUG_TRACE1_5(text, p1, p2, p3, p4, p5)
#define META_PRINT_TRACE_6(text, p1, p2, p3, p4, p5, p6)			XDEBUG_TRACE1_6(text, p1, p2, p3, p4, p5, p6)
#define META_PRINT_TRACE_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_TRACE1_7(text, p1, p2, p3, p4, p5, p6, p7)
#define META_PRINT_TRACE_8(text, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_TRACE1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#endif

#define MIN_DIFF_FOR_FLUSH 		(XULONG)(META_FLUSH_PERIOD/1000)

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_CONTEXT_OFF metaUtlGetNextContextToFlush(void);

static int fieldIsZero	(const XUCHAR				   *pField,
						 unsigned int					fieldLength);

static META_STATUS getContextOffsetForRealeseSem (META_CONTEXT			contextHandle,
												  META_CONTEXT_OFF     *pContextOff);

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
static META_STATUS getNumOfArgs(const char *formatString, int *numOfArgs);
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
static META_STATUS printErr1(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
static META_STATUS printErr2(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
static META_STATUS printWarn1(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
static META_STATUS printTrace1(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
static META_STATUS printTrace2(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif
#endif

/*
  The two functions below send prints to the serial port and to the disk together.
*/
#ifdef META_BUILD_LEGACY
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
static META_STATUS printTrace1SD(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif
#endif /* META_BUILD_LEGACY */

#ifdef META_BUILD_LEGACY
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
static META_STATUS printTrace2SD(int numOfArgs, const char *formatString, X10 parm_ptrs);
#endif
#endif
#endif /* META_BUILD_LEGACY */

#ifndef META_NON_DEBUG
const char *getStringFromArray(int valueOffset, const char *stringsArray[], int arrayBase, int arrayLen);
#endif


/******************** MODULE-LEVEL DATA ***************************************/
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
static MASTER_CONTEXT_INFO		*MasterContextInfo;
static META_CONTEXT				lastMasterContextHandle;

/*
  PlayContextInfo stores all of the Play Context Handles currently in use
  and for each Play Context the associated Master Context is stored.
  An entry in the array is valid if it does not equal META_NULL_HANDLE.
 */
static PLAY_CONTEXT_INFO		*PlayContextInfo;
static META_CONTEXT				lastPlayContextHandle;


/*
  Define a semaphore to protect access to each Master Context's data and its
  associated play contexts.
 */
static META_OS_SEMAPHORE *MasterContextSemaphores;

/*
  Define the Context Control Semaphore, which serves 2 purposes.
	1)	It is first made available following initialization.  A created task
		must wait before accessing its message queue; it does this by acquiring
		the semaphore and immediately (following acquisition) releasing it.
	2)	Thereafter, it is used to protect starting and stopping of Context
		Record and Playback.
 */
static META_OS_SEMAPHORE		contextControlSem = NULL;


/*
  Define a semaphore to synchronize between tasks.
*/
static META_OS_SEMAPHORE		synchSem = NULL;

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
static const char   *introStrings[] = {"NDS XMD ???		",  /* undefined				*/
									   "NDS XMD:		",  /* META_MESSAGE_ALL			*/
									   "NDS XMD DBG:	",  /* META_MESSAGE_DEBUG		*/
									   "NDS XMD WRN:	",  /* META_MESSAGE_WARN		*/
									   "NDS XMD ERR:	",  /* META_MESSAGE_ERROR		*/
									   "NDS XMD FTL:	",  /* META_MESSAGE_FATAL		*/
									   "NDS XMD: "};	    /* META_MESSAGE_REQUIRED	*/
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

/* flag that the timer is running */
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
								"META_IN_USE"};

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
								"META_FAIL_INVALID_VALUE",
								"META_FAIL_FS_HARDWARE_ERROR",
								"META_FAIL_ALREADY_EXIST",
								"META_FAIL_BUSY"};

static const char   *metaDefNdsStatusStrings[] = {
								"META_FAIL_DISK_READ",
								"META_FAIL_DISK_WRITE",
								"META_FAIL_DISK_OUT_OF_SPACE",
								"META_WARN_IN_APPEND_GAP",
								"META_INFO_NOT_AVAILABLE"};
#endif /* #ifndef META_NON_DEBUG */

/* define the string of META_CONTEXT_STATE for debug printing */
#ifndef META_NON_DEBUG
static const char * aMetaStatesStrings[]={
	"META_STATE_INVALID",
	"META_STATE_OPEN",
	"META_STATE_PREPARE",
	"META_STATE_PREPARE_FREE_WAITING",
	"META_STATE_PREPARE_FINISHED",
	"META_STATE_RUN",
	"META_STATE_RUN_STOP_WAITING",
	"META_STATE_RUN_FINISHED",
	"META_STATE_RUNNING",  /* logical state, for errors during record/play */
	"META_STATE_STOP",
	"META_STATE_FREE",
	"META_STATE_CLOSE"
};
#endif

/* define the string of META_PREPARE_ACTIVITY for debug printing */
#ifndef META_NON_DEBUG
static const char * aMetaPrepareActivityStrings[]={
	"META_PREPARE_ACTIVITY_UNDEF",			/*!< @brief undefined prepare activity */
	"META_PREPARE_ACTIVITY_OPEN_INDEX_FILES",		/*!< @brief open the indexing files */
	"META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP",	/*!< @brief open and configure the rasp */
	"META_PREPARE_ACTIVITY_LAST"					/*!< @brief Last value*/
};
#endif

static XULONG					*PMaxContexts;

/*!< @brief Numbers used by all modules */
XI64		Zero64;
XI64		One64;
XI64		Two64;
XI64		Invalid64;


/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaUtlPrintfSetLevel	(META_MESSAGE_LEVEL		level)
{
#if !((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL))
	MetaMessageLevel = level;
#endif
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlInit");

	META_STATUS					metaStatus;
	int							osStatus;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for ContextRecordDesc, ContextPlayDesc and SessionDesc.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(MASTER_CONTEXT_INFO)));
	META_PRINT_DEBUG_2(	"sizeof(MASTER_CONTEXT_INFO) = %lu, total requested: %lu", (unsigned long)sizeof(MASTER_CONTEXT_INFO), (*PMaxContexts * sizeof(MASTER_CONTEXT_INFO)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(PLAY_CONTEXT_INFO)));
	META_PRINT_DEBUG_2(	"sizeof(PLAY_CONTEXT_INFO) = %lu, total requested: %lu", (unsigned long)sizeof(PLAY_CONTEXT_INFO), (*PMaxContexts * sizeof(PLAY_CONTEXT_INFO)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(META_OS_SEMAPHORE)));
	META_PRINT_DEBUG_2(	"sizeof(META_OS_SEMAPHORE) = %lu, total requested: %lu", (unsigned long)sizeof(META_OS_SEMAPHORE), (*PMaxContexts * sizeof(META_OS_SEMAPHORE)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	/*
	  Create the Context Control Semaphore, initially unavailable.
	  It will be released (via a call to MetaUtlReleaseContextSem) following
	  initialization.
	 */
	osStatus = NDS_OS_CreateSemaphore(&contextControlSem, 0);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1( "NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}


	/*
	  Create the synchSem Semaphore, initially available.
	*/
	osStatus = NDS_OS_CreateSemaphore(&synchSem, 1);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
			"NDS_OS_CreateSemaphore of synchSem, returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

	/*
	  Initalalize the invalid value variable
	 */
	XI64SetLong(&metaInvalidVal, 0x7fffffff, 0xffffffff);

	/*
	  No operations are allowed until we move to the PVR state.
     */
	controlState = META_CONTROL_TERMINATED;

	XI64SetLong(&Zero64, 0, 0U);
	XI64SetLong(&One64, 0, 1U);
	XI64SetLong(&Two64, 0, 2U);
	MetaUtlSetInvalidUI64(&Invalid64);

META_EXIT_POINT:
	return(metaStatus);
}
/*===========================================================================*/
META_STATUS MetaUtlShutdown(void)
{
	int semaphoreIndex;
	for (semaphoreIndex = 0U; semaphoreIndex < (*PMaxContexts); semaphoreIndex++)
	{
		if (MasterContextSemaphores[semaphoreIndex])
		{
			NDS_OS_DestroySemaphore(MasterContextSemaphores[semaphoreIndex]);
		}
	}
	if (contextControlSem)
	{
		NDS_OS_DestroySemaphore(contextControlSem);
	}
	if (synchSem)
	{
		NDS_OS_DestroySemaphore(synchSem);
	}
	return META_SUCCESS;
}

/*===========================================================================*/
META_STATUS MetaUtlSecondInit	(void)
{

	META_DEBUG_DEFINE_FUNC("MetaUtlSecondInit");

	META_STATUS 		metaStatus;
	int					osStatus;
	META_CONTEXT_OFF	contextOff;
	META_CONTEXT_OFF	semaphoreIndex;

	/*	  Allocate and initialize the ContextMasterDesc and ContextPlayDesc.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(MASTER_CONTEXT_INFO)), META_NULL_HANDLE, (void **) &MasterContextInfo);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(PLAY_CONTEXT_INFO)), META_NULL_HANDLE, (void **) &PlayContextInfo);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(META_OS_SEMAPHORE)), META_NULL_HANDLE, (void **) &MasterContextSemaphores);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	/*
	  Initialize the array with invalid entries.
	 */
	for (contextOff = 0U; contextOff < *PMaxContexts; contextOff++)
	{
		MasterContextInfo[contextOff].masterConHandle	= META_NULL_HANDLE;
		MasterContextInfo[contextOff].contextModes		= META_NULL_MODE;
		MasterContextInfo[contextOff].playbackCounter	= 0U;
		MasterContextInfo[contextOff].playConHandle 	= META_NULL_HANDLE;
		MasterContextInfo[contextOff].recordState		= META_RECORD_STATE_UNDEF;
		MasterContextInfo[contextOff].actionType		= META_ACTION_TYPE_UNDEF;
		MasterContextInfo[contextOff].fileFormat		= META_FILE_FORMAT_UNDEF;
		MasterContextInfo[contextOff].bDirtyWrite		= XFALSE;
		MasterContextInfo[contextOff].activeOperations	= META_ACTIVE_OPERATION_TYPE_UNDEF;

		PlayContextInfo[contextOff].playConHandle		= META_NULL_HANDLE;
		PlayContextInfo[contextOff].masterConHandle 	= META_NULL_HANDLE;
		PlayContextInfo[contextOff].playType			= META_PLAYBACK_INVALID;
	}
	lastMasterContextHandle = META_BASE_HANDLE - 1U;
	lastPlayContextHandle	= META_PLAY_BASE_HANDLE - 1U;

	/*
	  Create a semaphore for each Context, initially available.
	 */
	memset(MasterContextSemaphores, 0, sizeof(META_OS_SEMAPHORE	)*(*PMaxContexts));

	for (semaphoreIndex = 0U; semaphoreIndex < *PMaxContexts; semaphoreIndex++)
	{
		osStatus = NDS_OS_CreateSemaphore(&(MasterContextSemaphores[semaphoreIndex]), 1);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1( "NDS_OS_CreateSemaphore returned status %d!",
						  osStatus);
			return(META_FAIL_RTOS);
		}
	}

META_EXIT_POINT:
	return (metaStatus);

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
	META_DEBUG_DEFINE_FUNC("MetaUtlCanOpenNewContext");

	META_CONTROL_STATE		state;
	META_STATUS				status;

	(*pCanOpen) = XTRUE;

	status = MetaUtlGetControlState (&state);
	if (status == META_SUCCESS)
	{
		if(state >= META_CONTROL_TERMINATING)
		{
			META_PRINT_FATAL_0( "Operation not allowed, terminating!");
			(*pCanOpen) = XFALSE;
		}
	}
	return(status);
}

/*===========================================================================*/
META_STATUS MetaUtlCanTerminate	(XBOOL *pCanTerminate)
{
	META_CONTEXT_OFF			contextOff;

	(*pCanTerminate) = XTRUE;

	for(contextOff = 0U; contextOff < *PMaxContexts; contextOff++)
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
META_STATUS MetaUtlAllocMasterContextHandle	(META_MEMORY_CONNECTION_TYPE memoryConnectionType, META_CONTEXT	*pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlAllocMasterContextHandle");

	META_CONTEXT			nextHandleLimit;
	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;

	metaStatus = META_SUCCESS;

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
	nextHandleLimit = lastMasterContextHandle + *PMaxContexts;
	while ((++lastMasterContextHandle) <= nextHandleLimit)
	{
		contextOff = CONTEXT_HANDLES_OFFSET(lastMasterContextHandle);
		/*
		  The value at this entry is META_NULL_HANDLE so the entry is unused.
		  Put the new handle here, and also return it.
		 */
		if (MasterContextInfo[contextOff].masterConHandle == META_NULL_HANDLE)
		{
			metaStatus = MetaMemAllocateContext(lastMasterContextHandle,memoryConnectionType);

			if (metaStatus == META_SUCCESS)
			{
				MasterContextInfo[contextOff].masterConHandle		= lastMasterContextHandle;
				MasterContextInfo[contextOff].activeOperations 		= META_ACTIVE_OPERATION_TYPE_UNDEF;
				*pMasterConHandle = lastMasterContextHandle;
				META_PRINT_DEBUG_1( "allocated context:0x%lx", lastMasterContextHandle);
			}
			else
			{
				META_PRINT_ERROR_3 ( "MetaMemAllocateContext failed context:0x%lx, connectionType %s [%d]",
					lastMasterContextHandle,
					MetaMemConnectionTypeToString(memoryConnectionType),
					memoryConnectionType);
			}

			return(metaStatus);
		}
	}

	/*
	  There are no unused entries, so return failure.
	 */
	META_PRINT_FATAL_0( "No context handle available to allocate!");
	return(META_FAIL_NO_AVAIL_CONTEXT);
}

/*===========================================================================*/
META_STATUS MetaUtlAllocPlayContextHandle (META_CONTEXT					masterConHandle,
										   META_PLAYBACK_TYPE			playType,
										   META_ACTION_TYPE				actionType,
										   META_MEMORY_CONNECTION_TYPE	memoryConnectionType,
										   META_CONTEXT					*pPlayConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlAllocPlayContextHandle");

	META_CONTEXT			nextHandleLimit;
	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;

	/*
	  Look for an unused entry in PlayContextInfo, stopping if we find that
	  all are used.
	 */
	nextHandleLimit = lastPlayContextHandle + *PMaxContexts;
	while ((++lastPlayContextHandle) <= nextHandleLimit)
	{
		contextOff = CONTEXT_HANDLES_OFFSET(lastPlayContextHandle);
		/*
		  The value at this entry is META_NULL_HANDLE so the entry is unused.
		  Put the new handle here, and also return it.
		 */
		if (PlayContextInfo[contextOff].playConHandle == META_NULL_HANDLE)
		{
			metaStatus = MetaMemAllocateContext(lastPlayContextHandle, memoryConnectionType);

			if (metaStatus == META_SUCCESS)
			{
				PlayContextInfo[contextOff].playConHandle	 = lastPlayContextHandle;
				PlayContextInfo[contextOff].masterConHandle  = masterConHandle;
				PlayContextInfo[contextOff].playType		 = playType;
				PlayContextInfo[contextOff].actionType		 = actionType;
				*pPlayConHandle = lastPlayContextHandle;
				META_PRINT_DEBUG_1( "allocated context:0x%lx", lastPlayContextHandle);
			}
			else
			{
				META_PRINT_ERROR_3 ( "MetaMemAllocateContext failed context:0x%lx, connectionType %s [%d]",
					lastMasterContextHandle,
					MetaMemConnectionTypeToString(memoryConnectionType),
					memoryConnectionType);
			}
			return(metaStatus);
		}
	}

	/*
	  There are no unused entries, so return failure.
	 */
	META_PRINT_FATAL_0( "No context handle available to allocate!");
	return(META_FAIL_NO_AVAIL_CONTEXT);
}

/*===========================================================================*/
META_STATUS MetaUtlDeallocMasterContextHandle	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlDeallocMasterContextHandle");

	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Master Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	if (status != META_SUCCESS)
	{
		return(status);
	}

	status = MetaMemDeallocateContext (masterConHandle);
	if (status != META_SUCCESS)
	{
		META_PRINT_FATAL_1("(0x%lx): cannot be deallocated at meta_mem", masterConHandle);
		return(status);
	}

	if(   (MasterContextInfo[contextOff].contextModes	!= META_NULL_MODE)
	   || (MasterContextInfo[contextOff].playbackCounter != 0U)
	   || (MasterContextInfo[contextOff].playConHandle	!= META_NULL_HANDLE)
	   || (MasterContextInfo[contextOff].actionType		!= META_ACTION_TYPE_UNDEF)
	   || (MasterContextInfo[contextOff].activeOperations != META_ACTIVE_OPERATION_TYPE_UNDEF)
	  )
	{
		META_PRINT_FATAL_1(
			  "(0x%lx): cannot be deallocated since it is still in use",
			  masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  We found the Handle's entry, so invalidate it and return.
	 */
	MasterContextInfo[contextOff].masterConHandle	= META_NULL_HANDLE;
	MasterContextInfo[contextOff].fileFormat		= META_FILE_FORMAT_UNDEF;
	MasterContextInfo[contextOff].bDirtyWrite		= XFALSE;
	MasterContextInfo[contextOff].activeOperations	= META_ACTIVE_OPERATION_TYPE_UNDEF;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlDeallocPlayContextHandle	(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlDeallocPlayContextHandle");

	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Play Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	status = MetaUtlGetPlayContextOffset(playConHandle, &contextOff);
	if (status != META_SUCCESS)
	{
		return(status);
	}

	status = MetaMemDeallocateContext (playConHandle);
	if (status != META_SUCCESS)
	{
		META_PRINT_FATAL_1("(0x%lx): cannot be deallocated at meta_mem", playConHandle);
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



#ifdef META_PRINT_SEMAPHORE
/*===========================================================================*/
META_STATUS MetaUtlAcquireContextSemEx	(META_CONTEXT			masterConHandle, char *file, int line)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlAcquireContextSemEx");

	META_STATUS				metaStatus;
	int						osStatus;
	META_OS_SEMAPHORE		semaphore;
	META_CONTEXT_OFF		contextOff;

	contextOff = 0;
	META_PRINT_DEBUG_3(
		"before Semaphore acquire by con=0x%lx, File[%s], Line[%d]\n",
		masterConHandle,
		file,
		line);

	if (masterConHandle == META_NULL_HANDLE)
	{
		semaphore = contextControlSem;
	}
	else
	{
		metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			return(metaStatus);
		}
		semaphore = MasterContextSemaphores[contextOff];
	}

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_2(
			"(0x%lx): NDS_OS_RequestSemaphore returned status %d!",
			masterConHandle,
			osStatus);
		return(META_FAIL_RTOS);
	}

	META_PRINT_DEBUG_4(
		"After Semaphore acquire by con=0x%lx, off=%d, File[%s], Line[%d]\n",
		masterConHandle,
		contextOff,
		file,
		line);

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlReleaseContextSemEx	(META_CONTEXT			masterConHandle, char *file, int line)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlReleaseContextSemEx");

	META_STATUS				metaStatus;
	int						osStatus;
	META_OS_SEMAPHORE		semaphore;
	META_CONTEXT_OFF		contextOff;

	contextOff = 0;
	META_PRINT_DEBUG_3(
		"Before Semaphore release by con=0x%lx, File[%s], Line[%d]\n",
		masterConHandle,
		file,
		line);
	if (masterConHandle == META_NULL_HANDLE)
	{
		semaphore = contextControlSem;
	}
	else
	{
		metaStatus = getContextOffsetForRealeseSem(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			return(metaStatus);
		}
		semaphore = MasterContextSemaphores[contextOff];
	}

	osStatus = NDS_OS_ReleaseSemaphore(semaphore);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_2(
			"(0x%lx): NDS_OS_ReleaseSemaphore returned status %d!",
			masterConHandle,
			osStatus);
		return(META_FAIL_RTOS);
	}

	META_PRINT_DEBUG_4(
		"After Semaphore release by con=0x%lx, off=%d, File[%s], Line[%d]\n",
		masterConHandle,
		contextOff,
		file,
		line);

	return(META_SUCCESS);
}
#else
/*===========================================================================*/
META_STATUS MetaUtlAcquireContextSem	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlAcquireContextSem");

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
		metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			return(metaStatus);
		}
		semaphore = MasterContextSemaphores[contextOff];
	}

	osStatus = NDS_OS_RequestSemaphore(semaphore);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_2(
					  "(0x%lx): NDS_OS_RequestSemaphore returned status %d!",
					  masterConHandle,
					  osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlReleaseContextSem	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlReleaseContextSem");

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
		metaStatus = getContextOffsetForRealeseSem(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			return(metaStatus);
		}
		semaphore = MasterContextSemaphores[contextOff];
	}

	osStatus = NDS_OS_ReleaseSemaphore(semaphore);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_2(
					  "(0x%lx): NDS_OS_ReleaseSemaphore returned status %d!",
					  masterConHandle,
					  osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}

#endif

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaUtlAcquireSynchSem()
{
	META_DEBUG_DEFINE_FUNC("MetaUtlAcquireSynchSem");

	META_STATUS				metaStatus;
	int						osStatus;

	metaStatus = META_SUCCESS;

	osStatus = NDS_OS_RequestSemaphore(synchSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
					  "NDS_OS_RequestSemaphore returned status %d!",
					   osStatus);
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}
#endif

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaUtlReleaseSynchSem()
{
	META_DEBUG_DEFINE_FUNC("MetaUtlReleaseSynchSem");

	META_STATUS			metaStatus;
	int					osStatus;

	metaStatus = META_SUCCESS;

	osStatus = NDS_OS_ReleaseSemaphore(synchSem);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
					  "NDS_OS_ReleaseSemaphore returned status %d!",
					   osStatus);
		metaStatus = META_FAIL_RTOS;
	}

	return(metaStatus);
}
#endif

/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextInfo	(META_CONTEXT			masterConHandle,
										 XBOOL					shouldAcquire,
										 MASTER_CONTEXT_INFO    *pMasterConInfo)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	if(shouldAcquire == XTRUE)
	{
		metaStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	if (metaStatus != META_SUCCESS)
	{
		if(shouldAcquire == XTRUE)
		{
			/* Ignoring the return value MetaUtlReleaseContextSemof  */
			/*lint -save -e534 */
			MetaUtlReleaseContextSem(masterConHandle);
			/*lint +e534 */
		}
		return(metaStatus);
	}

	/*
	  The entry is as it should be, so return the Info.
	 */
	*pMasterConInfo = MasterContextInfo[contextOff];

	if(shouldAcquire == XTRUE)
	{
		metaStatus = MetaUtlReleaseContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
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
	metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff);
	if (metaStatus != META_SUCCESS)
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
XBOOL MetaUtlIsRealPlayback (META_CONTEXT			playConHandle,
							 const PLAY_CONTEXT_INFO	   *pPlayConInfo,
							 const MASTER_CONTEXT_INFO   *pMasterConInfo)
{
	XBOOL	bIsRealPlayback;

	bIsRealPlayback = XFALSE;

	/*
	  If the given play context is not the minimal play context of the record
	  and this is not a data only playback, then it is a real playback.
	 */
	if (   (pMasterConInfo->playConHandle != playConHandle)
		&& (	((pPlayConInfo->actionType&META_ACTION_TYPE_PLAYBACK) == META_ACTION_TYPE_PLAYBACK)
			||	((pPlayConInfo->actionType&META_ACTION_TYPE_CLEAR_PLAYBACK) == META_ACTION_TYPE_CLEAR_PLAYBACK)
			)
		)
	{
		bIsRealPlayback = XTRUE;
	}

	return(bIsRealPlayback);
}

/*===========================================================================*/
META_STATUS MetaUtlRecordPlayAttach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode,
									 META_CONTEXT			playConHandle,
									 META_ACTION_TYPE		actionType,
									 META_FILE_FORMAT		fileFormat)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlRecordPlayAttach");

	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;

	if(!(contextMode & (META_RECORD_MODE|META_PLAY_MODE)))
	{
		META_PRINT_FATAL_1( "invalid Mode %u!",
					  contextMode);
		return(META_FAIL_INVALID_CONTEXT_MODE);
	}

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	if(   (MasterContextInfo[contextOff].fileFormat != META_FILE_FORMAT_UNDEF)
	   && (MasterContextInfo[contextOff].fileFormat != fileFormat)
	  )
	{
		META_PRINT_FATAL_1(
			"invalid record format %u!",
			fileFormat);
		return(META_FAIL_INVALID_CONTEXT_MODE);
	}

	/*
	  Updating the mode and play counter
	 */
	if(contextMode & META_RECORD_MODE)
	{
		if (MasterContextInfo[contextOff].contextModes & META_RECORD_MODE)
		{
			META_PRINT_FATAL_1(
						  "the Context 0x%lx! is already opened for recording",
						  masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else
		{
			MasterContextInfo[contextOff].contextModes |= META_RECORD_MODE;
			MasterContextInfo[contextOff].playConHandle = playConHandle;

			if( 	((MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_RECORD) == 0)
				&&	((actionType & META_ACTION_TYPE_RECORD) != 0)
			   )
			{
				tempMetaStatus = MetaMwGetTimeSec(&MasterContextInfo[contextOff].lastFlushTimeSec);
				if(tempMetaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_0("MetaMwGetTimeSec failed");
				}
				META_PRINT_TRACE_2("MasterContextInfo[%d].lastFlushTimeSec=%d",
					contextOff,
					MasterContextInfo[contextOff].lastFlushTimeSec);
			}

			MasterContextInfo[contextOff].actionType |= actionType;
			metaStatus = MetaMemUpdateMemoryConnectionType(masterConHandle, MasterContextInfo[contextOff].actionType);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1 ("MetaMemUpdateMemoryConnectionType failed, metaContext=0x%lx",
									masterConHandle);
				return(metaStatus);
			}
		}
	}

	if(contextMode & META_PLAY_MODE)
	{
		MasterContextInfo[contextOff].contextModes |= META_PLAY_MODE;
		MasterContextInfo[contextOff].playbackCounter++;
	}

	MasterContextInfo[contextOff].fileFormat = fileFormat;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlSetActionType(META_CONTEXT			masterConHandle,
										XBOOL				   shouldAcquire,
									 META_ACTION_TYPE		actionType)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlSetActionType");

	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	XBOOL					bWasAcquired;

	bWasAcquired 	= XFALSE;
	metaStatus 		= META_SUCCESS;

	if(shouldAcquire == XTRUE)
	{
		metaStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"con=0x%lx error acquiring semaphore! status=%d",
						masterConHandle,
						metaStatus);
		}
		else
		{
			bWasAcquired = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
						"con=0x%lx error getting master context offset! status=%d",
						masterConHandle,
						metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_TRACE_2("CONactionType=0x%lx, actionType=0x%lx",
			MasterContextInfo[contextOff].actionType,
			actionType);
		if(		((MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_RECORD) == 0)
			&&	((actionType & META_ACTION_TYPE_RECORD) != 0)
		   )
		{
			tempMetaStatus = MetaMwGetTimeSec(&MasterContextInfo[contextOff].lastFlushTimeSec);
			if(tempMetaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_0("MetaMwGetTimeSec failed");
			}
			META_PRINT_TRACE_1("MasterContextInfo[contextOff].lastFlushTimeSec=%d", MasterContextInfo[contextOff].lastFlushTimeSec);
		}
		MasterContextInfo[contextOff].actionType = actionType;
	}

	if(bWasAcquired == XTRUE)
	{
		tempMetaStatus = MetaUtlReleaseContextSem(masterConHandle);
		if (tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"con=0x%lx error releasing semaphore! status=%d",
						masterConHandle,
						tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaUtlAddActiveOperation(	META_CONTEXT			masterConHandle,
										XBOOL					shouldAcquire,
									 	unsigned int			activeOperations)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlAddActiveOperation");

	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	XBOOL					bWasAcquired;

	bWasAcquired 	= XFALSE;
	metaStatus 		= META_SUCCESS;

	if(shouldAcquire == XTRUE)
	{
		metaStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"con=0x%lx error acquiring semaphore! status=%d",
						masterConHandle,
						metaStatus);
		}
		else
		{
			bWasAcquired = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
						"con=0x%lx error getting master context offset! status=%d",
						masterConHandle,
						metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_TRACE_3("con=0x%lx, con activeOperations=0x%lx, activeOperations=0x%lx",
			masterConHandle,
			MasterContextInfo[contextOff].activeOperations,
			activeOperations);

		if (MasterContextInfo[contextOff].activeOperations & activeOperations)
		{
			META_PRINT_DEBUG_3("con=0x%lx, activeOpetation=%lu, trying to add exist operation %d",
				masterConHandle,
				MasterContextInfo[contextOff].activeOperations,
				activeOperations);
		}

		MasterContextInfo[contextOff].activeOperations |= activeOperations;
	}

	if(bWasAcquired == XTRUE)
	{
		tempMetaStatus = MetaUtlReleaseContextSem(masterConHandle);
		if (tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"con=0x%lx error releasing semaphore! status=%d",
						masterConHandle,
						tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaUtlRemoveActiveOperation(	META_CONTEXT			masterConHandle,
											XBOOL					shouldAcquire,
										 	unsigned int			activeOperations)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlRemoveActiveOperation");

	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	XBOOL					bWasAcquired;

	bWasAcquired 	= XFALSE;
	metaStatus 		= META_SUCCESS;

	if(shouldAcquire == XTRUE)
	{
		metaStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"con=0x%lx error acquiring semaphore! status=%d",
						masterConHandle,
						metaStatus);
		}
		else
		{
			bWasAcquired = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
						"con=0x%lx error getting master context offset! status=%d",
						masterConHandle,
						metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_TRACE_3("con=0x%lx, con activeOperations=0x%lx, activeOperations=0x%lx",
			masterConHandle,
			MasterContextInfo[contextOff].activeOperations,
			activeOperations);

		if ((MasterContextInfo[contextOff].activeOperations & activeOperations) == 0U)
		{
			META_PRINT_ERROR_3("con=0x%lx, activeOpetation=%lu, trying to remove nonexisting operation %d",
				masterConHandle,
				MasterContextInfo[contextOff].activeOperations,
				activeOperations);
		}

		MasterContextInfo[contextOff].activeOperations &= ~activeOperations;
	}

	if(bWasAcquired == XTRUE)
	{
		tempMetaStatus = MetaUtlReleaseContextSem(masterConHandle);
		if (tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						"con=0x%lx error releasing semaphore! status=%d",
						masterConHandle,
						tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaUtlSetDirtyWrite(	META_CONTEXT	masterConHandle,
									XBOOL			bShouldAcquire,
									XBOOL			bDirtyWrite)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlSetDirtyWrite");

	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	XBOOL					bWasAcquired;

	bWasAcquired 	= XFALSE;
	metaStatus 		= META_SUCCESS;

	if(bShouldAcquire == XTRUE)
	{
		metaStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2("con=0x%lx error acquiring semaphore! status=%d",
						masterConHandle,
						metaStatus);
		}
		else
		{
			bWasAcquired = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2("con=0x%lx error getting master context offset! status=%d",
						masterConHandle,
						metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		MasterContextInfo[contextOff].bDirtyWrite = bDirtyWrite;
	}

	if(bWasAcquired == XTRUE)
	{
		tempMetaStatus = MetaUtlReleaseContextSem(masterConHandle);
		if (tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2(	"con=0x%lx error releasing semaphore! status=%d",
						masterConHandle,
						tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}

	return(metaStatus);
}
/*===========================================================================*/
META_STATUS MetaUtlRecordPlayDetach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlRecordPlayDetach");

	META_CONTEXT_OFF		contextOff;
	META_STATUS				metaStatus;

	if(!(contextMode & (META_RECORD_MODE|META_PLAY_MODE)))
	{
		META_PRINT_FATAL_1( "invalid Mode %u!",
					  contextMode);
		return(META_FAIL_INVALID_CONTEXT_MODE);
	}

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	if (metaStatus != META_SUCCESS)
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
			META_PRINT_FATAL_1(
						  "the Context 0x%lx! is not opened for recording",
						  masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else if (   (MasterContextInfo[contextOff].actionType &
													META_ACTION_TYPE_RECORD)
			     && (MasterContextInfo[contextOff].actionType &
													META_ACTION_TYPE_PDL)
			)
		{
			META_PRINT_ERROR_1(
						  "the action type for"
						  " Context 0x%lx is set for both PDL and Record",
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
			else if (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_GC)
			{
				MasterContextInfo[contextOff].actionType &= ~META_ACTION_TYPE_GC;
			}
			else if (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_BDL)
			{
				MasterContextInfo[contextOff].actionType &= ~META_ACTION_TYPE_BDL;
			}
			else if (MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_LIVE_TO_HTTP)
			{
				MasterContextInfo[contextOff].actionType &= ~META_ACTION_TYPE_LIVE_TO_HTTP;
			}
			else
			{
				META_PRINT_ERROR_2(
							  "unexpected action type %d"
							  " for Context 0x%lx!",
							  MasterContextInfo[contextOff].actionType,
							  masterConHandle);
				return(META_FAILURE);
			}

			metaStatus = MetaMemUpdateMemoryConnectionType(masterConHandle, MasterContextInfo[contextOff].actionType);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1 ("MetaMemUpdateMemoryConnectionType failed, metaContext=0x%lx",
									masterConHandle);
				return(metaStatus);
			}

			MasterContextInfo[contextOff].contextModes &= ~META_RECORD_MODE;
			MasterContextInfo[contextOff].playConHandle = META_NULL_HANDLE;
		}
	}

	if(contextMode & META_PLAY_MODE)
	{
		if (   (!(MasterContextInfo[contextOff].contextModes & META_PLAY_MODE))
			|| (MasterContextInfo[contextOff].playbackCounter == 0U))
		{
			META_PRINT_FATAL_1(
						  "the Context 0x%lx! is not opened for playback",
						  masterConHandle);
			return(META_FAIL_INVALID_CONTEXT_MODE);
		}
		else
		{
			MasterContextInfo[contextOff].playbackCounter--;
			if(MasterContextInfo[contextOff].playbackCounter == 0U)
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
	META_DEBUG_DEFINE_FUNC("MetaUtlSetRecordState");

    META_STATUS			status;
	XBOOL				acquiredSem;
	META_CONTEXT_OFF	contextOff;

	contextOff	= 0U; /* initial init. This initial is unnecessary, it's done just for misra. */
	acquiredSem = XFALSE;

	META_PRINT_DEBUG_2(
		"Setting record state to %u for context 0x%lx",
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
META_STATUS MetaUtlSetContextState   	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_STATE	    contextState)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlSetContextState");

    META_STATUS			status;
	XBOOL				acquiredSem;
	META_CONTEXT_OFF	contextOff;

	contextOff	= 0U; /* initial init. This initial is unnecessary, it's done just for misra. */
	acquiredSem = XFALSE;

	META_PRINT_DEBUG_2(
		"Setting context state to %u for context 0x%lx",
		contextState,
		masterConHandle);

	status = MetaUtlAcquireContextSem(masterConHandle);

	if (status == META_SUCCESS)
	{
	   acquiredSem = XTRUE;
	   status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	}

	if (status == META_SUCCESS)
	{
		MasterContextInfo[contextOff].contextState = contextState;
	}

	if (acquiredSem == XTRUE)
	{
		status = MetaUtlReleaseContextSem(masterConHandle);
	}

    return (status);
}

/*===========================================================================*/

META_STATUS MetaUtlGetNextPlayContext(	META_CONTEXT			masterConHandle,
										META_CONTEXT_OFF	   *pOffset,
										META_CONTEXT		   *pPlayConHandle)
{
	for(; (*pOffset) < *PMaxContexts; (*pOffset)++)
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
META_STATUS MetaUtlGetMinimalPlayContext(
										META_CONTEXT			masterConHandle,
										META_CONTEXT		   *pPlayConHandle)
{
	META_STATUS			metaStatus;
	XBOOL				bRealPlayback;
	META_CONTEXT_OFF	offset;

	metaStatus	= META_SUCCESS;
	offset		= 0U;

	while (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetPlayOrMinPlayContext(masterConHandle, &offset, pPlayConHandle, &bRealPlayback);

		if (bRealPlayback == XFALSE)
		{
			/* if it is a non real playback (= minimal play) exit */
			break;
		}
		else
		{
			offset++;
		}
	}

	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaUtlGetNextRealPlayContext(
							META_CONTEXT			masterConHandle,
							META_CONTEXT_OFF	   *pOffset,
							META_CONTEXT		   *pPlayConHandle)
{
	META_STATUS		metaStatus;
	XBOOL			bRealPlayback;

	metaStatus = META_SUCCESS;
	while (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetPlayOrMinPlayContext(masterConHandle, pOffset, pPlayConHandle, &bRealPlayback);

		if (bRealPlayback == XTRUE)
		{
			/*
				if it is a real playback exit,
				otherwise continue to look for a real one
			*/
			break;
		}
		else
		{
			(*pOffset)++;
		}
	}

	return metaStatus;
}

/*===========================================================================*/

META_STATUS MetaUtlGetPlayOrMinPlayContext(	META_CONTEXT			masterConHandle,
											META_CONTEXT_OFF	   *pOffset,
											META_CONTEXT		   *pPlayConHandle,
											XBOOL				   *pbRealPlayback)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlGetPlayOrMinPlayContext");
	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO		masterConInfo;

	metaStatus = MetaUtlGetNextPlayContext(masterConHandle, pOffset, pPlayConHandle);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo	(
						masterConHandle,
						XFALSE,
						&masterConInfo);

		if (metaStatus == META_SUCCESS)
		{
			*pPlayConHandle = PlayContextInfo[*pOffset].playConHandle;

			*pbRealPlayback = MetaUtlIsRealPlayback (
				*pPlayConHandle,
				&(PlayContextInfo[*pOffset]),
				&masterConInfo);
		}
	}

#ifndef META_NON_DEBUG
	if	(	(metaStatus != META_SUCCESS)
		&&	(metaStatus != META_FAIL_NO_AVAIL_CONTEXT))
	{
		META_PRINT_ERROR_3(
			"MetaUtlGetMasterContextInfo failed. master_con 0x%lx, status = %s [%u]",
			masterConHandle,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}
#endif

	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextOffset	(META_CONTEXT			masterConHandle,
											 META_CONTEXT_OFF	   *pContextOff)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlGetMasterContextOffset");

	META_CONTEXT_OFF		contextOff;

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	contextOff = CONTEXT_HANDLES_OFFSET(masterConHandle);
	if (MasterContextInfo[contextOff].masterConHandle != masterConHandle)
	{
		META_PRINT_FATAL_1(
					  "Invalid context handle 0x%lx!",
					  masterConHandle);
		META_ASSERT;
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  The entry is as it should be, so return the Offset.
	 */
	*pContextOff = contextOff;
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlGetPlayContextOffset	(META_CONTEXT			playConHandle,
										 META_CONTEXT_OFF	   *pContextOff)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlGetPlayContextOffset");

	META_CONTEXT_OFF		contextOff;

	/*
	  Check that the entry at this Handle's Offset contains the Handle.
	  If it doesn't, return failure.
	 */
	contextOff = CONTEXT_HANDLES_OFFSET(playConHandle);
	if (PlayContextInfo[contextOff].playConHandle != playConHandle)
	{
		META_PRINT_FATAL_1(
					  "Invalid context handle 0x%lx!",
					  playConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	/*
	  The entry is as it should be, so return the Offset.
	 */
	*pContextOff = contextOff;
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlStructToMsbHead	(const STRUCT_FIELD_DESC	   *pFieldDescs,
									 XUCHAR						   *pHeadBuffer,
									 unsigned int					bufferLength,
									 unsigned int				   *pHeadLength,
									 unsigned int				   *pMsbLength)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlStructToMsbHead");

	*pHeadLength	= 0U;
	*pMsbLength		= 0U;

	while (pFieldDescs->fieldHandle != META_NULL_HANDLE)
	{
		/*
		  Check that there's enough room to store the field handle and length,
		  and then store them.
		 */
		*pHeadLength += 2U;
		if (*pHeadLength > bufferLength)
		{
			META_PRINT_FATAL_0( "Buffer too short!");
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
	META_DEBUG_DEFINE_FUNC("MetaUtlStructToMsb");

	META_STATUS					status;
	XUCHAR					   *pFieldValue;
	unsigned int				fieldType;
	unsigned int				fieldLength;

	if (pStruct == NULL)
	{
		META_PRINT_ERROR_0("struct is NULL");
		return META_FAIL_INVALID_VALUE;
	}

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
			fieldLength = (unsigned int)(*pFieldValue) + 1U;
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
			META_PRINT_FATAL_0( "Buffer too short!");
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
			status = MetaUtlIntToMsb(pFieldValue, pMsbBuffer, fieldLength);
			if (status != META_SUCCESS)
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
	META_DEBUG_DEFINE_FUNC("MetaUtlMsbToStruct");

	META_STATUS					status;
	const STRUCT_FIELD_DESC	   *pField;
	XUCHAR					   *pFieldValue;
	unsigned int				fieldType;
	unsigned int				fieldHandle;
	unsigned int				fieldLength;

	/*
	  If there's no MSB header, that's an error!
	 */
	if (headLength == 0U)
	{
		META_PRINT_FATAL_1( "Header length %u!",
					  headLength);
		return(META_FAIL_INVALID_MSB_DATA);
	}

	while (headLength >= 2U)
	{
		/*
		  Retrieve the field handle, length, and type, from the MSB Header.
		 */
		fieldHandle = *(pHeadBuffer++);
		fieldLength = *(pHeadBuffer++);
		fieldType	= fieldHandle & STRUCT_FIELD_TYPE_MASK;
		headLength -= 2U;
		/*
		  If the field is a variable-length byte string, the first byte	contains
		  actual length of the remainder of the string.
		 */
		if (fieldType == STRUCT_FIELD_TYPE_VAR)
		{
			fieldLength = (unsigned int)(*pMsbBuffer) + 1U;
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
					  FIELD_CONTEXT_VIDOE_ENCODING_TYPE were defined.
					 */
					if (   (fieldHandle == STRUCT_FIELD_OPT0_PLACE_HOLDER1)
						|| (fieldHandle == STRUCT_FIELD_OPT0_PLACE_HOLDER2))
					{
						break;
					}
				/*
				  We can't ignore this unrecognized field, so return an error.
						note: this code is identical to the default code (below).
				 */
					else
					{
						META_PRINT_FATAL_2( "Unrecognized field 0x%02x, length %u!",
							fieldHandle,
							fieldLength);
						return(META_FAIL_INVALID_MSB_DATA);
					}

				default:
					META_PRINT_FATAL_2( "Unrecognized field 0x%02x, length %u!",
								  fieldHandle,
								  fieldLength);
					return(META_FAIL_INVALID_MSB_DATA);
				}
				META_PRINT_TRACE_2( "Ignoring unrecognized field 0x%02x, length %u.",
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
						META_PRINT_TRACE_3( "Ignoring recognized field 0x%02x length %u > %u.",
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
					/* the below condition doesn't have side effect in the right hand */
					/*lint -save -esym(960, 12.4) */
					if ((fieldLength > pField->fieldLength) &&
						!fieldIsZero(pMsbBuffer, (fieldLength - pField->fieldLength)))
					/*lint +esym(960, 12.4) */
					{
						META_PRINT_TRACE_3( "Ignoring recognized field 0x%02x, length %u > %u.",
									  fieldHandle,
									  fieldLength,
									  pField->fieldLength);
						break;
					}
				/*
				  This field must be an integer.  Convert and copy it into the
				  structure, returning  error if this fails.
					  note: this block identical to the default block (below).
				 */
					else
					{
						status = MetaUtlMsbToInt(pMsbBuffer, fieldLength, pFieldValue, (unsigned int)pField->fieldLength);
						if (status != META_SUCCESS)
						{
							return(status);
						}
					}
					break;
				default:
					status = MetaUtlMsbToInt(pMsbBuffer, fieldLength, pFieldValue, (unsigned int)pField->fieldLength);
					if (status != META_SUCCESS)
					{
						return(status);
					}
				}
				break;
			}
			else
			{
				/*
					This block used for avoid violation of MISRA Required Rule 14.10:
					All 'if ... else if' shell terminate with 'else'.
				*/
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
#ifdef META_BUILD_LEGACY
META_STATUS MetaUtlMsbHeadToMsbLen  (XUCHAR				   *pMsbHead,
									 unsigned int			msbHeadSize,
									 unsigned int		   *pMsbLength)
{
	XUCHAR				   *pFieldLength;
	XUCHAR				   *pMsbHeadEnd;
	unsigned int			length;

	length = 0U;
	pFieldLength = pMsbHead + 1;
	pMsbHeadEnd = pMsbHead + msbHeadSize;

	/* The relational comparison below allowed, because it relation to the same array */
	/*lint -save -e946 */
	while (pFieldLength <= pMsbHeadEnd)
	/*lint +e946 */
	{
		length += *pFieldLength;
		pFieldLength += 2;
	}

	*pMsbLength = length;
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaUtlIntToMsb	(const void				   *pInt,
							 XUCHAR					   *pMsbBuffer,
							 unsigned int				length)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlIntToMsb");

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
		status = MetaUtlIntToMsb(&intHigh, pMsbBuffer, sizeof(intHigh));
		if (status != META_SUCCESS)
		{
			return(status);
		}
		pMsbBuffer	+= sizeof(intHigh);
		length		-= sizeof(intHigh);
		break;
	default:
		META_PRINT_FATAL_1( "invalid integer length %u!",
					  length);
		return(META_FAILURE);
	}

	/*
	  Now copy the integer into the string, starting from the *least* signficant
	  byte and from the *end* of the string.
	 */
	pMsbBuffer += length;
	while (length-- > 0U)
	{
		*(--pMsbBuffer)	= (XUCHAR) (intValue & 0xFFU);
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
	META_DEBUG_DEFINE_FUNC("MetaUtlMsbToInt");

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
			META_PRINT_FATAL_2( "Can't fit %u-byte MSB data into %u-byte integer!",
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
		status = MetaUtlMsbToInt(pMsbBuffer, (msbLength - sizeof(intValue)), &intHigh, sizeof(intHigh));
		if (status != META_SUCCESS)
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
	intValue = 0U;
	while (msbLength-- > 0U)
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
		META_PRINT_FATAL_1( "invalid integer length %u!",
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

	accumLength = 0U;

	while (headLength >= 2U)
	{
		/*
		  Retrieve the field handle and length from the MSB Header.
		 */
		fieldHandle = *(pHeadBuffer++);
		fieldLength = *(pHeadBuffer++);
		headLength -= 2U;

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
		while (*(++hex64) == '0')
		{ /* empty loop. According to Misra null statement must have line for himself */}
		--hex64;
	}

	return(hex64);
}

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
XULONG MetaUtlMsecSinceLast	(XULONG					   *pLastCallTime)
{
	XULONG						lastCallTime;

	lastCallTime	= *pLastCallTime;
	*pLastCallTime	= (XULONG) NDS_OS_Get_Time_In_Ticks();

	return(((*pLastCallTime - lastCallTime) * 1000U) / NDS_OS_Time_Tick_Per_Sec());
}
#endif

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

			if (messageLevel == META_MESSAGE_ALL)
			{
				status = printTrace2(numOfArgs, formatString, parm_ptrs);
			}
			else if (   messageLevel == META_MESSAGE_DEBUG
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
		|| (messageLevel == META_MESSAGE_NONE)	 )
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
#ifndef META_BUILD_LEGACY
	return META_SUCCESS;
#else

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
		|| (messageLevel == META_MESSAGE_NONE)	 )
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

#endif /* applied when META_BUILD_LEGACY is not used */
}
#endif /* #ifndef META_NON_DEBUG */

/*===========================================================================*/
void MetaUtlSetInvalidUI64 (XI64 *varToSet)
{

	*varToSet = metaInvalidVal;

}

/*===========================================================================*/
XBOOL MetaUtlTestInvalidUI64	(const XI64 *varToTest)
{

	if (XI64Equal(varToTest, &metaInvalidVal))
	{
		return(XTRUE);
	}
	else
	{
		return(XFALSE);
	}
}

/*===========================================================================*/
#ifdef HR20
META_STATUS MetaUtlGetAddrAct(const char   *pString,
							  char		   *pAddress,
							  char		   *pActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlGetAddrAct");

	char				   *pAddr;
	char				   *pAct;
	META_NET_PEER_ADDRESS	addr;
	META_NET_ACTIVITY		act;

	pAddr = strstr(pString, "nsl://");
	if (pAddr == NULL)
	{
		META_PRINT_DEBUG_1( "can not find address in string= %s",
					  pString);
		return META_FAIL_DATA_NOT_IN_BUFFER;
	}

	/*
	  -1 for removing \0 char
	*/
	pAddr += sizeof("nsl://") - 1U;
	strcpy(addr, pAddr);


	/* obtain activity */
	pAct = strstr(addr,":");
	if (pAct == NULL)
	{
		META_PRINT_FATAL_2( "failed to locate activity in string=%s (from=%s)",
					  &addr,
					  pString);
		return META_FAIL_DATA_NOT_IN_BUFFER;
	}

	pAct += 1;
	strcpy(act, pAct);

	pAct = strchr(addr, ':');
	if (pAct != NULL)
	{
		*pAct = '\0';
	}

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
	META_DEBUG_DEFINE_FUNC("MetaUtlGetPath");


	char				   *pLocalPath;

	pLocalPath = strstr(pString, "file://");
	if (pLocalPath == NULL)
	{
		META_PRINT_DEBUG_1( "can not find path in string= %s",
					  pString);
		return META_FAIL_DATA_NOT_IN_BUFFER;
	}

	/*
	  -1 for removing \0 char
	*/
	pLocalPath += sizeof("file://") - 1U;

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
	META_DEBUG_DEFINE_FUNC("MetaUtlGetDisplay");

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
META_STATUS MetaUtlParseUrl(const char  *url,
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
	/* The relational subtract below allowed, because it relation to the same array */
	/*lint -save -e946 */
	strncpy(value, pCh+1, pCh1 - pCh);
	/*lint +e946 */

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

	status = MetaUtlGetPlayContextOffset(contextHandle, &contextOff);
	if (status != META_SUCCESS)
	{
		return(status);
	}

	*pPlayType = PlayContextInfo[contextOff].playType;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaUtlFlushAll(void)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlFlushAll");

	META_STATUS 			metaStatus = META_SUCCESS;
	META_STATUS 			tempStatus;
	META_STATUS 			removeOperationStatus;
	META_TIME				lastTime;
	META_PACKET_NUM			lastPacket;
	META_ERROR_REASON		errorReason;
	META_CONTEXT_OFF		contextOffToFlush;


	contextOffToFlush = metaUtlGetNextContextToFlush();
	if(contextOffToFlush != INVALID_CONTEXT_OFFSET_TO_FLUSH)
	{
		if (META_ARE_FILES_USED_IN_REC(MasterContextInfo[contextOffToFlush].actionType))
		{

			tempStatus = MetaUtlAddActiveOperation(MasterContextInfo[contextOffToFlush].masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_FLUSH);

			/* the master context is valid and recording - flush it */
			if (tempStatus == META_SUCCESS)
			{
				tempStatus = MetaManFlushRecord(MasterContextInfo[contextOffToFlush].masterConHandle, XTRUE);
			}

			removeOperationStatus = MetaUtlRemoveActiveOperation(MasterContextInfo[contextOffToFlush].masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_FLUSH);
			if ((removeOperationStatus != META_SUCCESS) && (tempStatus == META_SUCCESS))
			{
				tempStatus = removeOperationStatus;
			}

			if (tempStatus != META_SUCCESS)
			{
				/* Get the last time and packet to pass to MetaReportRecordError*/
				metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(MasterContextInfo[contextOffToFlush].masterConHandle,
						&lastPacket,
						&lastTime);
				if (metaStatus != META_SUCCESS)
				{
					MetaUtlSetInvalidUI64(&lastTime);
					MetaUtlSetInvalidUI64(&lastPacket);
				}
				if (	(tempStatus == META_FAIL_DISK_READ)
					 ||	(tempStatus == META_FAIL_DISK_WRITE)
					 ||	(tempStatus == META_FAIL_DISK_OUT_OF_SPACE)
				   )
				{
					errorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
				}
				else
				{
					errorReason = META_ERROR_REASON_INTERNAL_FAILURE;
				}
				/* The return value of MetaReportRecordError is irrelevant,
				 * because the tempStatus will be returned any case */
				/*lint -save -e534 */
				MetaReportRecordError(
					MasterContextInfo[contextOffToFlush].masterConHandle,
										META_ERROR_CONTEXT_FAILURE,
										tempStatus,
										lastPacket,
										lastTime,
										errorReason
										);
				/*lint +e534 */

				/* remember last error, if any */
				metaStatus = tempStatus;
			}
		}
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1(
					 "returns status = %d",
					 metaStatus);
	}
	return (metaStatus);
}

#ifndef META_NON_DEBUG
/*===========================================================================*/
const char *MetaUtlStatusToString(int status)
{
	const char	*returnStatusString;

	/*meta_def status starts in 0 = META_SUCCESS*/
	if (status < META_STATUS_INT_BASE)
	{
		returnStatusString = getStringFromArray(status,
												metaDefStatusStrings,
												0,
												sizeof(metaDefStatusStrings) / sizeof(char*));
	}
	else if (status < META_STATUS_SRV_BASE)
	{
		/*meta_utl status starts in 0x100 = META_STATUS_INT_BASE*/
		returnStatusString = getStringFromArray(status,
												metaUtlStatusStrings,
												META_STATUS_INT_BASE,
												sizeof(metaUtlStatusStrings) / sizeof(char*));
	}
	else if (status < META_FAIL_DISK_READ)
	{
		/*meta_srv status starts in 0x200 = META_STATUS_SRV_BASE*/
		returnStatusString = getStringFromArray(status,
												metaSrvStatusStrings,
												META_STATUS_SRV_BASE,
												sizeof(metaSrvStatusStrings) / sizeof(char*));
	}
	else
	{
		/*meta_def_nds status starts in 0x300 = META_FAIL_DISK_READ*/
		returnStatusString = getStringFromArray(status,
												metaDefNdsStatusStrings,
												META_FAIL_DISK_READ,
												sizeof(metaDefNdsStatusStrings) / sizeof(char*));
	}

	return (returnStatusString);
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
const char *MetaUtlStateToString(META_CONTEXT_STATE state)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlStateToString");

	char		str[1];
	const char	*returnStateString;

	str[0]= '\0';

	if (   (state < META_STATE_INVALID)
		|| (state > META_STATE_LAST)
	   )
	{
		META_PRINT_ERROR_1(
					 "invalid state = %d",
					 state);

		returnStateString = str;
	}
	else
	{
		returnStateString = aMetaStatesStrings[state];
	}

	return(returnStateString);
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
const char *MetaUtlPrepareActivityToString(META_PREPARE_ACTIVITY prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlPrepareActivityToString");

	char		str[1];
	const char	*returnActivityString;

	str[0]= '\0';

	if (   (prepareActivity < META_PREPARE_ACTIVITY_UNDEF)
		|| (prepareActivity > META_PREPARE_ACTIVITY_LAST)
	   )
	{
		META_PRINT_ERROR_1(
					 "invalid activity = %d",
					 prepareActivity);

		returnActivityString = str;
	}
	else
	{
		returnActivityString = aMetaPrepareActivityStrings[prepareActivity];
	}

	return (returnActivityString);
}
#endif

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * metaUtlGetNextContextToFlush -- returns context offset to flush if needed
 *
 * This function is called to determine the next context offset that needs to be flushed.
 * MetaUtlFlushAll routine calls this routine when a timer has been reached..
 *
 * INPUTS
 *
 * OUTPUTS
 *		returns				A valid context offset if flush needed
 *							INVALID_CONTEXT_OFFSET_TO_FLUSH if no flash needed
 *
 ******************************************************************************/
static META_CONTEXT_OFF metaUtlGetNextContextToFlush()
{
	META_DEBUG_DEFINE_FUNC("metaUtlGetNextContextToFlush");

	META_STATUS				metaStatus;
	XULONG					currentTime;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT_OFF		contextOffToFlush = INVALID_CONTEXT_OFFSET_TO_FLUSH;
	XBOOL					bRecoverNextContextToFlush = XFALSE;

	/* NOTE: This is static variable, it is only initialized to 0 when the MDI loads, and then keeps
	it's value between the function calls. It is in fact a GLOBAL variable by nature, but is only
	recognized in the scope of this function */
	static META_CONTEXT_OFF	recoverContextOff = 0U;

	for(contextOff=0;contextOff<*PMaxContexts;contextOff++)
	{
		/*
		  Find out active record context, that has been flushed least recently
		*/
		if (	(MasterContextInfo[contextOff].masterConHandle != META_NULL_HANDLE)
			&&	(MasterContextInfo[contextOff].contextModes & META_RECORD_MODE)
			&&	(MasterContextInfo[contextOff].actionType & META_ACTION_TYPE_RECORD)
			&&	(MasterContextInfo[contextOff].recordState == META_RECORD_STATE_RUNNING)
			&&	((MasterContextInfo[contextOff].activeOperations & META_ACTIVE_OPERATION_TYPE_EXPORT) == 0U) /*not flushing an exported context in order not to disturb the export*/
		   )
		{
			if(MasterContextInfo[contextOff].lastFlushTimeSec  == INVALID_FLUSH_TIME_SEC)
			{
				/*
				  An invalid time has been entered(dut to system time failure), move to recover flushing mechanism.
				*/
				META_PRINT_TRACE_1("contextOff[%d] has invalid time",
									 contextOff);

				bRecoverNextContextToFlush = XTRUE;
				break;
			}

			if(contextOffToFlush == INVALID_CONTEXT_OFFSET_TO_FLUSH)
			{
				/*
				  first active recording context
				*/
				contextOffToFlush = contextOff;
			}
			else
			{
				if(MasterContextInfo[contextOffToFlush].lastFlushTimeSec > MasterContextInfo[contextOff].lastFlushTimeSec)
				{
					/*
					  Use the the least recent flushed context
					*/
					contextOffToFlush = contextOff;
				}
			}

			META_PRINT_TRACE_1("contextOffToFlush[%d]",
								 contextOffToFlush);
		}
	}

	if(bRecoverNextContextToFlush == XFALSE)
	{
		if(contextOffToFlush != INVALID_CONTEXT_OFFSET_TO_FLUSH)
		{
			/*
			  Update the recoverContextOff, to be used in case of recover flush mecanism
			*/
			recoverContextOff = contextOffToFlush;

			metaStatus = MetaMwGetTimeSec(&currentTime);
			if(		(metaStatus == META_SUCCESS)
				&&	(currentTime != INVALID_FLUSH_TIME_SEC)
			  )
			{
				/*
				  Flush the least recent flushed context if needed
				*/
				if((currentTime - MasterContextInfo[contextOffToFlush].lastFlushTimeSec) >= MIN_DIFF_FOR_FLUSH)
				{
					/*
					  MIN_DIFF_FOR_FLUSH has been elapsed from the last flush, flush it again.
					*/
					META_PRINT_TRACE_3("flush contextOff[%d] - currentTime[%d], contextOffsetTime[%d]",
										contextOffToFlush,
										MasterContextInfo[contextOffToFlush].lastFlushTimeSec,
										currentTime);

					MasterContextInfo[contextOffToFlush].lastFlushTimeSec = currentTime;
					INCREMENT_AND_WRAP_CYCLIC_COUNTER(recoverContextOff, *PMaxContexts);
				}
				else
				{
					/*
					  Not enough time elapsed from last flush. do nothing
					*/
					META_PRINT_TRACE_2("currentTime[%d], contextOffsetTime[%d], do nothing",
										currentTime,
										MasterContextInfo[contextOffToFlush].lastFlushTimeSec);
					contextOffToFlush = INVALID_CONTEXT_OFFSET_TO_FLUSH;
				}
			}
			else
			{
				META_PRINT_ERROR_0("MetaMwGetTimeSec failed");
				/*
				  System time failure, move to recover flushing mechanism.
				*/
				bRecoverNextContextToFlush = XTRUE;
			}
		}
	}

	if(bRecoverNextContextToFlush == XTRUE)
	{
		if (	(MasterContextInfo[recoverContextOff].masterConHandle != META_NULL_HANDLE)
			&&	(MasterContextInfo[recoverContextOff].contextModes & META_RECORD_MODE)
			&&	(MasterContextInfo[recoverContextOff].actionType & META_ACTION_TYPE_RECORD)
			&&	(MasterContextInfo[recoverContextOff].recordState == META_RECORD_STATE_RUNNING)
		   )
		{
			contextOffToFlush = recoverContextOff;
		}
		else
		{
			contextOffToFlush = INVALID_CONTEXT_OFFSET_TO_FLUSH;
		}

		/*
		  Increment recover context offset to the next entry
		*/
		INCREMENT_AND_WRAP_CYCLIC_COUNTER(recoverContextOff, *PMaxContexts);

		META_PRINT_TRACE_1("recoverContextOff[%d]",
						 	recoverContextOff);
	}

	META_PRINT_TRACE_1("contextOffToFlush[%d]",
					 	contextOffToFlush);

	return contextOffToFlush;
}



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

	while (fieldLength-- > 0U)
	{
		if (*(pField++) != (XUCHAR)'\0')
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
	META_DEBUG_DEFINE_FUNC("getContextOffsetForRealeseSem");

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
		META_PRINT_ERROR_1( "Invalid context handle 0x%lx!",
					  contextHandle);
		return(META_FAIL_INVALID_CONTEXT);
	 }

	 if (MasterContextInfo[contextOff].masterConHandle == META_NULL_HANDLE)
	 {
		META_PRINT_DEBUG_1("release semaphore when context handle has already been dealocated. contextHandle = %lu\n",
					  contextHandle);
	 }

	 /*
	   The entry is as it should be, so return the Offset.
	  */
	*pContextOff = contextOff;
	return(META_SUCCESS);
}


/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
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
	META_DEBUG_DEFINE_FUNC("getNumOfArgs");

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
		XDEBUG_ERR1_0("too many arguments in formatString, setting numOfArgs to 10");
		(*numOfArgs) = 10;
	}
	return(META_SUCCESS);
}
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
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
	META_DEBUG_DEFINE_FUNC("printErr1");

 	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;
	switch(numOfArgs)
	{
		case 0:
			XDEBUG_ERR1_0(format);
			break;
		case 1:
			XDEBUG_ERR1_1(format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_ERR1_2(format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_ERR1_3(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_ERR1_4(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_ERR1_5(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_ERR1_6(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_ERR1_7(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_ERR1_8(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_ERR1_9(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_ERR1_10(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								  parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARN1_1(" too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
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
	META_DEBUG_DEFINE_FUNC("printErr2");

 	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;
	switch(numOfArgs)
	{
		case 0:
			XDEBUG_ERR2_0(format);
			break;
		case 1:
			XDEBUG_ERR2_1(format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_ERR2_2(format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_ERR2_3(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_ERR2_4(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_ERR2_5(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_ERR2_6(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_ERR2_7(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_ERR2_8(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_ERR2_9(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_ERR2_10(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								  parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARN1_1("too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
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
	META_DEBUG_DEFINE_FUNC("printWarn1");

 	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;
	switch(numOfArgs)
	{
		case 0:
			XDEBUG_WARN1_0(format);
			break;
		case 1:
			XDEBUG_WARN1_1(format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_WARN1_2(format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_WARN1_3(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_WARN1_4(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_WARN1_5(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_WARN1_6(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_WARN1_7(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_WARN1_8(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_WARN1_9(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								 parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_WARN1_10(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								  parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARN1_1("too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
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
	META_DEBUG_DEFINE_FUNC("printTrace1");

 	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_TRACE1_0(format);
			break;
		case 1:
			XDEBUG_TRACE1_1(format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_TRACE1_2(format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_TRACE1_3(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_TRACE1_4(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_TRACE1_5(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_TRACE1_6(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_TRACE1_7(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_TRACE1_8(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_TRACE1_9(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_TRACE1_10(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARN1_1("too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif

/* for XDEBUG API */
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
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
	META_DEBUG_DEFINE_FUNC("printTrace2");

 	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_TRACE2_0(format);
			break;
		case 1:
			XDEBUG_TRACE2_1(format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_TRACE2_2(format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_TRACE2_3(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_TRACE2_4(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_TRACE2_5(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_TRACE2_6(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_TRACE2_7(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_TRACE2_8(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_TRACE2_9(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_TRACE2_10(format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARN1_1("too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif
#endif

#ifdef META_BUILD_LEGACY
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)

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
	META_DEBUG_DEFINE_FUNC("printTrace1SD");

 	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_FLD_LOG_0(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format);
			break;
		case 1:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_FLD_LOG_2(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_FLD_LOG_3(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_FLD_LOG_4(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_FLD_LOG_5(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_FLD_LOG_6(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_FLD_LOG_7(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_FLD_LOG_8(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_FLD_LOG_9(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_FLD_LOG_10(XDEBUG_LEVEL_LOW_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARN1_1("too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif
#endif

#ifdef META_BUILD_LEGACY
#if ((defined XDEBUG_FLD_COMPILE_LEVEL)||(defined XDEBUG_LAB_COMPILE_LEVEL)) && (!defined META_NON_DEBUG)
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
	META_DEBUG_DEFINE_FUNC("printTrace2SD");

 	char *format;

	/*
	  XDEBUG API expects char * and not const char *.
     */
	format = (char*)formatString;

	switch(numOfArgs)
	{
		case 0:
			XDEBUG_LAB_LOG_0(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format);
			break;
		case 1:
			XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0]);
			break;
		case 2:
			XDEBUG_LAB_LOG_2(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1]);
			break;
		case 3:
			XDEBUG_LAB_LOG_3(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2]);
			break;
		case 4:
			XDEBUG_LAB_LOG_4(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3]);
			break;
		case 5:
			XDEBUG_LAB_LOG_5(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4]);
			break;
		case 6:
			XDEBUG_LAB_LOG_6(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5]);
			break;
		case 7:
			XDEBUG_LAB_LOG_7(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6]);
			break;
		case 8:
			XDEBUG_LAB_LOG_8(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7]);
			break;
		case 9:
			XDEBUG_LAB_LOG_9(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
								   parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8]);
			break;
		case 10:
			XDEBUG_LAB_LOG_10(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, format,parm_ptrs[0],parm_ptrs[1],parm_ptrs[2],parm_ptrs[3],parm_ptrs[4],
									parm_ptrs[5],parm_ptrs[6],parm_ptrs[7],parm_ptrs[8],parm_ptrs[9]);
			break;
		default:
			XDEBUG_WARN1_1("too many arguments %d", numOfArgs);
			break;
	}

	return(META_SUCCESS);
}
#endif
#endif
#endif

#ifndef META_NON_DEBUG
XLONG MetaUtlGetHighFromXi64(const XI64 *xi64Val)
{
	XLONG	high;
	XULONG	low;

	XI64GetLong(xi64Val, &high, &low);

	return (high);
}
#endif

#ifndef META_NON_DEBUG
XULONG MetaUtlGetLowFromXi64(const XI64 *xi64Val)
{
	XLONG	high;
	XULONG	low;

	XI64GetLong(xi64Val, &high, &low);

	return (low);
}
#endif

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
void MetaUtlStat	(int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaUtlStat");

	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			contextHandle;

	META_PRINT_DEBUG_1( "%s", helloString);

	/*
	  Print all valid Master Context Handles.
	 */
	for (contextOff = 0U; contextOff < *PMaxContexts; contextOff++)
	{
		contextHandle = MasterContextInfo[contextOff].masterConHandle;
		if (contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_5( "Master Context 0x%lx active for %s%s playback counter %u play handle 0x%lx.",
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
	for (contextOff = 0U; contextOff < *PMaxContexts; contextOff++)
	{
		contextHandle = PlayContextInfo[contextOff].playConHandle;
		if (contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_3( "Play Context 0x%lx type %d active associated with master handle 0x%lx.",
						  contextHandle,
						  PlayContextInfo[contextOff].playType,
						  PlayContextInfo[contextOff].masterConHandle);
		}
	}
}

#ifndef META_NON_DEBUG
/*===========================================================================*/
const char *getStringFromArray(int valueOffset, const char *stringsArray[], int arrayBase, int arrayLen)
{
	META_DEBUG_DEFINE_FUNC("getStringFromArray");

	const char		*returnStatusString;
	int				actualOffset;
	META_STATUS		metaStatus;

	metaStatus 		= META_SUCCESS;
	actualOffset 	= valueOffset - arrayBase;

	/*
		NOTE: arrayLen must be passed as a parameter to here.

		Originally, it was declared here and calculated as:
		arrayLen = sizeof(stringsArray) / sizeof(char*);
		But since here stringsArray is a pointer to a string, its sizeof
		was the same as doing sizeof(char *), and arrayLen always
		ended up as 1.
		In the calling function, where the actual named array is used,
		the sizeof works as expected and gives the number of items
		in the array.
	*/

	if ((actualOffset < 0) || (actualOffset >= arrayLen))
	{
		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		returnStatusString = stringsArray[actualOffset];
	}
	else
	{
		returnStatusString = "unknownString";
		META_PRINT_ERROR_3(	"can not find the string for offset %d, the array length"
							"is %d, and the array base is %d",
							valueOffset,
							arrayLen,
							arrayBase);
	}

	return (returnStatusString);
}
#endif

