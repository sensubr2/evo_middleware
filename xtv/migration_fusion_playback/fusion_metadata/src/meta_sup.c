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

#include <stddef.h>
#include <string.h>
#include <stdio.h>

#if (!defined META_BUILD_MHA) || (defined META_BUILD_CUNIT)
#include "porting.h"
#else
#include "MHA_porting.h"
#endif

#include "meta_def_nds.h"
#ifdef META_MFS_PLATFORM
#include "meta_mfs_int.h"
#endif
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_buf.h"
#include "meta_ind.h"
#include "meta_var.h"
#include "meta_man.h"
#include "meta_sup.h"
#include "meta_rsp.h"
#include "meta_sri.h"
#include "meta_alm.h"
#include "meta_mit.h"
#include "meta_fil.h"
#include "meta_prp.h" /* for MetaGetContext */
#include "meta_mem.h"
#include "meta_params.h"
#ifdef META_BUILD_MHA
#include "meta_clone.h"
#include "meta_clone_int.h"
#endif

#include "mil_debug_api.h"	/* for Milestones debug */
#include "mil_xtv_mdi_milestones.h"	/* for Milestones debug */

#if defined(META_MFS_PLATFORM) && defined(META_BUILD_FUSION)
#include "systemlocator.h"
#endif

#ifdef META_BUILD_FUSION
#include "msm_indexer_int.h"
#endif

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_sup.c"
static const char *helloString		= FILE_NAME;
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_SUP_FILE_ID, "META_SUP");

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

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Aharon Rozenhaus, and may be changed in the future as needed.
 */
#define TASK_PRIORITY			NDS_OS_PRIORITY_08
#ifdef META_FOXTEL_IQ2
#define TASK_STACK_SIZE			20000
#else
#define TASK_STACK_SIZE			24000
#endif
#define TASK_QUEUE_LENGTH		100

/*
  Define the maximum number of Open/Close notification functions, and of
  Playback event notification functions.
 */
#define MAX_START_STOP_NOTIFY	15
#define MAX_PLAY_NOTIFY			3
#define MAX_RECORD_NOTIFY		3

#define META_INDEX_ENTRY_DIFF_TO_RECORD	300U

#define MAX_TRUNCATE_NOTIFY_FUNCS 5

#ifndef META_BUILD_HN_CLIENT

/*
  When appending to an MBLOCK, we want to append a certain
  amount before the next refresh occurs.  This is to prevent a case
  where the MBLOCK before the append was full, and the beginning of
  the append will cause a refresh right away.  The following constant
  defines the minimal amount of time (in milli) that the append should
  write to the current mblock before refreshing (if necessary).
*/
#define MINIMAL_DURATION_OF_APPEND_TO_MBLOCK		60000
#endif	/*META_BUILD_HN_CLIENT*/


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
		MSG_BUFFER_ASSIGN_NOTIFY,
		MSG_TERM_NOTIFY,
		MSG_REPORT_PACKET,
		MSG_REQUEST_RANGE,
		MSG_SET_PLAY_RANGE_MODE,
		MSG_ADVISE_RANGE,
		MSG_REPORT_SPEED,
		MSG_GET_PMT_ONLY,
		MSG_FLUSH_ALL,
		MSG_PREPARE_RECORD,
		MSG_RUN_RECORD,
		MSG_STOP_RECORD,
		MSG_FREE_RECORD,
		MSG_PREPARE_PLAY,
		MSG_RUN_PLAY,
		MSG_STOP_PLAY,
		MSG_FREE_PLAY,
		MSG_MBLOCK_REFRESH,
		MSG_GENERAL_NOTIFY
	}							msgId;
	META_CONTEXT				contextHandle;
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
			META_VARIABLE				variableHandle;
			META_FN_BUF_CHANGED_NOTIFY	fnBufferNotify;
		}							notifyBuffer;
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
		struct
		{
			char						pmtVarName[MAX_VAR_NAME];
		META_PACKET_NUM              pmtReqPkt;
		}				getPmtMsg;
		struct
		{
			META_FN_GENERAL_NOTIFY	fnGeneralNotify;
			XULONG					cookie;
		}notifyGeneral;
		META_PREPARE_ACTIVITY		prepareActivity;
	}							perMsgData;
} TASK_MSG;

typedef enum _META_SUP_STATE
{
	META_SUP_STATE_OPEN,  /* This must be 0 as it is an entry to an array */
	META_SUP_STATE_PREPARE,
	META_SUP_STATE_RUN,
	META_SUP_STATE_STOP,
	META_SUP_STATE_FREE,
	META_SUP_STATE_CLOSE,
	META_SUP_STATE_LAST
} META_SUP_STATE;


typedef struct _SUP_MASTER_CONTEXT
{
	META_CONTEXT			masterConHandle;
	XCONNECTION			connectionHandle;		/* Xconnection */
	XBOOL				shouldCallNotifyFunc;	/* needed because there is no invalid value for XCONNECTION */
	unsigned int			recordAttachCount;
	META_FN_RECORD_START_NOTIFY	fnRecordStartNotify;
	META_FN_RECORD_STOP_NOTIFY	fnRecordStopNotify;		/* This function is called when the descriptor is released and
														   NOT necessarily as a result of the call to MetaSupCloseRecord */
	META_FN_ERROR_NOTIFY		fnRecordErrorNotify;
	META_ERROR_REASON		lastError;
	int				callbackCount[META_SUP_STATE_LAST];
	META_STATUS			syncStatus[META_SUP_STATE_LAST];
	META_STATUS			asyncStatus[META_SUP_STATE_LAST];
    META_ERROR_TYPE			errorType;
    META_PACKET_NUM			packetNumber;
	META_TIME			packetTime;
	XBOOL				bSyncNotificationsDone[META_SUP_STATE_LAST];
	XBOOL				bRecordRunning;
	int				numCallbacksToWaitForOnError[META_SUP_STATE_LAST];
	int				numKipulCallbacksToWaitForOnError;
	META_FN_STATE_NOTIFY		recordStateNotify;
	XBOOL						bGotRaspEvent;
	XBOOL						bDoneWithAsyncKipulIfNeeded;
	XBOOL						bDoingKipul;
   	XBOOL						bRefreshTimerRepeating;
	unsigned int				packetSize;
} SUP_MASTER_CONTEXT;

typedef struct _SUP_PLAY_CONTEXT
{
	META_CONTEXT				playConHandle;
	XCONNECTION					connectionHandle;		/* Xconnection */
	XBOOL						shouldCallNotifyFunc;	/* needed because there is no invalid value for XCONNECTION */
	unsigned int				playAttachCount;
	META_FN_ERROR_NOTIFY		fnPlaybackErrorNotify;
	META_FN_RANGE_NOTIFY		fnPlaybackRangeNotify;
	META_FN_PLAY_STOP_NOTIFY	fnPlayStopNotify;		/* This function is called when the descriptor is released and
														NOT necessarily as a result of the call to MetaSupClosePlayback */
	int							callbackCount[META_SUP_STATE_LAST];
	META_STATUS					syncStatus[META_SUP_STATE_LAST];
	META_STATUS					asyncStatus[META_SUP_STATE_LAST];
    META_ERROR_TYPE				errorType;
	META_PACKET_NUM				currentPacket;
	META_TIME					currentTime;
	META_PLAYBACK_RANGE_MODE	rangeMode;
	XBOOL						isRangeReported;
	XBOOL						bSyncNotificationsDone[META_SUP_STATE_LAST];
	int							numCallbacksToWaitForOnError[META_SUP_STATE_LAST];
	int							numKipulCallbacksToWaitForOnError;
	META_FN_STATE_NOTIFY		playStateNotify;
	XBOOL						bDoneWithAsyncKipulIfNeeded;
	XBOOL						bDoingKipul;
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

static META_STATUS handleOpenRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime);

static META_STATUS handlePrepareRecordNotify	(META_CONTEXT			masterConHandle,
												 META_STATUS			status,
												 META_ERROR_TYPE		errorType,
												 META_PACKET_NUM		packetNumber,
												 META_TIME				packetTime);

static META_STATUS handleRunRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime);

static META_STATUS handleRunningRecordNotify	(META_CONTEXT			masterConHandle,
												 META_STATUS			status,
												 META_ERROR_TYPE		errorType,
												 META_PACKET_NUM		packetNumber,
												 META_TIME				packetTime);

static META_STATUS handleStopRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime);

static META_STATUS handleFreeRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime);

static META_STATUS handleCloseRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime);

#if 0
/* never  used */
static META_STATUS handleOpenPlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType);
#endif

#if 0
/* never  used */
static META_STATUS handlePreparePlayNotify	(META_CONTEXT			playConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType);
#endif

#if 0
/* never  used */
static META_STATUS handleRunPlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType);
#endif

#if 0
/* never  used */
static META_STATUS handleRunningPlayNotify	(META_CONTEXT			playConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType);
#endif

#if 0
/* never  used */
static META_STATUS handleStopPlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType);
#endif

#if 0
/* never  used */
static META_STATUS handleFreePlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType);
#endif

#if 0
/* never  used */
static META_STATUS handleClosePlayNotify	(META_CONTEXT			playConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType);
#endif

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

static META_STATUS mblockRefresh(META_CONTEXT masterConHandle);

static META_STATUS canOpenDirForActionType(	META_FILE_DIR				directoryHandle,
											META_ACTION_TYPE			actionType,
											XBOOL						*pBCanOpenDir,
											META_CONTEXT			   *pMasterConHandle);

static META_STATUS attachRecordData	(META_FILE_DIR				directoryHandle,
								 META_ACTION_TYPE			actionType,
								 META_PACKET_NUM 		    appendOffset,
								 META_CONTEXT			   *pMasterConHandle);

static META_STATUS freeRecordOpenIndex	(META_CONTEXT				masterConHandle);

static META_STATUS freeRecordConfigRasp	(META_CONTEXT				masterConHandle);

#ifdef META_BUILD_MHA
static META_STATUS calcAbsTimeForConvertTimeByCfileDirName(char				*cFileDirName,
														   META_CONTEXT		playConHandle,
														   int				timeOrigin,
														   META_TIME		timeOffset,
														   META_TIME		*pAbsTime);
#endif

static META_STATUS calcPacketAndTimeForConvertTime (META_CONTEXT		playConHandle,
													META_TIME			absoluteTime,
													META_TIME			*pNewTime,
													META_PACKET_NUM		*pPacketNumber);

/******************** MODULE-LEVEL DATA ***************************************/

static const STB_RECORD_PARAMS		   *pStandardRecordParams;
static const STB_RECORD_PARAMS		   *pStandardPDLParams;
static const STB_PLAY_PARAMS		   *pStandardPlayParams;
static const STB_PLAY_PARAMS		   *pStandardClearPlayParams;

static META_OS_PROCESS_HANDLE		playPositionProcessHandle;

static META_REC_STATE_NOTIFY_FUNCS *afnRecordStateNotifyFunction[MAX_START_STOP_NOTIFY];
static int							numRecordStateNotifyFunctions		= 0;
static META_REC_RUNNING_NOTIFY_FUNCS *afnRecordRunningNotifyFunction[MAX_START_STOP_NOTIFY];
static int							numRecordRunningNotifyFunctions		= 0;
static int							recordCallbackCount[META_SUP_STATE_LAST];

static META_PLAY_STATE_NOTIFY_FUNCS	   *afnPlayStateNotifyFunction[MAX_START_STOP_NOTIFY];
static int								numPlayStateNotifyFunctions		= 0;
static int								playCallbackCount[META_SUP_STATE_LAST];

#ifdef HR20
static META_FN_MIN_JUMP_HANDLER		MinJumpHandlerFunction			= NULL;
static META_FN_POL_BY_PACKET_NUM	PolByPacketNumHandlerFunction	= NULL;
#endif
#if  (!defined META_BUILD_HN_CLIENT) && (defined HR20)
static META_FN_CONVERT_HANDLER		ConvertHandlerFunction			= NULL;
static META_FN_CONVERT_END			ConvertEndFunction				= NULL;
static META_FN_CONVERT_PROG			ConvertProgressFunction			= NULL;
#endif

static META_PLAY_NOTIFY_FUNCS	   *aActivePlayNotifyFunctions[MAX_PLAY_NOTIFY];
static int							numActivePlayNotifyFunctions		= 0;
#if  (!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
static META_RECORD_NOTIFY_FUNCS	   *aActiveRecordNotifyFunctions[MAX_RECORD_NOTIFY];
static int							numActiveRecordNotifyFunctions	= 0;
#endif

static SUP_MASTER_CONTEXT		*ContextMasterDesc;
static SUP_PLAY_CONTEXT			*ContextPlayDesc;
static XULONG					*PMaxContexts;

static META_FN_TRUNCATE_NOTIFY		fnTruncateNotifyFunction[MAX_TRUNCATE_NOTIFY_FUNCS];
static META_FN_GC_NOTIFY			fnGcNotifyFunction				= NULL;
static META_FN_DELETE_FILES_NOTIFY	fnDeleteFilesNotifyFunction		= NULL;

/*
  The data relevant for termination.
 */
static TERM_DESC		termDescriptor;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaSupportInit	(const STB_RECORD_PARAMS			   *pStbStdRecordParams,
							 const STB_RECORD_PARAMS               *pStbStdPDLParams,
							 const STB_PLAY_PARAMS				   *pStbStdPlayParams,
							 const STB_PLAY_PARAMS				   *pStbStdClearPlayParams)
{
	META_DEBUG_DEFINE_FUNC("MetaSupportInit");
	META_STATUS					metaStatus;
	int							osStatus;
	int							i;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for ContextRecordDesc, ContextPlayDesc and SessionDesc.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(SUP_MASTER_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(SUP_MASTER_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(SUP_MASTER_CONTEXT), (*PMaxContexts * sizeof(SUP_MASTER_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(SUP_PLAY_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(SUP_PLAY_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(SUP_PLAY_CONTEXT), (*PMaxContexts * sizeof(SUP_PLAY_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	pStandardRecordParams	= pStbStdRecordParams;
	pStandardPDLParams		= pStbStdPDLParams;
	pStandardPlayParams 	= pStbStdPlayParams;
	pStandardClearPlayParams= pStbStdClearPlayParams;

	for (i = 0; i < META_SUP_STATE_LAST; i++)
	{
		recordCallbackCount[i] = 0;
		playCallbackCount[i]	= 0;
	}

	for (i = 0; i < MAX_TRUNCATE_NOTIFY_FUNCS; i++)
	{
		fnTruncateNotifyFunction[i] = NULL;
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
		META_PRINT_FATAL_1( "NDS_OS_CreateProcess returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}

META_EXIT_POINT:
	termDescriptor.fnTermNotify = NULL;
	termDescriptor.pNotifyData	= NULL;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaSupportShutdown(void)
{
	META_DEBUG_DEFINE_FUNC("MetaSupportShutdown");

	META_STATUS metaStatus;
	META_STATUS metaManStatus;

	metaStatus = META_SUCCESS;

#if 0
	if(NDS_OS_KillProcess(playPositionProcessHandle) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_0( "NDS_OS_KillProcess failed");
		metaStatus = META_FAILURE;
	}

	metaManStatus = MetaManShutdown();
	if (metaManStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "MetaManShutdown returned status %d!", metaManStatus);
		metaStatus = metaManStatus;
	}
#else
    META_PRINT_ERROR_1("FUSION MIGRATION: %s not supported\n",__func__);
#endif

	return metaStatus;
}
/*===========================================================================*/
META_STATUS MetaSupportSecondInit (void)
{
	META_DEBUG_DEFINE_FUNC("MetaSupportSecondInit");

	META_STATUS 		metaStatus;
	unsigned int		i;
	unsigned int		j;

	/*	  Allocate and initialize the ContextMasterDesc and ContextPlayDesc.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(SUP_MASTER_CONTEXT)), META_NULL_HANDLE, (void **) &ContextMasterDesc);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(SUP_PLAY_CONTEXT)), META_NULL_HANDLE, (void **) &ContextPlayDesc);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for (i = 0; i < *PMaxContexts; i++)
	{
		ContextMasterDesc[i].masterConHandle		= META_NULL_HANDLE;
		ContextMasterDesc[i].recordAttachCount		= 0;
		ContextMasterDesc[i].fnRecordStartNotify	= NULL;
		ContextMasterDesc[i].fnRecordStopNotify		= NULL;
		ContextMasterDesc[i].lastError				= META_ERROR_REASON_NO_ERROR;
		ContextMasterDesc[i].fnRecordErrorNotify	= NULL;
		ContextMasterDesc[i].errorType				= META_ERROR_CONTEXT_FAILURE;
		ContextMasterDesc[i].recordStateNotify		= NULL;
		ContextMasterDesc[i].bDoingKipul			= XFALSE;
		ContextMasterDesc[i].bDoneWithAsyncKipulIfNeeded	= XTRUE;
		ContextMasterDesc[i].packetSize				= 0U;
		XI64SetLong(&(ContextMasterDesc[i].packetNumber),0,0);
		XI64SetLong(&(ContextMasterDesc[i].packetTime),0,0);

		for (j=0; j<META_SUP_STATE_LAST; j++)
		{
			ContextMasterDesc[i].callbackCount[j]			= 0;
			ContextMasterDesc[i].bSyncNotificationsDone[j]	= XFALSE;
			ContextMasterDesc[i].syncStatus[j]				= META_SUCCESS;
			ContextMasterDesc[i].asyncStatus[j]				= META_SUCCESS;
			ContextPlayDesc[i].callbackCount[j]				= 0;
			ContextPlayDesc[i].bSyncNotificationsDone[j]	= XFALSE;
			ContextPlayDesc[i].syncStatus[j]				= META_SUCCESS;
			ContextPlayDesc[i].asyncStatus[j]				= META_SUCCESS;
		}

		ContextPlayDesc[i].playConHandle			= META_NULL_HANDLE;
		ContextPlayDesc[i].playAttachCount			= 0;
		ContextPlayDesc[i].fnPlaybackErrorNotify	= NULL;
		ContextPlayDesc[i].fnPlaybackRangeNotify	= NULL;
		ContextPlayDesc[i].playStateNotify			= NULL;
		ContextPlayDesc[i].fnPlayStopNotify			= NULL;
		ContextPlayDesc[i].bDoingKipul				= XFALSE;
		ContextPlayDesc[i].bDoneWithAsyncKipulIfNeeded	= XTRUE;
	}

	metaStatus = MetaManSecondInit();
	META_GO_WARN_2(metaStatus == META_SUCCESS,"MetaManSecondInit failed status=%s [%d]", MetaUtlStatusToString(metaStatus), metaStatus);

META_EXIT_POINT:
	return (metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaRegAppRecordNotify	(META_REC_STATE_NOTIFY_FUNCS		*pRecordNotifyFuncs)
{
	META_DEBUG_DEFINE_FUNC("MetaRegAppRecordNotify");
	/*
	  If an Open Record Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (pRecordNotifyFuncs != NULL)
	{
		if (numRecordStateNotifyFunctions >= MAX_START_STOP_NOTIFY)
		{
			META_PRINT_FATAL_1( "Can't register open notification %u!",
						  numRecordStateNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnRecordStateNotifyFunction[numRecordStateNotifyFunctions++] = pRecordNotifyFuncs;

		if (pRecordNotifyFuncs->bWaitForCallback == XTRUE)
		{
			/* add saving if we should wait for callback*/
			if (pRecordNotifyFuncs->fnOpenRecordNotify != NULL)
			{
				recordCallbackCount[META_SUP_STATE_OPEN]++;
			}
			if (pRecordNotifyFuncs->fnPrepareRecordNotify != NULL)
			{
				recordCallbackCount[META_SUP_STATE_PREPARE]++;
			}
			if (pRecordNotifyFuncs->fnRunRecordNotify != NULL)
			{
				recordCallbackCount[META_SUP_STATE_RUN]++;
			}
			if (pRecordNotifyFuncs->fnStopNotify != NULL)
		{
				recordCallbackCount[META_SUP_STATE_STOP]++;
			}
			if (pRecordNotifyFuncs->fnFreeNotify != NULL)
			{
				recordCallbackCount[META_SUP_STATE_FREE]++;
			}
			if (pRecordNotifyFuncs->fnCloseNotify != NULL)
			{
				recordCallbackCount[META_SUP_STATE_CLOSE]++;
			}
		}
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaRegAppRecordRunningNotify	(META_REC_RUNNING_NOTIFY_FUNCS	*pRecordRunningNotifyFunc)
{
	META_DEBUG_DEFINE_FUNC("MetaRegAppRecordRunningNotify");

	/*
	  If a Record Running Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (pRecordRunningNotifyFunc != NULL)
	{
		if (numRecordRunningNotifyFunctions >= MAX_START_STOP_NOTIFY)
		{
			META_PRINT_FATAL_1( "Can't register  notification %u!",
						  numRecordRunningNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnRecordRunningNotifyFunction[numRecordRunningNotifyFunctions++] = pRecordRunningNotifyFunc;
	}

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaRegAppPlayNotify	(META_PLAY_STATE_NOTIFY_FUNCS		*pPlayNotifyFuncs)
{
	META_DEBUG_DEFINE_FUNC("MetaRegAppPlayNotify");
	/*
	  If an Open Play Notify function was specified, save it, unless there's no room
	  for another.
	 */
	if (pPlayNotifyFuncs != NULL)
	{
		if (numPlayStateNotifyFunctions >= MAX_START_STOP_NOTIFY)
		{
			META_PRINT_FATAL_1( "Can't register open notification %u!",
						  numPlayStateNotifyFunctions);
			return(META_FAIL_TOOMANY_NOTIFY_REG);
		}
		afnPlayStateNotifyFunction[numPlayStateNotifyFunctions++] = pPlayNotifyFuncs;
		if (pPlayNotifyFuncs->bWaitForCallback == XTRUE)
			{
			if (pPlayNotifyFuncs->fnOpenPlayNotify != NULL)
			{
				playCallbackCount[META_SUP_STATE_OPEN]++;
			}
			if (pPlayNotifyFuncs->fnPreparePlayNotify != NULL)
			{
				playCallbackCount[META_SUP_STATE_PREPARE]++;
			}
			if (pPlayNotifyFuncs->fnRunPlayNotify != NULL)
			{
				playCallbackCount[META_SUP_STATE_RUN]++;
			}
			if (pPlayNotifyFuncs->fnStopNotify != NULL)
			{
				playCallbackCount[META_SUP_STATE_STOP]++;
			}
			if (pPlayNotifyFuncs->fnFreeNotify != NULL)
			{
				playCallbackCount[META_SUP_STATE_FREE]++;
			}
			if (pPlayNotifyFuncs->fnCloseNotify != NULL)
			{
				playCallbackCount[META_SUP_STATE_CLOSE]++;
			}
		}
	}

	return(META_SUCCESS);
}

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaRegConvertHandler	(META_FN_CONVERT_HANDLER	fnConvertHandler)
{
	META_DEBUG_DEFINE_FUNC("MetaRegConvertHandler");

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (ConvertHandlerFunction != NULL)
	{
		META_PRINT_FATAL_0( "Function already registered!");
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
	META_DEBUG_DEFINE_FUNC("MetaRegMinJumpHandler");
	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (MinJumpHandlerFunction != NULL)
	{
		META_PRINT_FATAL_0( "Function already registered!");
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
	META_DEBUG_DEFINE_FUNC("MetaRegGetPolByPacketNumHandler");

	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (PolByPacketNumHandlerFunction != NULL)
	{
		META_PRINT_FATAL_0( "Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	PolByPacketNumHandlerFunction = fnPolByPacketNumHandler;
	return(META_SUCCESS);
}
#endif

#if (!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaRegPlayNotify	(META_PLAY_NOTIFY_FUNCS	   *pPlayNotifyFuncs)
{
	META_DEBUG_DEFINE_FUNC("MetaRegPlayNotify");

	if (numActivePlayNotifyFunctions >= MAX_PLAY_NOTIFY)
	{
		META_PRINT_FATAL_1( "Can't register play notification %u!",
					  numActivePlayNotifyFunctions);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aActivePlayNotifyFunctions[numActivePlayNotifyFunctions++] = pPlayNotifyFuncs;

	return(META_SUCCESS);
}
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaRegRecordNotify	(META_RECORD_NOTIFY_FUNCS	   *pRecordNotifyFuncs)
{
	META_DEBUG_DEFINE_FUNC("MetaRegRecordNotify");

	if (numActiveRecordNotifyFunctions >= MAX_RECORD_NOTIFY)
	{
		META_PRINT_FATAL_1( "Can't register play notification %u!",
					  numActiveRecordNotifyFunctions);
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aActiveRecordNotifyFunctions[numActiveRecordNotifyFunctions++] = pRecordNotifyFuncs;

	return(META_SUCCESS);
}
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSupRegTermNotify	(META_FN_TERM_NOTIFY	fnTermNotify,
									 void				   *pNotifyData)
{
	META_DEBUG_DEFINE_FUNC("MetaSupRegTermNotify");
	int						osStatus;
	TASK_MSG				taskMsg;
	META_CONTROL_STATE		state;

	/*
	  If this function is called when a termination notify function is pending,
	  this is an error.
    */
	if(termDescriptor.fnTermNotify != NULL)
	{
		META_PRINT_FATAL_0( "Calling MetaSupSetTermNotify for a second time!");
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
	if ((osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, &taskMsg, sizeof(taskMsg))) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1( "NDS_OS_Send_MessageEx returned status %d!",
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
#endif
/*===========================================================================*/
META_STATUS MetaSupAsyncGeneral (
			META_FN_GENERAL_NOTIFY		fnGeneralNotify,
			XULONG						cookie)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncGeneral");
	/*
	TODO: add the function prototype to the h file.
	*/
	int						osStatus;
	TASK_MSG				taskMsg;

	taskMsg.perMsgData.notifyGeneral.fnGeneralNotify = fnGeneralNotify;
	taskMsg.perMsgData.notifyGeneral.cookie = cookie;
	taskMsg.msgId = MSG_GENERAL_NOTIFY;

	/*
	Now send the message to the Task, for it to process the request.
	*/
	if ((osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, &taskMsg, sizeof(taskMsg))) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1(
			"NDS_OS_Send_MessageEx returned status %d!",
			osStatus);
		return(META_FAIL_RTOS);
	}

	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaRegTruncateNotify(META_FN_TRUNCATE_NOTIFY 		fnTruncateNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaRegTruncateNotify");

	int i;
	META_STATUS metaStatus;

	metaStatus = META_SUCCESS;

	i = 0;

	while(i < MAX_TRUNCATE_NOTIFY_FUNCS)
	{
		if (fnTruncateNotifyFunction[i] != NULL)
		{
			i++;
		}
		else
		{
			break;
		}
	}

	if (i == MAX_TRUNCATE_NOTIFY_FUNCS)
	{
		META_PRINT_FATAL_0  (
					"Too many functions already registered!");
		metaStatus = META_FAIL_TOOMANY_NOTIFY_REG;
	}
	else
	{
		fnTruncateNotifyFunction[i] = fnTruncateNotify;
	}

	return(META_SUCCESS);

}


/*===========================================================================*/
META_STATUS MetaRegGCNotify(META_FN_GC_NOTIFY	fnGcNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaRegGCNotify");
	/*
	  Return error if a Conversion Handler already was registered.
	 */
	if (fnGcNotifyFunction != NULL)
	{
		META_PRINT_FATAL_0( "Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	fnGcNotifyFunction = fnGcNotify;
	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaRegDeleteFilesNotify(META_FN_DELETE_FILES_NOTIFY	fnDeleteFilesNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaRegDeleteFilesNotify");
	/*
	  Return error if a delete files already was registered.
	 */
	if (fnDeleteFilesNotifyFunction != NULL)
	{
		META_PRINT_FATAL_0( "Function already registered!");
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}

	/*
	  Register the function and return success.
	 */
	fnDeleteFilesNotifyFunction = fnDeleteFilesNotify;
	return(META_SUCCESS);
}


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupOpenRecord	(XCONNECTION				   *pConnectionHandle,
								 META_FILE_DIR					directoryHandle,
								 META_PACKET_NUM				appendOffset,
								 META_FN_RECORD_START_NOTIFY    fnRecordStartNotify,
								 META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify,
								 META_FN_ERROR_NOTIFY			fnErrorNotify,
								 META_FN_STATE_NOTIFY			fnRecordStateNotify,
								 META_ACTION_TYPE				actionType,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupOpenRecord");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	META_STATUS						tempStatus;
	SUP_MASTER_CONTEXT			   *pMasterContext;
	SUP_PLAY_CONTEXT			   *pPlayContext;
	META_REC_STATE_NOTIFY_FUNCS	  **ppRecNotifyFunction;
	META_FN_OPEN_REC_NOTIFY			fnOpenRecordNotify;
	META_FN_CLOSE_NOTIFY			fnCloseRecordNotify;
	META_CONTEXT					masterConHandle;
	MASTER_CONTEXT_INFO				masterConInfo;
	XBOOL							canOpen;
	XBOOL							bGenerateCallback;
	XBOOL							bAcquiredSemaphore;
	XCONNECTION						xconHandle;
	const STB_RECORD_PARAMS		   *pStbRecParams;
	XI64							zero64;
	int								numNotifyFuncIndex;
	XBOOL							bGotContext;
	XBOOL							bOpenNewRecord;
	META_STATUS						statusToNotify;

	bGenerateCallback	= XTRUE;
	bAcquiredSemaphore	= XFALSE;
	bGotContext			= XFALSE;
	metaStatus			= META_SUCCESS;
	XI64SetLong(&zero64, 0, 0);
	bOpenNewRecord = XTRUE;

	/*
	  If the MDI is terminating, do not start a recording.
     */
	MetaUtlCanOpenNewContext (&canOpen);

	if(canOpen == XFALSE)
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_0( "cannot open new context");
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
		if(metaStatus != META_SUCCESS)
		{
				META_PRINT_ERROR_1(
					"failed call to MetaUtlAcquireContextSem, status = %d",
					metaStatus);
		}
		else
		{
			/* Make note to release semaphore at end */
			bAcquiredSemaphore = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/*** START of Critical Section ***/

		switch (actionType)
		{
			case META_ACTION_TYPE_GC:
			case META_ACTION_TYPE_RECORD:
				pStbRecParams = pStandardRecordParams;
				break;
  			case META_ACTION_TYPE_PDL:
				pStbRecParams = pStandardPDLParams;
				break;
			case META_ACTION_TYPE_BDL:
			case META_ACTION_TYPE_LIVE_TO_HTTP:
				pStbRecParams = NULL;
				break;
			default:
				META_PRINT_ERROR_1( "invalid actionType=%d",
					actionType);
				metaStatus = META_FAIL_INTERNAL;
				break;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if (XI64Equal0(&appendOffset))
		{
			/* If opening for record, there definitely
			won't be a gc session opened */
			bOpenNewRecord = XTRUE;
			metaStatus = MetaManStartRecord(directoryHandle,
											pStbRecParams,
											actionType,
											&masterConHandle);
		}
		else
		{
			/* open either for append or gc */
			bOpenNewRecord = XFALSE;
			metaStatus = attachRecordData(directoryHandle, actionType, appendOffset, &masterConHandle);
		}

	}


	if (metaStatus == META_SUCCESS)
	{
		if (actionType == META_ACTION_TYPE_RECORD)
		{
			metaStatus = MetaUtlSetContextState(masterConHandle, META_STATE_OPEN);
			if (metaStatus != META_SUCCESS)
			{
				MetaManStopRecord(masterConHandle, XTRUE);
				/* Todo: the kipul should be with detach (if it isn't append)*/
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
		if (metaStatus != META_SUCCESS)
		{
			MetaManStopRecord(masterConHandle, XTRUE);
			/* Todo: the kipul should be with detach (if it isn't append)*/
		}
	}

	/*
	  If we started successfully, get the Context Descriptor and initialize
	  the attachment count.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
		if (metaStatus != META_SUCCESS)
		{
			MetaManStopRecord(masterConHandle, XTRUE);
			/* Todo: the kipul should be with detach (if it isn't append)*/
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		bGotContext = XTRUE;
		/*
   		  There is state_notify only for record (not for gc and pdl)
		*/
		if	(	(actionType == META_ACTION_TYPE_RECORD)
			||	(actionType == META_ACTION_TYPE_BDL)
			||	(actionType == META_ACTION_TYPE_LIVE_TO_HTTP))
		{
			pMasterContext->recordStateNotify	= fnRecordStateNotify;
		}
		metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext);

		if (metaStatus != META_SUCCESS)
		{
			MetaManStopRecord(masterConHandle, XTRUE);
			/* Todo: the kipul should be with detach (if it isn't append)*/
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if( 	(actionType == META_ACTION_TYPE_RECORD)
			||	(actionType == META_ACTION_TYPE_PDL)
		  )
		{
			metaStatus = MetaUtlAddActiveOperation(masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_RECORDING);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2(
							"con=0x%lx: "
							"call to MetaUtlSetIsActiveRecording returned status %d",
							masterConHandle,
							metaStatus);
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_2( "(con=0x%lx); rec=0x%x",
					  masterConHandle,
					  pMasterContext->recordAttachCount);
		pMasterContext->masterConHandle						= masterConHandle;
		if (bOpenNewRecord == XTRUE)
		{
			pMasterContext->recordAttachCount				= 1;
			pPlayContext->playAttachCount					= 1;
		}
		else
		{
			/* it is either append or gc */
			/*  TBD - if it is append or gc, attach count has already been incremented by the call to attachRecordData */
			/*pMasterContext->recordAttachCount++;
			pPlayContext->playAttachCount++;	*/
		}

		if(actionType == META_ACTION_TYPE_RECORD)
		{
			pPlayContext->playConHandle							= masterConInfo.playConHandle;
			pPlayContext->playStateNotify						= NULL; /* no callback for minimal play buffer */
			pMasterContext->syncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_OPEN]	= META_SUCCESS;
			pMasterContext->errorType							= META_ERROR_CONTEXT_FAILURE; /* This is the only defined error type */
			pMasterContext->bGotRaspEvent						= XFALSE;
			pMasterContext->bRecordRunning						= XFALSE;
			pMasterContext->bDoingKipul							= XFALSE;
			pMasterContext->packetSize							= 0U;
			/*
			  Save the notification function.
			 */
			pMasterContext->fnRecordErrorNotify		= fnErrorNotify;
			pMasterContext->fnRecordStartNotify = fnRecordStartNotify;
			pMasterContext->fnRecordStopNotify		= fnRecordStopNotify;
		}
		else
		{
			/*
			  If it is GC we don't want to generate a callback to meta_prp
			  [but the notification function may be non-null since the gc may
			  be opened on a record, which has a callback]
			  [In PDL, since we can't have action type of PDL together with
			  action type of record, the callback function will be null anyway,
			  so it doesn't really matter what the value of bGenerateCallback is
			  (the callback won't occur since the function is null), but change it
			  here for clarity.
			*/
			if (	(actionType == META_ACTION_TYPE_GC)
				 || (actionType == META_ACTION_TYPE_PDL)
			   )
			{
				bGenerateCallback	= XFALSE;
			}
		}

		/*
		  Unless this is a data-only recording, call each of the open record
		  notification functions, in reverse order of registration.
		 */
		if (   (pConnectionHandle)
			|| (actionType == META_ACTION_TYPE_PDL)
		   )
		{
			pMasterContext->callbackCount[META_SUP_STATE_OPEN]	= 0;
			pMasterContext->shouldCallNotifyFunc = XTRUE;

            META_PRINT_DEBUG_1( "con=0x%lx set the current pos to invalid value",
					pPlayContext->playConHandle);

			MetaUtlSetInvalidUI64(&pPlayContext->currentPacket);
			MetaUtlSetInvalidUI64(&pPlayContext->currentTime);
			if (pConnectionHandle)
			{
				xconHandle = *pConnectionHandle;
			}
			else
			{
				xconHandle = 0; /* this parameter won't be used */
			}
			pMasterContext->connectionHandle	 = xconHandle;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]			= XFALSE;
			pMasterContext->bDoneWithAsyncKipulIfNeeded							= XTRUE;
			pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN]	= 0;
			pMasterContext->numKipulCallbacksToWaitForOnError					= 0;
			numNotifyFuncIndex													= 0;

			/*** END of Critical Section ***/
			/*
				 If there is a failed metaStatus here, then the closeRecordNotify functions
				 of all the successful openRecordNotify functions will be called below.  The
				 closeRecordNotify function of meta_rsp.c tries to get the semaphore, so we must
				 release it here to enable it to be gotten in meta_rsp.c.
				 (Also there is no need to keep the semaphore since there is nothing below
				 that needs semaphore protection.)
			 */
			if (bAcquiredSemaphore == XTRUE)
			{
				if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
				{
					metaStatus = tempStatus;
				}
				bAcquiredSemaphore = XFALSE;
			}

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppRecNotifyFunction  = &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-1];
				 (ppRecNotifyFunction >= &afnRecordStateNotifyFunction[0]) && (metaStatus == META_SUCCESS);
				 ppRecNotifyFunction--)
			{
				fnOpenRecordNotify = (*ppRecNotifyFunction)->fnOpenRecordNotify;
				numNotifyFuncIndex++;
				if(fnOpenRecordNotify != NULL)
				{
					metaStatus = (*fnOpenRecordNotify) (masterConHandle, xconHandle, directoryHandle);
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(metaStatus == META_SUCCESS)
						&&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN] ++;
					}
				}
			}

			/*
				If one of the notification functions failed, call the closeNotify function of all
				the successful notification functions previous to the failed one
			*/
			if (metaStatus != META_SUCCESS)
			{
				pMasterContext->bDoingKipul			= XTRUE;
				/*
					Call closeRecordNotify for all the successful openRecordNotify functions
					in reverse order of the openRecordNotify

					Start the pointer at the last successful notification function
				*/
				for (ppRecNotifyFunction= &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-numNotifyFuncIndex+1];
					 ppRecNotifyFunction <= &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-1];
					 ppRecNotifyFunction++)
				{
					fnCloseRecordNotify = (*ppRecNotifyFunction)->fnCloseNotify;
       				if(fnCloseRecordNotify != NULL)
       				{
						tempMetaStatus = (*fnCloseRecordNotify) (masterConHandle);
						/*
							Wait for asynchronous callback from notification function
							ONLY if the synchronous call was successful, as it is
							assumed that if the synchronous call fails, the task didn't
							get the message and thus won't call the callback
						*/
						if (	(tempMetaStatus == META_SUCCESS)
							 &&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
						   )
						{
							pMasterContext->bDoneWithAsyncKipulIfNeeded = XFALSE;
	    					pMasterContext->numKipulCallbacksToWaitForOnError ++;
						}
       				}
				}

				pMasterContext->syncStatus[META_SUP_STATE_OPEN] = metaStatus;

				MetaRecordDetach(masterConHandle, actionType);
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] = XTRUE;

			/*
				If we are not waiting for any callbacks:
				If all notification functions were successful, then make sure that
				the number of callbacks received is the number of modules that registered
				to get callbacks.
				If there was an unsuccessful notification function, then make sure
				that the number of callbacks received is the number of callbacks it is
				expecting to receive on error (since not all the synchronous functions
				may have been called, so not all the asynchronous callbacks that
				registered with this module will necessarily occur)

				NOTE: Currently in PDL, we will be waiting for callback
				from RASP which will never arrive.  It doesn't matter right
				now since nobody is registered to get the notification.
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (recordCallbackCount[META_SUP_STATE_OPEN] == pMasterContext->callbackCount[META_SUP_STATE_OPEN])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN] == pMasterContext->callbackCount[META_SUP_STATE_OPEN])
					&& (pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pMasterContext->recordStateNotify)
				{
					META_PRINT_DEBUG_1( "con=0x%lx state META_STATE_OPEN",
								  masterConHandle);

					/*
						If there was a synchronous error, meta_prp expects to get a bad return synchronously
						but a good return asynchronously.
						[This means that it will never be "notified" of an asynchronous error
						that occurs together with a synchronous error (the case that this could happen is:
							Notification A - async
							Notification B
							If A is synchronously successful, but B fails synchronously before the async
							of A comes in, but when the async of A comes in it is also failure.
							It does not matter that meta_prp is not notified of this, since kipul of it is
							done anyway as a result of the sync failure of B. ]

						If there was no synchronous error, return the actual asynchronous status.
					*/
					if (pMasterContext->syncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
					{
						statusToNotify = META_SUCCESS;
					}
					else
					{
						statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_OPEN];
					}


					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_OPEN,
										  META_PREPARE_ACTIVITY_UNDEF,
										  statusToNotify,
										  pMasterContext->errorType,
										  pMasterContext->packetNumber,
										  pMasterContext->packetTime);
				}
				pMasterContext->callbackCount[META_SUP_STATE_OPEN]				= 0;
				pMasterContext->bDoingKipul										= XFALSE;
				pMasterContext->syncStatus[META_SUP_STATE_OPEN]					= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_OPEN]				= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]		= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else
		{
			/*
				if a record is going on, so we want the notification functions
				of the other steps to be called for the record
			*/
			if ((masterConInfo.actionType & META_ACTION_TYPE_RECORD) == 0)
			{
				pMasterContext->shouldCallNotifyFunc = XFALSE;
			}
		}
	}

	/*** END of Critical Section ***/
	if (bAcquiredSemaphore == XTRUE)
	{
		if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
		{
			metaStatus = tempStatus;
			META_PRINT_FATAL_2( "xcon=0x%lx: failed call to MetaUtlReleaseContextSem, status=%d",
							(pConnectionHandle?*pConnectionHandle:0),
							metaStatus) ;
				/* TBD - kipul of notification functions? MetaManStopPlay??   */
		}
	}

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		If there was a synchronous error, meta_prp expects to get a bad return synchronously
		but a good return asynchronously.
	*/

	if(bGenerateCallback == XTRUE)
	{
		if (bGotContext == XTRUE)
		{
			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_ERROR_1(
								"generating callback as a result of error "
								"con=0x%lx state META_STATE_OPEN",
								masterConHandle);

				(*(pMasterContext->recordStateNotify)) (masterConHandle,
														*pConnectionHandle,
														META_STATE_OPEN,
														META_PREPARE_ACTIVITY_UNDEF,
														META_SUCCESS,
														pMasterContext->errorType,
														pMasterContext->packetNumber,
														pMasterContext->packetTime);
			}
		}
		else
		{
			if (fnRecordStateNotify)
			{
				META_PRINT_ERROR_0( "generating callback as a result of error, don't have context! state META_STATE_OPEN");

				(*fnRecordStateNotify) (masterConHandle,
														*pConnectionHandle,
														META_STATE_OPEN,
														META_PREPARE_ACTIVITY_UNDEF,
														META_FAILURE,
														META_ERROR_CONTEXT_FAILURE,
														zero64,
														zero64);
			}

		}
	} /* if(bGenerateCallback == XTRUE) */


	if (metaStatus == META_SUCCESS)
	{
		*pMasterConHandle = masterConHandle;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupOpenGcSession(META_FILE_DIR					directoryHandle,
								 XBOOL							bPfrGc,
								 META_CONTEXT				   *pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupOpenGcSession");
	META_STATUS			metaStatus;
	META_PACKET_NUM		initialPkt;

	META_PRINT_DEBUG_1( "dir=%s",(char *)directoryHandle);

	if (XTRUE == bPfrGc)
	{
		metaStatus = MetaManRecoverFiles(directoryHandle);
	}
	MetaUtlSetInvalidUI64(&initialPkt);
	metaStatus = MetaSupOpenRecord	((XCONNECTION*)NULL,
									 directoryHandle,
									 initialPkt,
									 NULL,
									 NULL,
									 NULL,
									 NULL,
									 META_ACTION_TYPE_GC,
									 pMasterConHandle);
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaManAllocateGcResources(*pMasterConHandle);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3( "failed! dir=%s, stauts = %s [%d]",
			(char *)directoryHandle,
			MetaUtlStatusToString (metaStatus),
			metaStatus);
	}
	return(metaStatus);

}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupCloseGcSession(META_CONTEXT				   masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupCloseGcSession");
	META_STATUS		metaStatus;

	META_PRINT_DEBUG_1( "con=0x%lx",masterConHandle);

	metaStatus = MetaManFreeGcResources(masterConHandle);
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupCloseRecord	(masterConHandle, META_ACTION_TYPE_GC);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3( "failed! master.con=0x%lx, stauts = %s [%d]",
			masterConHandle,
			MetaUtlStatusToString (metaStatus),
			metaStatus);
	}
	return(metaStatus);
}
#endif


/*===========================================================================*/
META_STATUS MetaSupGc(	META_CONTEXT				masterConHandle,
							XI64						gcStartByte,
							XI64						gcLength)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGc");
	META_STATUS			metaStatus;
	MASTER_CONTEXT_INFO	masterConInfo;
	unsigned int		bytesPerPacket;
	XI64				bytesPerPacket64;
	META_PACKET_NUM		gcStartPkt;
	META_PACKET_NUM		gcEndPkt;
	XI64				gcEndByte;
#ifndef META_NON_DEBUG
		META_HEX64				hex64Buffer1;
		META_HEX64				hex64Buffer2;
#endif

	META_PRINT_DEBUG_3(
		"con=0x%lx, startByte=%s, length=%s",
				masterConHandle,
				MetaUtlXi64ToHex(gcStartByte, hex64Buffer1),
				MetaUtlXi64ToHex(gcLength, hex64Buffer2));



	/* Convert to bytes to packets */
	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupGetTransportPacketSize(masterConInfo.playConHandle, &bytesPerPacket);
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64SetLong(&bytesPerPacket64, 0, bytesPerPacket);

		XI64Div(&gcStartPkt, &gcStartByte, &bytesPerPacket64);

		XI64Add(&gcEndByte, &gcStartByte, &gcLength);

		XI64Div(&gcEndPkt, &gcEndByte, &bytesPerPacket64);

		metaStatus = MetaManGc(masterConHandle, gcStartPkt, gcEndPkt);
		if (metaStatus == META_SUCCESS)
		{
			if(fnGcNotifyFunction != NULL)
			{
				(*(fnGcNotifyFunction))(masterConHandle, gcStartPkt, gcEndPkt);
			}
		}
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_5( "failed! con=0x%lx, startByte=%s, length=%s, status = %s [%d]",
			masterConHandle,
			MetaUtlXi64ToHex(gcStartByte, hex64Buffer1),
			MetaUtlXi64ToHex(gcLength, hex64Buffer2),
			MetaUtlStatusToString (metaStatus),
			metaStatus);
	}
	return(metaStatus);
}


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupPrepareRecord(META_CONTEXT			masterConHandle,
				 META_PREPARE_ACTIVITY		prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaSupPrepareRecord");
	META_STATUS			  		metaStatus;
	META_STATUS			  		tempMetaStatus;
	SUP_MASTER_CONTEXT	        *pMasterContext;
	META_REC_STATE_NOTIFY_FUNCS **ppRecNotifyFunction;
	META_FN_PREPARE_NOTIFY	  	fnPrepareRecordNotify;
	META_FN_FREE_NOTIFY		  	fnFreeRecordNotify;
	int				  			numNotifyFuncIndex;
	XBOOL			  			bGenerateCallback;
	XBOOL	                  	bGotContext;
	META_STATUS			  		statusToNotify;
	META_PACKET_NUM             initialPacket;
	MASTER_CONTEXT_INFO		  	masterConInfo;
	XULONG                      mblockDuration;
	XULONG                      lastMblockDuration;


	bGenerateCallback = XTRUE;
	bGotContext = XFALSE;

	metaStatus = MetaUtlSetContextState(masterConHandle, META_STATE_PREPARE);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to set record state, status=%d",
			metaStatus);
	}

	/*
	Get the Context, returning on error.
	*/
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "failed to getMasterContext, status=%d",
				metaStatus);
		}
		else
		{
			bGotContext = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->bDoingKipul			= XFALSE;
		/*
		Unless this is a data-only recording, call each of the prepare record
		notification functions, in reverse order of registration.
		*/
		if (pMasterContext->shouldCallNotifyFunc == XTRUE)
		{
			pMasterContext->callbackCount[META_SUP_STATE_PREPARE]		= 0;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]	= XFALSE;
			pMasterContext->bDoneWithAsyncKipulIfNeeded				= XTRUE;
			pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE]= 0;
			pMasterContext->numKipulCallbacksToWaitForOnError			= 0;
			pMasterContext->syncStatus[META_SUP_STATE_PREPARE]			= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_PREPARE]			= META_SUCCESS;
			numNotifyFuncIndex							= 0;

			/*
			Since we are calling the notification functions, a callback will
			be generated as a result of the notification functions, so we don't have
			to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppRecNotifyFunction  = &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-1];
				(ppRecNotifyFunction >= &afnRecordStateNotifyFunction[0]) && (metaStatus == META_SUCCESS);
				ppRecNotifyFunction--)
			{
				fnPrepareRecordNotify = (*ppRecNotifyFunction)->fnPrepareRecordNotify;
				numNotifyFuncIndex++;
				if(fnPrepareRecordNotify != NULL)
				{
					metaStatus = (*fnPrepareRecordNotify) (masterConHandle, prepareActivity);
					/*
					Wait for asynchronous callback from notification function
					ONLY if the synchronous call was successful, as it is
					assumed that if the synchronous call fails, the task didn't
					get the message and thus won't call the callback
					*/
					if (	(metaStatus == META_SUCCESS)
						&&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
						)
					{
						pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE] ++;
					}
				}
			}


			/*
			If one of the notification functions failed, call the freeNotify function of all
			the successful notification functions previous to the failed one
			*/
			if (metaStatus != META_SUCCESS)
			{
				pMasterContext->bDoingKipul = XTRUE;
				/*
				Call freeRecordNotify for all the successful prepareRecordNotify functions
				in reverse order of the prepareRecordNotify

				Start the pointer at the last successful notification function
				*/
				for (ppRecNotifyFunction= &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-numNotifyFuncIndex+1];
					ppRecNotifyFunction <= &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-1];
					ppRecNotifyFunction++)
				{
					fnFreeRecordNotify = (*ppRecNotifyFunction)->fnFreeNotify;
					if(fnFreeRecordNotify != NULL)
					{
						tempMetaStatus = (*fnFreeRecordNotify) (masterConHandle);
						/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
						*/
						if (	(tempMetaStatus == META_SUCCESS)
							&&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
							)
						{
							pMasterContext->bDoneWithAsyncKipulIfNeeded = XFALSE;
							pMasterContext->numKipulCallbacksToWaitForOnError ++;
						}
					}
				}
				/* save status in descriptor so async notification will know that some failed */
				pMasterContext->syncStatus[META_SUP_STATE_PREPARE] = metaStatus;
			}

#ifdef META_BUILD_FUSION
			if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_INDEX_FILES)
			{
				metaStatus = MSMIndexerRecordForceClose(masterConHandle);
				if (metaStatus != META_SUCCESS)
				{
					// To do...
				}
			}
#endif

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] = XTRUE;

			/*
			If we are not waiting for any callbacks:
			If all notification functions were successful, then make sure that
			the number of callbacks received is the number of modules that registered
			to get callbacks.
			If there was an unsuccessful notification function, then make sure
			that the number of callbacks received is the number of callbacks it is
			expecting to receive on error (since not all the synchronous functions
			may have been called, so not all the asynchronous callbacks that
			registered with this module will necessarily occur)
			*/
			if (	(	(metaStatus == META_SUCCESS)
					&&	(recordCallbackCount[META_SUP_STATE_PREPARE] == pMasterContext->callbackCount[META_SUP_STATE_PREPARE])
					)
				||	(	(metaStatus != META_SUCCESS)
					&& (pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE] == pMasterContext->callbackCount[META_SUP_STATE_PREPARE])
					&& (pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pMasterContext->recordStateNotify)
				{
					META_PRINT_DEBUG_1( "con=0x%lx state META_STATE_PREPARE",
						masterConHandle);

					/*
					If there is synchronous error, notify about it, otherwise
					notify about asynchronous error.
					*/
					if (pMasterContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
					{
						statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_PREPARE];
					}
					else
					{
						statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_PREPARE];
					}

					(*(pMasterContext->recordStateNotify)) (masterConHandle,
						pMasterContext->connectionHandle,
						META_STATE_PREPARE,
						prepareActivity,
						statusToNotify,
						pMasterContext->errorType,
						pMasterContext->packetNumber,
						pMasterContext->packetTime);
				}
				pMasterContext->callbackCount[META_SUP_STATE_PREPARE]	  = 0;
				pMasterContext->bDoingKipul					  = XFALSE;
				pMasterContext->syncStatus[META_SUP_STATE_PREPARE]		  = META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_PREPARE]		  = META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}

		} /* if (pMasterContext->shouldCallNotifyFunc == XTRUE) */
	} /* if (metaStatus == META_SUCCESS) */

	/*
	Check if we must generate the callback.  If an error occurred
	in the middle and the notification functions weren't called, the
	callback will not be called, so we must generate it here.
	Note that if the failure was that we didn't get the context, there
	is no way to provide the callback since it is context-specific.
	*/
	if (bGenerateCallback == XTRUE)
	{
		if (bGotContext == XTRUE)
		{
			if ((pMasterContext->recordStateNotify))
			{
				META_PRINT_DEBUG_1(
					"generating callback as a result of error "
					"con=0x%lx state META_STATE_PREPARE",
					masterConHandle);
				(*(pMasterContext->recordStateNotify)) (masterConHandle,
					pMasterContext->connectionHandle,
					META_STATE_PREPARE,
					prepareActivity,
					metaStatus,
					pMasterContext->errorType,
					pMasterContext->packetNumber,
					pMasterContext->packetTime);
			}
		}
		else
		{
			/*
			We need to generate a callback but we don't have the context!!!
			Note that in MetaSupAsyncPrepareRecord we checked that we
			could get the context, so if we could get it there, we should
			be able to get it here.
			If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "con=0x%lx: must generate a callback "
				"as a result of error, but couldn't get context!!!  Can't "
				"generate the callback, and thus the prepare activity will "
				"be stuck!!!  ",
				masterConHandle);
		}
	}

	/* If file format is multiple, Set the initial timer for mblock
	refresh at prepare record.
	This is done in prepare in order to support prepare-free-prepare
	scenarios (e.g. signal loss).
	This is done in OPEN_CONFIGURE_RASP activity, since this is the
	only activity that is always being called. */
	/* KTAL */
	if (   (metaStatus == META_SUCCESS)
		&& (prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP))
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);

		/* new file format */
		if (   (metaStatus == META_SUCCESS)
			&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			&& (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType)))
		{
			mblockDuration = 0;
			lastMblockDuration = 0;

			/*set the timer to repeat, it will be changed to XFALSE if it is append*/
			pMasterContext->bRefreshTimerRepeating = XTRUE;

			metaStatus = MetaMitGetMblockDuration(&mblockDuration);

			if (metaStatus == META_SUCCESS)
			{
				/* get the last packet of the record in order to determine whether
				this record is append or not. In append, the initial packet will
				be greater than 0 */
				metaStatus = MetaIndexGetRecordInitialPosByMaster(masterConHandle,
					&initialPacket,
					NULL);
				if (metaStatus == META_SUCCESS)
				{
					if (!XI64Equal0(&initialPacket))
					{
						/* append record */
						metaStatus = MetaIndexGetLastMblockDuration(masterConHandle,
							&lastMblockDuration);

						/*for Append set the timer to not repeat after the first time*/
						pMasterContext->bRefreshTimerRepeating = XFALSE;
					}
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				if ( mblockDuration > lastMblockDuration )
				{
					/*
					the time to set is the given duration from Meta Mit
					minus the current mblock duration (which is initiated to
					0 for new records
					*/
					mblockDuration -= lastMblockDuration;

					if(mblockDuration < MINIMAL_DURATION_OF_APPEND_TO_MBLOCK)
					{
						META_PRINT_DEBUG_3(
							"mCon[0x%lx], mblockDuration[%lu]"
							" is les then minimal duration[%u],"
							" sets mblockDuration to minimal duration",
							masterConHandle,
							mblockDuration,
							MINIMAL_DURATION_OF_APPEND_TO_MBLOCK);

						mblockDuration = MINIMAL_DURATION_OF_APPEND_TO_MBLOCK;
					}
				}
				else
				{
					/*
					the refresh was already supposed to occurred, so we set is
					timer to the minimal value
					*/
					META_PRINT_DEBUG_4(
						"mCon[0x%lx], lastMblockDuration[%lu]"
						" is bigger then mblockDuration[%lu],"
						" sets mblockDuration to minimal duration[%u]",
						masterConHandle,
						lastMblockDuration,
						mblockDuration,
						MINIMAL_DURATION_OF_APPEND_TO_MBLOCK);
					mblockDuration = MINIMAL_DURATION_OF_APPEND_TO_MBLOCK;
				}

				/* Finally, set the timer */
				metaStatus = MetaAlmStartMblockRefreshTimer(masterConHandle,
					mblockDuration,
					pMasterContext->bRefreshTimerRepeating);
			}

		} /* file format == META_FILE_FORMAT_MULTIPLE */
	} /* activity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP */

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupRunRecord	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupRunRecord");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_MASTER_CONTEXT			   *pMasterContext;
	META_REC_STATE_NOTIFY_FUNCS	  **ppRecNotifyFunction;
	META_FN_RUN_NOTIFY				fnRunRecordNotify;
	META_FN_STOP_NOTIFY				fnStopRecordNotify;
	int								numNotifyFuncIndex;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;
	META_STATUS						statusToNotify;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;

	metaStatus = MetaUtlSetContextState(masterConHandle, META_STATE_RUN);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to set record state, status=%d",
			metaStatus);
	}
	/*
	  Get the Context, returning on error.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "failed to getMasterContext, status=%d",
				metaStatus);
		}
		else
		{
			bGotContext	= XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->bDoingKipul			= XFALSE;
		/*
		  Unless this is a data-only recording, call each of the run record
		  notification functions, in reverse order of registration.
		 */
		if (pMasterContext->shouldCallNotifyFunc == XTRUE)
		{
			pMasterContext->callbackCount[META_SUP_STATE_RUN]					= 0;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN]			= XFALSE;
			pMasterContext->bDoneWithAsyncKipulIfNeeded							= XTRUE;
			pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN]	= 0;
			pMasterContext->numKipulCallbacksToWaitForOnError					= 0;
			pMasterContext->syncStatus[META_SUP_STATE_RUN]						= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_RUN]						= META_SUCCESS;
			numNotifyFuncIndex													= 0;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppRecNotifyFunction  = &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-1];
				(ppRecNotifyFunction >= &afnRecordStateNotifyFunction[0]) && (metaStatus == META_SUCCESS);
				 ppRecNotifyFunction--)
			{
				fnRunRecordNotify = (*ppRecNotifyFunction)->fnRunRecordNotify;
				numNotifyFuncIndex++;
				if(fnRunRecordNotify != NULL)
				{
					metaStatus = (*fnRunRecordNotify) (masterConHandle);
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(metaStatus == META_SUCCESS)
						&&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN] ++;
					}
				}
			}

			/*
				If one of the notification functions failed, call the stopNotify function of all
				the successful notification functions previous to the failed one
			*/
			if (metaStatus != META_SUCCESS)
			{
				pMasterContext->bDoingKipul = XTRUE;
				/*
					Call stopRecordNotify for all the successful runRecordNotify functions
					in reverse order of the runRecordNotify

					Start the pointer at the last successful notification function
				*/
				for (ppRecNotifyFunction= &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-numNotifyFuncIndex+1];
					 ppRecNotifyFunction <= &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions-1];
					 ppRecNotifyFunction++)
				{
					fnStopRecordNotify = (*ppRecNotifyFunction)->fnStopNotify;
       				if(fnStopRecordNotify != NULL)
       				{
						tempMetaStatus = (*fnStopRecordNotify) (masterConHandle);
						/*
							Wait for asynchronous callback from notification function
							ONLY if the synchronous call was successful, as it is
							assumed that if the synchronous call fails, the task didn't
							get the message and thus won't call the callback
						*/
						if (	(tempMetaStatus == META_SUCCESS)
							 &&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
						   )
						{
							pMasterContext->bDoneWithAsyncKipulIfNeeded = XFALSE;
	    					pMasterContext->numKipulCallbacksToWaitForOnError ++;
						}
      				}
				}

				pMasterContext->syncStatus[META_SUP_STATE_RUN] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (recordCallbackCount[META_SUP_STATE_RUN] == pMasterContext->callbackCount[META_SUP_STATE_RUN])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN] == pMasterContext->callbackCount[META_SUP_STATE_RUN])
					&& (pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pMasterContext->recordStateNotify)
				{
					META_PRINT_DEBUG_1( "con=0x%lx state META_STATE_RUN",
							  masterConHandle);

					/*
						If there is synchronous error, notify about it, otherwise
						notify about asynchronous error.
					*/
					if (pMasterContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
					{
						statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_RUN];
					}
					else
					{
						statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_RUN];
					}

					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_RUN,
										  META_PREPARE_ACTIVITY_UNDEF,
										  statusToNotify,
										  pMasterContext->errorType,
										  pMasterContext->packetNumber,
										  pMasterContext->packetTime);
				}
				pMasterContext->callbackCount[META_SUP_STATE_RUN]			= 0;
				pMasterContext->bDoingKipul									= XFALSE;
				pMasterContext->syncStatus[META_SUP_STATE_RUN]				= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_RUN]				= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN]	= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		} /* if (pMasterContext->shouldCallNotifyFunc == XTRUE) */
	} /* if (metaStatus == META_SUCCESS) */

	if (metaStatus == META_SUCCESS)
	{
		/* Set record state - ignore any errors */
		MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_RUNNING);
	}

	  /*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if (bGenerateCallback == XTRUE)
	{
		if(bGotContext == XTRUE)
		{
			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1(
								"generating callback as a result of error "
								"con=0x%lx state META_STATE_RUN",
								masterConHandle);

				(*(pMasterContext->recordStateNotify)) (masterConHandle,
														pMasterContext->connectionHandle,
														META_STATE_RUN,
														META_PREPARE_ACTIVITY_UNDEF,
														metaStatus,
														pMasterContext->errorType,
														pMasterContext->packetNumber,
														pMasterContext->packetTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				Note that in MetaSupAsyncRunRecord we checked that we
				could get the context, so if we could get it there, we should
				be able to get it here.
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the run activity will "
								"be stuck!!!  ",
								masterConHandle);
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupRecordIsRunning	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupRecordIsRunning");
	META_STATUS						metaStatus;
	SUP_MASTER_CONTEXT			   *pMasterContext;
	META_REC_RUNNING_NOTIFY_FUNCS	**ppRecRunningNotifyFunction;
	META_FN_RUNNING_NOTIFY			fnRecordRunningNotify;

	metaStatus = MetaUtlSetContextState(masterConHandle, META_STATE_RUNNING);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to set record state, status=%d",
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Get the Context, returning on error.
		 */
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "failed to getMasterContext, status=%d",
							metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->bRecordRunning = XTRUE;
		pMasterContext->bGotRaspEvent = XTRUE;

		/*
		  Unless this is a data-only recording, call each of the running record
		  notification functions, in same order of registration.
		  This is imperative since we want meta_prp (which registers last) to
		  be called last as it notifies other components that the system is up
		  and running.  Meta_srv must be called before that so that it has the
		  entry for converting UTC, (since if it was after meta_prp, there may
		  have been a call to convert before meta_srv got the utc entry).
		 */
		if (pMasterContext->shouldCallNotifyFunc == XTRUE)
		{

			for (ppRecRunningNotifyFunction  = &afnRecordRunningNotifyFunction[0];
				 ppRecRunningNotifyFunction <= &afnRecordRunningNotifyFunction[numRecordRunningNotifyFunctions-1];
				 ppRecRunningNotifyFunction++)
			{
				fnRecordRunningNotify = (*ppRecRunningNotifyFunction)->fnRecordRunningNotify;
				if(fnRecordRunningNotify != NULL)
				{
					(*fnRecordRunningNotify) (masterConHandle);
				}
			}
		}
	}

	return(metaStatus);
}
#endif


/*===========================================================================*/
META_STATUS MetaSupOpenPlayback	(XCONNECTION			   *pConnectionHandle,
								 META_FILE_DIR			    src_url,
								 const char				   *dest_url,
								 META_FN_ERROR_NOTIFY		fnErrorNotify,
								 META_FN_RANGE_NOTIFY		fnRangeNotify,
								 META_ACTION_TYPE		    actionType,
								 META_FN_STATE_NOTIFY		fnPlayStateNotify,
								 META_FN_PLAY_STOP_NOTIFY	fnPlayStopNotify,
								 META_CONTEXT			   *pPlayConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupOpenPlayback");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	META_STATUS						tempStatus;
	SUP_PLAY_CONTEXT			   *pPlayContext;
	META_PLAY_STATE_NOTIFY_FUNCS  **ppPlayNotifyFunction;
	META_FN_OPEN_PLAY_NOTIFY		fnOpenPlayNotify;
	META_FN_CLOSE_NOTIFY			fnClosePlayNotify;
	META_CONTEXT					playConHandle;
	XBOOL							canOpen;
	int								numNotifyFuncIndex;
	XBOOL							bGenerateCallback;
	XBOOL							bAcquiredSemaphore;
	XBOOL							bGotContext;
	XI64							zero64;
	META_STATUS						statusToNotify;
	const STB_PLAY_PARAMS		   		   *pPlayParams;

	bGenerateCallback	= XTRUE;
	bAcquiredSemaphore	= XFALSE;
	bGotContext			= XFALSE;
	metaStatus			= META_SUCCESS;
	XI64SetLong(&zero64, 0, 0);

	/*
	  If the MDI is terminating, do not start a playback.
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_0( "cannot open new context");
	}

	switch (actionType)
	{
		case META_ACTION_TYPE_PLAYBACK:
			pPlayParams = pStandardPlayParams;
			break;
		case META_ACTION_TYPE_CLEAR_PLAYBACK:
			pPlayParams = pStandardClearPlayParams;
			break;
		case META_ACTION_TYPE_GENERAL:
			pPlayParams = NULL;
			break;
		default:
			metaStatus = META_FAILURE;
			META_PRINT_ERROR_1( "unexpected actionTyoe %d", actionType);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "failed call to MetaUtlAcquireContextSem, status = %d",
							metaStatus);
		}
		else
		{
			/* Make note to release semaphore at end */
			bAcquiredSemaphore = XTRUE;
		}
	}

	/*** START of Critical Section ***/
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaManStartPlay(	pConnectionHandle,
										src_url,
										dest_url,
										pPlayParams,
										actionType,
										&playConHandle);
	}

	/*
	  If we started successfully, get the Context Descriptor and initialize
	  the attachment count.
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(playConHandle, &pPlayContext);

		if (metaStatus != META_SUCCESS)
		{
			MetaManStopPlay(playConHandle);
		}
		else
		{
			bGotContext = XTRUE;
			pPlayContext->playStateNotify = fnPlayStateNotify;
		}
	}
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_2( "(con=0x%lx); play=%u.",
					  playConHandle,
					  pPlayContext->playAttachCount);
		pPlayContext->playConHandle							= playConHandle;
		pPlayContext->playAttachCount						= 1;
		pPlayContext->rangeMode								= META_PLAYBACK_RANGE_MODE_NORMAL;
		pPlayContext->isRangeReported						= XFALSE;
		pPlayContext->syncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
		pPlayContext->asyncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
		pPlayContext->errorType								= META_ERROR_CONTEXT_FAILURE; /* This is the only defined error type */
		pPlayContext->bDoingKipul							= XFALSE;

		/*
		  Save the notification functions.
		 */
		pPlayContext->fnPlaybackErrorNotify	= fnErrorNotify;
		pPlayContext->fnPlaybackRangeNotify	= fnRangeNotify;
		pPlayContext->fnPlayStopNotify = fnPlayStopNotify;

		/*
		  Initialize current position.
		*/
        META_PRINT_DEBUG_1( "con=0x%lx set the current pos to invalid value",
					pPlayContext->playConHandle);

		MetaUtlSetInvalidUI64(&pPlayContext->currentPacket);
		MetaUtlSetInvalidUI64(&pPlayContext->currentTime);

		/*
		  Unless this is a data-only Playback,
			-- initialize current position and range allowed by the Verifier.
			-- call each of the open notification functions, in reverse order of
			   registration.
		 */
		if (pConnectionHandle)
		{
			pPlayContext->callbackCount[META_SUP_STATE_OPEN]				= 0;
			pPlayContext->shouldCallNotifyFunc								= XTRUE;
			pPlayContext->connectionHandle									= *pConnectionHandle;
            pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]		= XFALSE;
			pPlayContext->bDoneWithAsyncKipulIfNeeded						= XTRUE;
			pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN]	= 0;
			pPlayContext->numKipulCallbacksToWaitForOnError					= 0;
			numNotifyFuncIndex												= 0;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;
			for (ppPlayNotifyFunction  = &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-1];
				 (ppPlayNotifyFunction >= &afnPlayStateNotifyFunction[0]) && (metaStatus == META_SUCCESS);
				 ppPlayNotifyFunction--)
			{
				fnOpenPlayNotify = (*ppPlayNotifyFunction)->fnOpenPlayNotify;
				numNotifyFuncIndex++;
				if(fnOpenPlayNotify != NULL)
				{
					metaStatus = (*fnOpenPlayNotify) (playConHandle, *pConnectionHandle, src_url, dest_url);
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(metaStatus == META_SUCCESS)
						&&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN] ++;
					}
				}
			}

			/*** END of Critical Section ***/
			if (bAcquiredSemaphore == XTRUE)
			{
				if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
				{
					metaStatus = tempStatus;
				}
				bAcquiredSemaphore = XFALSE;
			}

			/*
				If one of the notification functions failed, call the closeNotify function of all
				the successful notification functions previous to the failed one
			*/
			if (metaStatus != META_SUCCESS)
			{
				pPlayContext->bDoingKipul			= XTRUE;
				/*
					Call closePlayNotify for all the successful openPlayNotify functions
					in reverse order of the openPlayNotify

					Start the pointer at the last successful notification function

				*/
				for (ppPlayNotifyFunction= &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-numNotifyFuncIndex+1];
					 ppPlayNotifyFunction <= &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-1];
					 ppPlayNotifyFunction++)
				{
					fnClosePlayNotify = (*ppPlayNotifyFunction)->fnCloseNotify;
       				if(fnClosePlayNotify != NULL)
       				{
						tempMetaStatus = (*fnClosePlayNotify) (playConHandle);
						/*
							Wait for asynchronous callback from notification function
							ONLY if the synchronous call was successful, as it is
							assumed that if the synchronous call fails, the task didn't
							get the message and thus won't call the callback
						*/
						if (	(tempMetaStatus == META_SUCCESS)
							 &&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
						   )
						{
							pPlayContext->bDoneWithAsyncKipulIfNeeded = XFALSE;
	    					pPlayContext->numKipulCallbacksToWaitForOnError ++;
						}
       				}
				}

				/*
					TBD
					Not calling MetaPlayDetach here since it will call also MetaMfsReportPlayStopped,
					but MetaMfsClosePlaybackSession will be called from meta_prp.c above (as it
					does not know if we got this far in meta_sup or not...)

				*/
				MetaManStopPlay(playConHandle);
				pPlayContext->syncStatus[META_SUP_STATE_OPEN] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (playCallbackCount[META_SUP_STATE_OPEN] == pPlayContext->callbackCount[META_SUP_STATE_OPEN])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN] == pPlayContext->callbackCount[META_SUP_STATE_OPEN])
					&& (pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pPlayContext->playStateNotify)
				{
					META_PRINT_DEBUG_1( "con=0x%lx state META_STATE_OPEN",
								  playConHandle);

					/*
						If there was a synchronous error, meta_prp expects to get a bad return synchronously
						but a good return asynchronously.
						[This means that it will never be "notified" of an asynchronous error
						that occurs together with a synchronous error (the case that this could happen is:
							Notification A - async
							Notification B
							If A is synchronously successful, but B fails synchronously before the async
							of A comes in, but when the async of A comes in it is also failure.
							It does not matter that meta_prp is not notified of this, since kipul of it is
							done anyway as a result of the sync failure of B. ]

						If there was no synchronous error, return the actual asynchronous status.
					*/
					if (pPlayContext->syncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
					{
						statusToNotify = META_SUCCESS;
					}
					else
					{
						statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_OPEN];
					}

					(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_OPEN,
										META_PREPARE_ACTIVITY_UNDEF,
										statusToNotify,
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
				}
				pPlayContext->callbackCount[META_SUP_STATE_OPEN]			= 0;
				pPlayContext->bDoingKipul									= XFALSE;
				pPlayContext->syncStatus[META_SUP_STATE_OPEN]				= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_OPEN]				= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]	= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else
		{
			pPlayContext->shouldCallNotifyFunc = XFALSE;
		}
	}

	/*** END of Critical Section ***/
	if (bAcquiredSemaphore == XTRUE)
	{
		if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
		{
			metaStatus = tempStatus;
				/* TBD - kipul of notification functions? MetaManStopPlay??   */
		}
	}

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Don't generate a callback for a minimal playback.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.

		To determine if it is minimal playback, pConnectionHandle is checked
		instead of (pPlayContext->shouldCallNotifyFunc == XTRUE) since we might
		not have arrived at the code of setting pPlayContext->shouldCallNotifyFunc.

		If there was a synchronous error, meta_prp expects to get a bad return synchronously
		but a good return asynchronously.
	  */
	if (	(bGenerateCallback == XTRUE)
		 &&	(pConnectionHandle)
	   )
	{
		if(bGotContext == XTRUE)
		{
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1(
								"generating callback as a result of error "
								"con=0x%lx state META_STATE_OPEN",
								playConHandle);
				(*(pPlayContext->playStateNotify)) (playConHandle,
													pPlayContext->connectionHandle,
													META_STATE_OPEN,
													META_PREPARE_ACTIVITY_UNDEF,
													META_SUCCESS,
													pPlayContext->errorType,
													pPlayContext->currentPacket,
													pPlayContext->currentTime);
			}
		}
		else
		{
			if (fnPlayStateNotify)
			{
				META_PRINT_DEBUG_0(
								"generating callback as a result of error, don't have context! "
								"state META_STATE_OPEN");

				(*fnPlayStateNotify) (playConHandle,
														*pConnectionHandle,
														META_STATE_OPEN,
														META_PREPARE_ACTIVITY_UNDEF,
														META_SUCCESS,
														META_ERROR_CONTEXT_FAILURE,
														zero64,
														zero64);
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		*pPlayConHandle = playConHandle;
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupPreparePlayback	(META_CONTEXT				playConHandle,
									 META_PREPARE_ACTIVITY		prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaSupPreparePlayback");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_PLAY_CONTEXT			   *pPlayContext;
	META_PLAY_STATE_NOTIFY_FUNCS  **ppPlayNotifyFunction;
	META_FN_PREPARE_NOTIFY			fnPreparePlayNotify;
	META_FN_FREE_NOTIFY				fnFreePlayNotify;
	int								numNotifyFuncIndex;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;
	META_STATUS						statusToNotify;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;

	/*
	  Get the Context, returning on error.
	 */
	metaStatus = getPlayContext(playConHandle, &pPlayContext);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to getPlayContext, status=%d",
						metaStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

	if (metaStatus == META_SUCCESS)
	{
		pPlayContext->bDoingKipul		= XFALSE;
		/*
		  Unless this is a data-only playback, call each of the prepare play
		  notification functions, in reverse order of registration.
		 */
		if (pPlayContext->shouldCallNotifyFunc == XTRUE)
		{
			pPlayContext->callbackCount[META_SUP_STATE_PREPARE]					= 0;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]		= XFALSE;
			pPlayContext->bDoneWithAsyncKipulIfNeeded							= XTRUE;
			pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE]	= 0;
			pPlayContext->numKipulCallbacksToWaitForOnError						= 0;
			pPlayContext->syncStatus[META_SUP_STATE_PREPARE]					= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_PREPARE]					= META_SUCCESS;
			numNotifyFuncIndex													= 0;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppPlayNotifyFunction  = &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-1];
				 (ppPlayNotifyFunction >= &afnPlayStateNotifyFunction[0]) && (metaStatus == META_SUCCESS);
				ppPlayNotifyFunction--)
			{
				fnPreparePlayNotify = (*ppPlayNotifyFunction)->fnPreparePlayNotify;
				numNotifyFuncIndex++;
				if(fnPreparePlayNotify != NULL)
				{
					metaStatus = (*fnPreparePlayNotify) (playConHandle, prepareActivity);
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(metaStatus == META_SUCCESS)
						&&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE] ++;
					}
				}
			}

			/*
				If one of the notification functions failed, call the freeNotify function of all
				the successful notification functions previous to the failed one
			*/
			if (metaStatus != META_SUCCESS)
			{
				pPlayContext->bDoingKipul = XTRUE;

				/*
					Call freePlayNotify for all the successful preparePlayNotify functions
					in reverse order of the preparePlayNotify

					Start the pointer at the last successful notification function
				*/
				for (ppPlayNotifyFunction= &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-numNotifyFuncIndex+1];
					 ppPlayNotifyFunction <= &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-1];
					 ppPlayNotifyFunction++)
				{
					fnFreePlayNotify = (*ppPlayNotifyFunction)->fnFreeNotify;
       				if(fnFreePlayNotify != NULL)
       				{
						tempMetaStatus = (*fnFreePlayNotify) (playConHandle);
						/*
							Wait for asynchronous callback from notification function
							ONLY if the synchronous call was successful, as it is
							assumed that if the synchronous call fails, the task didn't
							get the message and thus won't call the callback
						*/
						if (	(tempMetaStatus == META_SUCCESS)
							 &&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
						   )
						{
							pPlayContext->bDoneWithAsyncKipulIfNeeded = XFALSE;
    						pPlayContext->numKipulCallbacksToWaitForOnError ++;
						}
					}
				}
				/* save status in descriptor so async notification will know that some failed */
				 pPlayContext->syncStatus[META_SUP_STATE_PREPARE] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (playCallbackCount[META_SUP_STATE_PREPARE] == pPlayContext->callbackCount[META_SUP_STATE_PREPARE])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE] == pPlayContext->callbackCount[META_SUP_STATE_PREPARE])
					&& (pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
					)
				)

			/*
				NOTE: meta_prp calls this with only one prepare activity, so always do
				the code below (as opposed to MetaSupPrepareRecord, which is called for two
				activities, and the callback should only be for one of the activities).
			*/
			{
				NDS_OS_Exit_Critical();
				if (pPlayContext->playStateNotify)
				{
					META_PRINT_DEBUG_1( "con=0x%lx state META_STATE_PREPARE",
								  playConHandle);

					if (pPlayContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
					{
						statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_PREPARE];
					}
					else
					{
						statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_PREPARE];
					}

					(*(pPlayContext->playStateNotify)) (playConHandle,
									pPlayContext->connectionHandle,
									META_STATE_PREPARE,
									prepareActivity,
									statusToNotify,
									pPlayContext->errorType,
									pPlayContext->currentPacket,
									pPlayContext->currentTime);
				}
				pPlayContext->callbackCount[META_SUP_STATE_PREPARE]				= 0;
				pPlayContext->bDoingKipul										= XFALSE;
				pPlayContext->syncStatus[META_SUP_STATE_PREPARE]				= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_PREPARE]				= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]	= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
	}

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if(bGenerateCallback == XTRUE)
	{
		if(bGotContext == XTRUE)
		{
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1(
								"generating callback as a result of error "
								"con=0x%lx state META_STATE_PREPARE",
								playConHandle);

				(*(pPlayContext->playStateNotify)) (playConHandle,
													pPlayContext->connectionHandle,
													META_STATE_PREPARE,
													prepareActivity,
													metaStatus,
													pPlayContext->errorType,
													pPlayContext->currentPacket,
													pPlayContext->currentTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				Note that in MetaSupAsyncPreparePlayback we checked that we
				could get the context, so if we could get it there, we should
				be able to get it here.
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the prepare activity will "
								"be stuck!!!  ",
								playConHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupRunPlayback	(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupRunPlayback");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_PLAY_CONTEXT			   *pPlayContext;
	META_PLAY_STATE_NOTIFY_FUNCS  **ppPlayNotifyFunction;
	META_FN_RUN_NOTIFY				fnRunPlayNotify;
	META_FN_STOP_NOTIFY				fnStopPlayNotify;
	int								numNotifyFuncIndex;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;
	META_STATUS						statusToNotify;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;

	/*
	  Get the Context, returning on error.
	 */
	metaStatus = getPlayContext(playConHandle, &pPlayContext);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to getPlayContext, status=%d",
							metaStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

	if (metaStatus == META_SUCCESS)
	{
		pPlayContext->bDoingKipul		= XFALSE;
		/*
		  Unless this is a data-only playback, call each of the run play
		  notification functions, in reverse order of registration.
		 */
		if (pPlayContext->shouldCallNotifyFunc == XTRUE)
		{
			pPlayContext->callbackCount[META_SUP_STATE_RUN]					= 0;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN]		= XFALSE;
			pPlayContext->bDoneWithAsyncKipulIfNeeded						= XTRUE;
			pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN]	= 0;
			pPlayContext->numKipulCallbacksToWaitForOnError					= 0;
			pPlayContext->syncStatus[META_SUP_STATE_RUN]					= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_RUN]					= META_SUCCESS;
			numNotifyFuncIndex												= 0;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppPlayNotifyFunction  = &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-1];
				 (ppPlayNotifyFunction >= &afnPlayStateNotifyFunction[0]) && (metaStatus == META_SUCCESS);
				 ppPlayNotifyFunction--)
			{
				fnRunPlayNotify = (*ppPlayNotifyFunction)->fnRunPlayNotify;
				numNotifyFuncIndex++;
				if(fnRunPlayNotify != NULL)
				{
					metaStatus = (*fnRunPlayNotify) (playConHandle);
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(metaStatus == META_SUCCESS)
						&&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN] ++;
					}
				}
			}

			/*
				If one of the notification functions failed, call the stopNotify function of all
				the successful notification functions previous to the failed one
			*/
			if (metaStatus != META_SUCCESS)
			{
				pPlayContext->bDoingKipul = XTRUE;
				/*
					Call stopPlayNotify for all the successful runPlayNotify functions
					in reverse order of the runPlayNotify

					Start the pointer at the last successful notification function
				*/
				for (ppPlayNotifyFunction= &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-numNotifyFuncIndex+1];
					 ppPlayNotifyFunction <= &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions-1];
					 ppPlayNotifyFunction++)
				{
					fnStopPlayNotify = (*ppPlayNotifyFunction)->fnStopNotify;
       				if(fnStopPlayNotify != NULL)
       				{
						tempMetaStatus = (*fnStopPlayNotify) (playConHandle);
						/*
							Wait for asynchronous callback from notification function
							ONLY if the synchronous call was successful, as it is
							assumed that if the synchronous call fails, the task didn't
							get the message and thus won't call the callback
						*/
						if (	(tempMetaStatus == META_SUCCESS)
							 &&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
						   )
						{
							pPlayContext->bDoneWithAsyncKipulIfNeeded = XFALSE;
    						pPlayContext->numKipulCallbacksToWaitForOnError ++;
						}
       				}
				}
				pPlayContext->syncStatus[META_SUP_STATE_RUN] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (playCallbackCount[META_SUP_STATE_RUN] == pPlayContext->callbackCount[META_SUP_STATE_RUN])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN] == pPlayContext->callbackCount[META_SUP_STATE_RUN])
					&& (pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pPlayContext->playStateNotify)
				{
					META_PRINT_DEBUG_1( "MetaSupRunPlayback: con=0x%lx state META_STATE_RUN",
								  playConHandle);

					/*
						If there is synchronous error, notify about it, otherwise
						notify about asynchronous error.
					*/
					if (pPlayContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
					{
						statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_RUN];
					}
					else
					{
						statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_RUN];
					}

					(pPlayContext->playStateNotify) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_RUN,
										META_PREPARE_ACTIVITY_UNDEF,
										statusToNotify,
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
				}
				pPlayContext->callbackCount[META_SUP_STATE_RUN]				= 0;
				pPlayContext->bDoingKipul									= XFALSE;
				pPlayContext->syncStatus[META_SUP_STATE_RUN]				= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_RUN]				= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN]	= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
	}

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if (bGenerateCallback == XTRUE)
	{
		if (bGotContext == XTRUE)
		{
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1(
								"MetaSupRunPlayback: generating callback as a result of error "
								"con=0x%lx state META_STATE_RUN",
								playConHandle);

				(*(pPlayContext->playStateNotify)) (playConHandle,
													pPlayContext->connectionHandle,
													META_STATE_RUN,
													META_PREPARE_ACTIVITY_UNDEF,
													metaStatus,
													pPlayContext->errorType,
													pPlayContext->currentPacket,
													pPlayContext->currentTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				Note that in MetaSupAsyncRunPlayback we checked that we
				could get the context, so if we could get it there, we should
				be able to get it here.
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "MetaSupRunPlayback con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the run activity will "
								"be stuck!!!  ",
								playConHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupTruncateByPacket	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		lastPacket,
									 META_TIME				*pLastTime)
{
	META_DEBUG_DEFINE_FUNC("MetaSupTruncateByPacket");
	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	META_TIME				lastTime;
	MASTER_CONTEXT_INFO		masterConInfo;
	int						i;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_PACKET_NUM			lastRecordedPacket;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = MetaUtlAddActiveOperation(masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_TRUNCATE);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	}

	/*
		Getting the time of truncate point before truncating
		It is assumed that lastPacket
	*/
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaIndexGetTime(masterConInfo.playConHandle, lastPacket, &lastTime);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaManFlushRecord(masterConHandle, XFALSE);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaManTruncateByPacket(masterConHandle, lastPacket, lastTime);
	}
	else if (metaStatus == META_WARN_AFTER_END)
	{
#ifndef META_NON_DEBUG
		/*
		  We don't check status, as we need the last recoreded packet number only for debug purpose.
		*/
		MetaIndexGetLastRecordedPacketAndTimeByMaster(masterConHandle, &lastRecordedPacket, NULL);
#endif

		META_PRINT_ERROR_3(
					 "MetaSupTruncateByPacket: mCon(0x%lx) - Given packet[%s] is greater"
					 " than last recorded packet[%s]",
					 masterConHandle,
					 MetaUtlXi64ToHex(lastPacket, hex64Buffer1),
					 MetaUtlXi64ToHex(lastRecordedPacket, hex64Buffer2));
	}

	if (metaStatus == META_SUCCESS)
	{
		if (pLastTime)
		{
			*pLastTime = lastTime;
		}

		metaStatus = MetaManFlushRecord(masterConHandle, XFALSE);
	}

	if (metaStatus == META_SUCCESS)
	{
		for (i=0; i<MAX_TRUNCATE_NOTIFY_FUNCS; i++)
		{
			if(fnTruncateNotifyFunction[i] != NULL)
			{
			/*
				Calling truncate notification must be after adding the last
				entry to the index file.
			*/
				(*(fnTruncateNotifyFunction[i] ))(masterConHandle, lastPacket);
			}
		}
	}

	tempStatus = MetaUtlRemoveActiveOperation(masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_TRUNCATE);
	if ((tempStatus != META_SUCCESS) && (metaStatus == META_SUCCESS))
	{
		metaStatus = tempStatus;
	}


	return(metaStatus);

}



#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSupDivideRecord	(META_CONTEXT			srcMasterConHandle,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDstMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupDivideRecord");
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
	for (ppRecordNotifyFunctions = &aActiveRecordNotifyFunctions[0];
		 ppRecordNotifyFunctions < &aActiveRecordNotifyFunctions[numActiveRecordNotifyFunctions];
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
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaSupStartConversion	(META_FILE_DIR				directoryHandle,
									 META_FN_CONVERT_END		fnConvertEnd,
									 META_FN_CONVERT_PROG		fnConvertProgress,
									 META_CONTEXT			   *pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupStartConversion");
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_CONTEXT				masterConHandle;
	MASTER_CONTEXT_INFO			masterConInfo;
	XBOOL						canOpen;

	if (ConvertHandlerFunction == NULL)
	{
		META_PRINT_FATAL_0( "MetaSupStartConversion: No Conversion Function registered!");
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
		META_PRINT_DEBUG_2( "MetaSupStartConversion(con=0x%lx); rec=0x%lx",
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
									META_PACKET_NUM			truncateOffset,
									META_TIME			   *pLastTime)
{
	META_DEBUG_DEFINE_FUNC("MetaSupTruncateByPacketByDir");
	META_STATUS			metaStatus;
	META_STATUS			tempStatus;
	META_CONTEXT		masterConHandle;
#ifdef META_BUILD_LEGACY
	META_FILE_OFF		fileLength;
	META_TIME			lastTime;
	META_PACKET_NUM		lastPacket;
#endif
	MASTER_CONTEXT_INFO	masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

    META_PRINT_DEBUG_1(
				 "MetaSupTruncateByPacketByDir: truncate offset %s",
                 MetaUtlXi64ToHex(truncateOffset, hex64Buffer1));

	/*	The following check is inside ifdef META_BUILD_LEGACY, because MetaSupTruncateByPacketByDir
		can be called in XTV6 from meta_srv (MetaTruncateByPacket) and not only from
		MetaSupGetSafeLastTimeAndPacket.
		In Fusion it is called only from MetaSupGetSafeLastTimeAndPacket.
		The commented code (below) is already performed in MetaSupGetSafeLastTimeAndPacket
		before calling this API - thus there is no need to run it again.
	*/
#ifdef META_BUILD_LEGACY
	/* check if DESC2 file exists */
	metaStatus = MetaBufGetFileLengthByDir(
								directoryHandle,
								META_DESC2_FILE,
								&fileLength);

	if (metaStatus != META_SUCCESS)
	{
		/* DESC2 doesn't exist. Check if DESC3 file exists (i.e xmz) */
		metaStatus = MetaBufGetFileLengthByDir(
								directoryHandle,
								META_DESC3_FILE,
								&fileLength);
		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_WARN_0("MetaSupTruncateByPacketByDir: xmz backup file exists, renaming it to xme.");
			/* rename the xmz backup file to xme */
			metaStatus = MetaBufRecoverFileByDir(directoryHandle,
				                                 META_DESC3_FILE,
				                                 META_DESC2_FILE);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
					"MetaSupTruncateByPacketByDir: rename xmz to xme failed. Returned error = %d",
					status);
			}
		}
	}

	/*
	  DESC2 file exists => the recording was not stopped properly, so we should
	  rename the backup file to the descriptor file.

	  In Fusion, this should NOT happen since MetaSupGetSafeLastTimeAndPacket should have
	  already been called.
	 */
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_WARN_0(
					 "MetaSupTruncateByPacketByDir: backup file exists");

		metaStatus = getSafeLastTimeAndPacket(directoryHandle, fileLength, &lastTime, &lastPacket);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1(
				"MetaSupTruncateByPacketByDir: getSafeLastTimeAndPacket returned"
				" error = %d",
				metaStatus);
			return(metaStatus);
		}

		/* if last safe time is before the truncate offset, return error */
		if (!XI64GE(&lastPacket, &truncateOffset))
		{
			META_PRINT_ERROR_1(
				"MetaSupTruncateByPacketByDir: last safe time is before the truncation offset "
				"error = %d",
				metaStatus);
			return(metaStatus);
		}
	}
#endif

	/*** START of Critical Section ***/

	/* Perform the truncation itself */
	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if ((metaStatus = MetaManAppendRecord(
								directoryHandle,
								pStandardRecordParams,
								Invalid64,
								META_ACTION_TYPE_RECORD,
								&masterConHandle)) != META_SUCCESS)
	{
		/* this recording is unrecoverable */
		META_PRINT_ERROR_1(
			"MetaSupTruncateByPacketByDir: MetaManAppendRecord returned error = %d",
			metaStatus);
		MetaUtlReleaseContextSem(META_NULL_HANDLE);
		return(metaStatus);
	}

	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
													XTRUE,
													&masterConInfo)) != META_SUCCESS)
	{
		/* this recording is unrecoverable */
		META_PRINT_ERROR_1(
			"MetaSupTruncateByPacketByDir: MetaUtlGetMasterContextInfo returned error = %d",
			metaStatus);
		MetaUtlReleaseContextSem(META_NULL_HANDLE);
		return(metaStatus);
	}

	if ((metaStatus == META_SUCCESS)&&
		(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE))
	{
		metaStatus = MetaManSetMblockPropertiesForAppend (masterConHandle);
	}

	/* Truncate the files at the truncate point */
	if ((metaStatus =  MetaSupTruncateByPacket(masterConHandle,
											   truncateOffset,
											   pLastTime)) != META_SUCCESS)

	{
		META_PRINT_ERROR_1(
					"MetaSupTruncateByPacketByDir: "
					"MetaSupTruncateByPacket returned error = %d",
					metaStatus);
	}

	if ((metaStatus == META_SUCCESS)&&
		(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE))
	{
		metaStatus = MetaManUpdateLastEntryToLastMblock (masterConHandle);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1(
			"MetaSupTruncateByPacketByDir: MetaManUpdateLastEntryToLastMblock returned error = %d",
			metaStatus);
	}

	if ((tempStatus = MetaManStopRecord(masterConHandle, XTRUE)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1(
			"MetaSupTruncateByPacketByDir: MetaManStopRecord returned error = %d",
			metaStatus);
		metaStatus = tempStatus;
	}

	/*** END of Critical Section ***/
	if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		metaStatus = tempStatus;
	}

	META_PRINT_DEBUG_1(
		         "MetaSupTruncateByPacketByDir: last time %s",
                 MetaUtlXi64ToHex(*pLastTime, hex64Buffer1));

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupGetSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
											 META_TIME		   *pLastTime,
											 META_PACKET_NUM   *pLastPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetSafeLastTimeAndPacket");
	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	XBOOL					bSemAcquired;
	META_CONTEXT			masterConHandle;
	META_FILE_OFF			fileLength;
	META_TIME				lastTime;
	META_PACKET_NUM			lastPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/* check if DESC2 file exists */
	metaStatus = MetaBufGetFileLengthByDir(
								directoryHandle,
								META_DESC2_FILE,
								&fileLength);

	if (metaStatus != META_SUCCESS)
	{
		/* DESC2 doesn't exist. Check if DESC3 file exists (i.e xmz) */
		metaStatus = MetaBufGetFileLengthByDir(
									directoryHandle,
									META_DESC3_FILE,
									&fileLength);
		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_WARN_0("xmz backup file exists, renaming it to xme.");
			/* rename the xmz backup file to xme */
			metaStatus = MetaBufRecoverFileByDir(directoryHandle,
												META_DESC3_FILE,
												META_DESC2_FILE);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1("Rename xmz to xme failed. Returned error = %d", metaStatus);
			}
		}
	}

	/*
		DESC2 file exists => the recording was not stopped properly, so we should
	  	rename the backup file to the descriptor file, take 30 seconds (2 flush periods)
		step back to ensure that the data is coherent and perform truncate in order to
	  	synchronize between the index/assignment/value file with the descriptor
	  	file.
	 */
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_0("Backup file exists");

		metaStatus = getSafeLastTimeAndPacket(directoryHandle, fileLength, &lastTime, &lastPacket);
		if (metaStatus != META_SUCCESS)
		{
            META_PRINT_ERROR_1("getSafeLastTimeAndPacket returned error = %d", metaStatus);
		}

		/*
		  If last safe packet is greater than 0, perform truncate in order to
		  synchronize between the index/assignment/value file with the
		  descriptor file.

		  The descriptor back up file (xme) will be deleted as part
		  of MetaManStopRecord (that is called from MetaSupTruncateByPacketByDir)
		*/
		if (metaStatus == META_SUCCESS)
		{
			if (!XI64GE(&Zero64, &lastPacket))
			{
				if ((metaStatus = MetaSupTruncateByPacketByDir(directoryHandle,
														  lastPacket,
														  &lastTime)) != META_SUCCESS)
				{
					META_PRINT_ERROR_1("MetaSupTruncateByPacketByDir returned error %d", metaStatus);
				}
			}
		}

		/*	Check if we are about to return a failure status -
				if there is a backup file - we want to delete it.
			The error status we return is ignored by MFS. Since nothing had happened
			and the shrec is still marked as open, the MFS will try to recover it every boot.
			Because we didn't rename the XMD but rather copied it from XME - we might still
			have a backup file (in case a failure occurred before metaManStopRecord was called)
			and we will try to recover again every time (assuming the reason for the failure is real - we will
			never succeed to recover).
			By removing the backup file - we keep the original behavior of MDI in this case (on 2nd recovery)-
			i.e returning META_SUCCES and the last time and pkt of the recording.
		*/

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1("Recovery failed for dir = %s, checking for existing of XME...",
							   (char*)directoryHandle);

			bSemAcquired = XFALSE;

			tempStatus = MetaBufGetFileLengthByDir(
										directoryHandle,
										META_DESC2_FILE,
										&fileLength);

			/*	XME exists - need to delete it	*/
			if (tempStatus == META_SUCCESS)
			{
				META_PRINT_DEBUG_1("Recovery failed for dir = %s, XME exist. Deleting XME",
								  (char*)directoryHandle);

				tempStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
			}

			if (tempStatus == META_SUCCESS)
			{
				bSemAcquired = XTRUE;
				/*** START of Critical Section ***/
				tempStatus = MetaManAppendRecord(directoryHandle,
												pStandardRecordParams,
												Invalid64,
												META_ACTION_TYPE_RECORD,
												&masterConHandle);
			}

			if (tempStatus == META_SUCCESS)
			{
				/*	The call to MetaManStopRecord with "bDeleteBackupFile=XTRUE" will
					delete the XME. No point in calling MetaBufDeleteFile separately
					since that will cause acquire+release the semaphore twice (since a
					seperate call to MetaBufDeleteFile doesn't require the start/stop semaphore)
					and we still need to call MetaManStopRecord anyway...
				*/
				MetaManStopRecord(masterConHandle, XTRUE);/*lint !e534 We don't need the function's return value, so we ignore it */
			}
			if (bSemAcquired == XTRUE)
			{
				/*** END of Critical Section ***/
				MetaUtlReleaseContextSem(META_NULL_HANDLE);/*lint !e534 We don't need the function's return value, so we ignore it */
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
		metaStatus = MetaBufGetFileLengthByDir(
									directoryHandle,
									META_DESC_FILE,
									&fileLength);
		/* if file exists and is non-zero length */
		if (	(metaStatus == META_SUCCESS)
			&&	(!XI64Equal0(&fileLength))
		   )
		{
			if ((metaStatus = MetaSupConvertFileTime(
												directoryHandle,
												META_ORIGIN_END,
												Zero64,
												&lastTime,
												&lastPacket)) != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
					"MetaSupGetSafeLastTimeAndPacket: MetaSupConvertFileTime"
					" returned error %d",
					metaStatus);
			}
		}
		else
		{
			/*
				The recording was so short that there was not even a single flush.
				Return lastTime and lastPacket of 0
			*/
			META_PRINT_DEBUG_0( "MetaSupGetSafeLastTimeAndPacket: xme does not exist "
							"and xmd is empty. Setting lastTime and lastPacket to 0");
			XI64SetLong(&lastTime, 0, 0);
			XI64SetLong(&lastPacket, 0, 0);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if(pLastTime)
		{
			*pLastTime = lastTime;
		}
		if(pLastPacket)
		{
			*pLastPacket = lastPacket;
		}

		META_PRINT_DEBUG_2(
			"MetaSupGetSafeLastTimeAndPacket: last time %s , last packet %s",
			pLastTime?MetaUtlXi64ToHex(*pLastTime, hex64Buffer1):"null",
			pLastPacket?MetaUtlXi64ToHex(*pLastPacket, hex64Buffer2):"null");
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupAttachRecordData	(META_FILE_DIR				directoryHandle,
									 META_CONTEXT			   *pMasterConHandle)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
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


	/*TBD - inside the critical section?  Ronni - move this out to a separate function */
	/* Before this function, check if it is record and opening for gc or the opposite,
		but do not allow two of teh same type
	*/

	metaStatus = attachRecordData(directoryHandle, META_ACTION_TYPE_RECORD, Invalid64, pMasterConHandle);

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
META_STATUS MetaSupGetLastTimeAndPacket(META_FILE_DIR		directoryHandle,
										XCONNECTION			connectionHandle,
										XBOOL				bRecordEntry,
										META_TIME			*pTime,
										META_PACKET_NUM		*pPacketNumber)

{
	META_DEBUG_DEFINE_FUNC("MetaSupGetLastTimeAndPacket");
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	META_CONTEXT				masterConHandle;
	XBOOL						canOpen;
	XBOOL						recordingIsActive;
	XI64						zero64;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_TIME				    initialTime;
	META_PACKET_NUM				initialPacket;
	META_TIME				    lastCachedTime;
	META_PACKET_NUM				lastCachedPacket;
	META_TIME				    timeDiff;
	XULONG						timeDiffLow;
	XLONG						timeDiffHigh;
	XBOOL						filesAreOpen;
	SUP_MASTER_CONTEXT			*pMasterContext;
	XBOOL						bSemaphoreAcquired;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64		            hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	recordingIsActive	= XFALSE;
	bSemaphoreAcquired	= XFALSE;
	filesAreOpen		= XFALSE;

	metaStatus = META_SUCCESS;

	/*
	  If the MDI is terminating, do not attach to a playback.
     */
	MetaUtlCanOpenNewContext (&canOpen);
	if(canOpen == XFALSE)
	{
		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
	}

	/*** START of Critical Section ***/
	if (metaStatus == META_SUCCESS)
	{
		bSemaphoreAcquired = XTRUE;

		/* there is no directoryHandle use the xconnection
			(assuming that the xconnection is initialized, since there is no invalid value for xconnection) */
		if (directoryHandle == 0)
		{
			metaStatus = MetaGetContext(connectionHandle, &masterConHandle);

			if (metaStatus == META_SUCCESS)
			{
				filesAreOpen = XTRUE;

				if(!META_IS_MASTER_HANDLE(masterConHandle))
				{
					META_PRINT_ERROR_1("META_ENSURE_MASTER con 0x%lx: expected Master Handle given Play Handle",
						   				masterConHandle);
					metaStatus = META_FAIL_INVALID_CONTEXT;
				}
			}
		}
		else
		{
			metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle);
			if (metaStatus == META_SUCCESS)
			{
				filesAreOpen = XTRUE;
			}
			else if (metaStatus == META_FAIL_FILE_NOT_OPEN)
			{
				/*
					Files have been closed; this is a valid state
					as files are allowed to be closed when calling
					this function
				*/
				filesAreOpen = XFALSE;
				metaStatus = META_SUCCESS;
			}
			else
			{
				META_PRINT_DEBUG_2(
								"MetaSupGetLastTimeAndPacket(con=0x%lx);"
								"MetaFilesGetMasterContext retured %d",
								masterConHandle,
								metaStatus);
			}
		}
	}

	/*
		The way the information of last time and packet is gotten
		depends on the state that we are in:

		Files open -
			Active recording -
				state Running		- MetaRspGetLastRaspEvent					(1)
				state not Running	-
					got a RASP event - MetaIndGetLastRecordedPacketAndTime		(2)
					got NO RASP events - Return Invalid time and packet			(3)
			No active recording - call MetaIndGetLastRecordedPacketAndTime		(4)

		Files closed - call MetaSupConvertFileTime								(5)
	*/

	if (	(metaStatus == META_SUCCESS)
		 &&	(filesAreOpen == XTRUE)
	   )
	{
		metaStatus = MetaUtlGetMasterContextInfo (masterConHandle,
													  XTRUE,
													  &masterConInfo);
		if (	(metaStatus == META_SUCCESS)
			 && (masterConInfo.contextModes & META_RECORD_MODE)
		   )
		{
			/* There is an active recording */
			metaStatus = getMasterContext(masterConHandle, &pMasterContext);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_DEBUG_2( "MetaSupGetLastTimeAndPacket(con=0x%lx); getMasterContext retured %d",
							  masterConHandle,
							  metaStatus);
			}
			/* check if we are in running state */
			if (	(metaStatus == META_SUCCESS)
				 && (pMasterContext->bRecordRunning == XTRUE)
			   )
			{
				/* we are in running state */
				/* this is case (1) */


				/*
				  Retrieve the append point if exists in order to add it
				  to the last rasp time.
				*/
				metaStatus = MetaIndexGetRecordInitialPosByMaster(
											masterConHandle,
											&initialPacket,
											&initialTime);

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaRspGetLastRaspEvent(masterConHandle,
														 pTime,
														 pPacketNumber);
				}

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaIndexGetLastCachedEntry(masterConHandle,
															 &lastCachedTime,
															 &lastCachedPacket);
				}

				if (metaStatus == META_SUCCESS)
				{
					/* Adding the append point to the rasp event */
					XI64Add(pTime, pTime, &initialTime);
					XI64Add(pPacketNumber, pPacketNumber, &initialPacket);

					META_PRINT_DEBUG_6(
						"MetaSupGetLastTimeAndPacket(con=0x%lx, dir=%s):"
						" lastRaspTime=%s, lastRaspPacket=%s"
						"  initialPacket=%s, initialTime=%s",
						masterConHandle,
						(char*)directoryHandle,
						MetaUtlXi64ToHex(*pTime, hex64Buffer),
						MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2),
						MetaUtlXi64ToHex(initialPacket, hex64Buffer3),
						MetaUtlXi64ToHex(initialTime, hex64Buffer4));


					/*
					  This function must return consistent data, so we must store
					  an entry at the time and packet returned.
					  We get the last entry from meta_ind, either from the cache
					  or if the cache is empty then the lastRecordEnt.

					  +) In case the last rasp event is MORE than
					  	META_INDEX_ENTRY_DIFF_TO_RECORD from last entry in cahe,
					  	we will create a new entry with last rasp event and return it.
					  +)  In case the last rasp event is LESS than
					  	META_INDEX_ENTRY_DIFF_TO_RECORD, we will return
					  	the last entry saved in cache.
					*/

					if(XI64GR(&lastCachedTime, pTime))
					{
						META_PRINT_DEBUG_5(
							"MetaSupGetLastTimeAndPacket(con=0x%lx):"
							" lastCachedTime=%s >= LastRaspTime=%s !!!!"
							" lastCachedPkt=%s, LastRaspPkt=%s",
							masterConHandle,
							MetaUtlXi64ToHex(lastCachedTime, hex64Buffer),
							MetaUtlXi64ToHex(*pTime, hex64Buffer2),
							MetaUtlXi64ToHex(lastCachedPacket, hex64Buffer3),
							MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer4));
						META_PRINT_DEBUG_2(
							"MetaSupGetLastTimeAndPacket:"
							" initialPacket=%s, initialTime=%s",
							MetaUtlXi64ToHex(initialPacket, hex64Buffer3),
							MetaUtlXi64ToHex(initialTime, hex64Buffer4));
					}
					else
					{
						XI64Sub(&timeDiff, pTime, &lastCachedTime);
						XI64GetLong(&timeDiff, &timeDiffHigh, &timeDiffLow);

						if( 	(bRecordEntry == XFALSE)
							&&	(timeDiffLow >= META_INDEX_ENTRY_DIFF_TO_RECORD)
						  )
						{
							META_PRINT_DEBUG_5(
										 "MetaSupGetLastTimeAndPacket(con=0x%lx):"
										 " Force to record entry, since lastCachedTime=%s"
										 " lastRaspTime=%s, and diff[%lu] is more than %u",
										 masterConHandle,
										 MetaUtlXi64ToHex(lastCachedTime, hex64Buffer),
										 MetaUtlXi64ToHex(*pTime, hex64Buffer2),
										 timeDiffLow,
										 META_INDEX_ENTRY_DIFF_TO_RECORD);

							bRecordEntry = XTRUE;
						}
					}

					if (bRecordEntry == XTRUE)
					{
						META_PRINT_DEBUG_3( "MetaSupGetLastTimeAndPacket(con=0x%lx): "
										"recording an entry of offset=%s, time=%s",
									  masterConHandle,
									  MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer),
									  MetaUtlXi64ToHex(*pTime, hex64Buffer2));
						/* Record an entry with this info */
						metaStatus = MetaIndexRecordUniqueAbsEntry(masterConHandle,
														*pTime,
														*pPacketNumber,
														META_ENTRY_TYPE_TIME,
														0);

						if (metaStatus != META_SUCCESS)
						{
							if (metaStatus == META_FAIL_INVALID_PACKET_NUM)
							{
								/*
									If we got this return code, it means that a
									new index entry has been recorded since we called
									MetaRspGetLastRaspEvent above.  In this case,
									we want to call MetaIndexGetLastRecordedPacketAndTimeByMaster
									to get the packet and time of that entry.
								*/
								metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(
													masterConHandle,
													pPacketNumber,
													pTime);
								if (metaStatus != META_SUCCESS)
								{
									META_PRINT_ERROR_1( "MetaSupGetLastTimeAndPacket: "
													"failed call to MetaIndexGetLastRecordedPacketAndTimeByMaster, status=%d",
													metaStatus);
								}
							}
							else
							{
								META_PRINT_ERROR_1( "MetaSupGetLastTimeAndPacket: "
											"failed call to MetaIndexRecordUniqueAbsEntry, status=%d",
											metaStatus);
							}
						}
					}
					else
					{
						*pTime = lastCachedTime;
						*pPacketNumber = lastCachedPacket;
					}
				}
			} /* end "we are in running state" case (1) */
			if (	(metaStatus == META_SUCCESS)
				 && (pMasterContext->bRecordRunning == XFALSE)
			   )
			{
				/*
					always call to meta_ind so in append we will return the
					right size and not 0
				 */

				metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(
																			masterConHandle,
																			pPacketNumber,
																			pTime);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_1( "MetaSupGetLastTimeAndPacket: "
								"failed call to MetaIndexGetLastRecordedPacketAndTimeByMaster, status=%d",
								metaStatus);
				}


			}/* end "we are not in running state" */
		} /* end "There is an active recording" */
		if (	(metaStatus == META_SUCCESS)
			 && (!(masterConInfo.contextModes & META_RECORD_MODE))
		   )
		{
			/* There is no active recording */
			/* we are in case (4) */
			metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(
										masterConHandle,
										pPacketNumber,
										pTime);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1( "MetaSupGetLastTimeAndPacket: "
								"failed call to MetaIndexGetLastRecordedPacketAndTimeByMaster, status=%d",
								metaStatus);
			}
		} /* end "There is no active recording" */
	} /* (metaStatus == META_SUCCESS) && (filesAreOpen == XTRUE) */

	/*** END of Critical Section ***/
	if (bSemaphoreAcquired == XTRUE)
	{
		if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
		{
			metaStatus = tempStatus;
		}
	}

	if (	(metaStatus == META_SUCCESS)
		 &&	(filesAreOpen == XFALSE)
	   )
	{
		/* files are not open */
		/* we are in case (5) */
		XI64SetLong(&zero64, 0, 0);
		metaStatus = MetaSupConvertFileTime	(directoryHandle,
											 META_ORIGIN_END,
											 zero64,
											 pTime,
											 pPacketNumber);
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
	META_DEBUG_DEFINE_FUNC("MetaSupConvertFileTime");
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
		metaStatus = MetaManStartPlay(NULL, directoryHandle, dest_url, NULL, META_ACTION_TYPE_GENERAL, &playConHandle);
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
		META_PRINT_DEBUG_1( "MetaSupConvertFileTime(con=0x%lx)",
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


#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/******************************************************************************
 *
 * MetaSupConvertFilePacket -- Convert Packet in Recording File
 *
 * This function is called to convert a packet offset in a
 * recording to a time.  The function uses an already active Context, if there is one;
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

META_STATUS MetaSupConvertFilePacket   (META_FILE_DIR				directoryHandle,
										META_PACKET_NUM		        packetNumber,
										META_TIME                  *pTime,
										META_PACKET_NUM            *pNewPacketNum)

{
	META_DEBUG_DEFINE_FUNC("MetaSupConvertFilePacket");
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
		metaStatus = MetaManStartPlay(NULL, directoryHandle, dest_url, NULL, META_ACTION_TYPE_GENERAL, &playConHandle);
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
		META_PRINT_DEBUG_1( "MetaSupConvertFilePacket(con=0x%lx)",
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

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupGetPacketSizeByDir(META_FILE_DIR				directoryHandle,
									  unsigned int			   *pLen)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetPacketSizeByDir");
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	META_CONTEXT				playConHandle;
	META_CONTEXT				masterConHandle;
	META_URL					src_url;
	META_URL					dest_url;
	XBOOL						bIsPlayOpened;
	int							startPlayContext;
	META_CONTEXT_OFF			contextOff;


	bIsPlayOpened = XFALSE;
	strcpy(dest_url, "localhost");

	if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		return(metaStatus);
	}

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
		metaStatus = MetaManStartPlay(NULL, (META_FILE_DIR)&src_url, dest_url, NULL, META_ACTION_TYPE_GENERAL, &playConHandle);
		if(metaStatus == META_SUCCESS)
		{
			bIsPlayOpened = XTRUE;
		}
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
	  If we've got a Context, convert the time.
	 */
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_1( "MetaSupGetPacketSizeByDir(con=0x%lx)",
					  playConHandle);

		metaStatus = MetaSupGetTransportPacketSize(playConHandle, pLen);
	}

	/*
	  Close the Context, if we opened it.
	*/
	if(bIsPlayOpened == XTRUE)
	{
		tempStatus = MetaManStopPlay(playConHandle);
		/*
		  Keep the first error for the returned status.
		*/
		if(		(tempStatus != META_SUCCESS)
			&&	(metaStatus == META_SUCCESS))
		{
			metaStatus = tempStatus;;
		}
	}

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
	META_DEBUG_DEFINE_FUNC("MetaSupGetTransportPacketSize");
	META_STATUS					metaStatus;
	META_TRANSPORT_STREAM_TYPE	transportStreamType;
	PLAY_CONTEXT_INFO	   		playConInfo;
	SUP_MASTER_CONTEXT			*pMasterContext;

	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3  (
			"MetaUtlGetPlayContextInfo failed [playConHandle=0x%lx]. status %s [%u]",
			playConHandle,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(playConInfo.masterConHandle, &pMasterContext);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_3  (
				"getMasterContext failed [playConHandle=0x%lx]. status %s [%u]",
				playConHandle,
				MetaUtlStatusToString(metaStatus),
				metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if (pMasterContext->packetSize != 0)
		{
			*pLen = pMasterContext->packetSize;
		}
		else
		{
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
					META_PRINT_ERROR_1( "MetaSupGetTransportPacketSize unknown transport type=%d",
						transportStreamType);
					metaStatus = META_FAIL_INVALID_VALUE;
					break;
				}

				META_PRINT_DEBUG_2( "MetaSupGetTransportPacketSize(con=0x%lx) len %u",
					playConHandle,
					*pLen);

				/* if we retrieve the packet size store it */
				if (metaStatus == META_SUCCESS)
				{
					pMasterContext->packetSize = *pLen;
				}
			}
		}
	}

	return(metaStatus);
}
#endif

#if	((!defined META_BUILD_HN_CLIENT) && ((defined META_BUILD_LEGACY) || (defined META_BUILD_MHA)))
/*===========================================================================*/
META_STATUS MetaSupGetVideoEncodingTypeByDir(META_FILE_DIR				directoryHandle,
											 XSTREAM_ENCODING_TYPE	   *pVEncType)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetVideoEncodingTypeByDir");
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
		metaStatus = MetaManStartPlay(NULL, (META_FILE_DIR)&src_url, dest_url, NULL, META_ACTION_TYPE_GENERAL, &playConHandle);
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

		metaStatus = MetaSrvGetVideoEncodingType(playConHandle, &encodingType);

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
			case META_ENCODING_STREAM_AUDIO:
				*pVEncType = XSTREAM_ENCODING_TYPE_UNDEF;
				META_PRINT_DEBUG_0("META_ENCODING_STREAM_AUDIO, return XSTREAM_ENCODING_TYPE_UNDEF");
				break;
			default:
				META_PRINT_FATAL_1( "MetaSupGetEncodingType unknown transport type=%d",
						encodingType);
				metaStatus = META_FAIL_INVALID_VALUE;
				break;
		}

		META_PRINT_DEBUG_3( "MetaSupGetVideoEncodingTypeByDir(con=0x%lx): "
							"Meta encoding type is %u. Returning xstream encoding type %u",
							playConHandle,
							encodingType,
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


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupGetUtcAssignByTime (META_CONTEXT			playConHandle,
											int				timeOrigin,
											META_TIME		timeOffset,
		   									XULONG          dataBufferLen,
											const char	   *pDataBuffer,
											XULONG         *pDataLength,
											META_TIME	   *pAbsTimeOffset,
											META_TIME      *pAssignTime)

{
	META_DEBUG_DEFINE_FUNC("MetaSupGetUtcAssignByTime");
	META_STATUS					metaStatus;
	META_PACKET_NUM				assignPacket;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	META_PRINT_DEBUG_1( "MetaSupGetUtcAssignByTime(con=0x%lx)",
				  playConHandle);
	metaStatus  = MetaSupConvertTime (playConHandle,
								           timeOrigin,
								     	   timeOffset,
										   pAbsTimeOffset,
										   &assignPacket);
	if ((metaStatus != META_SUCCESS)
		&& (metaStatus != META_WARN_AFTER_END)
		&& (metaStatus != META_WARN_BEFORE_BEGIN))

	{
		META_PRINT_FATAL_3( "MetaSupGetUtcAssignByTime(con=0x%lx) failed to convert the specified time to packet (org=%d, time=%s)",
				  playConHandle,
				  timeOrigin,
				  MetaUtlXi64ToHex(timeOffset, hex64Buffer));

	}
	else
	{

		if ((metaStatus  = MetaSrvGetUtcDataByPacket (playConHandle,
													  assignPacket,
													  dataBufferLen,
													  pDataBuffer,
													  pDataLength,
													  pAssignTime)) != META_SUCCESS)
		{
			META_PRINT_ERROR_2( "MetaSupGetUtcAssignByTime(con=0x%lx) failed to get the assignment data (assignPkt=%s)",
					  playConHandle,
					  MetaUtlXi64ToHex(assignPacket, hex64Buffer));

		}
	}


	return(metaStatus);
}

#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaSupCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSupCutRecordStart");
	META_STATUS					metaStatus;
	META_RECORD_NOTIFY_FUNCS  **ppRecordNotifyFunctions;
	META_FN_RC_CUT_NOTIFY		fnCutNotify;

	/*
	  First call each notification function that has been registered.
	 */
	for (ppRecordNotifyFunctions = &aActiveRecordNotifyFunctions[0];
		 ppRecordNotifyFunctions < &aActiveRecordNotifyFunctions[numActiveRecordNotifyFunctions];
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
	META_DEBUG_DEFINE_FUNC("MetaSupStopRecord");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_MASTER_CONTEXT			   *pMasterContext;
	META_REC_STATE_NOTIFY_FUNCS	  **ppRecNotifyFunction;
	META_FN_STOP_NOTIFY				fnStopRecordNotify;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;
	META_STATUS						statusToNotify;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;

	metaStatus = MetaUtlSetContextState(masterConHandle, META_STATE_STOP);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to set record state, status=%d",
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Get the Context, returning on error.
		 */
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "MetaSupStopRecord failed to getMasterContext, status=%d",
						metaStatus);
		}
		else
		{
			bGotContext = XTRUE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/* Set record state - ignore any errors */
		MetaUtlSetRecordState (masterConHandle, META_RECORD_STATE_STOPPING);
	}

	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->bRecordRunning	= XFALSE;
		/*
		  Unless this is a data-only recording, call each of the stop record
		  notification functions, in order of registration.
		 */
		if (pMasterContext->shouldCallNotifyFunc == XTRUE)
		{
			pMasterContext->callbackCount[META_SUP_STATE_STOP]					= 0;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP]			= XFALSE;
			pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_STOP]						= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_STOP]					= META_SUCCESS;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppRecNotifyFunction = &afnRecordStateNotifyFunction[0];
				 ppRecNotifyFunction < &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions];
				 ppRecNotifyFunction++)
			{
				fnStopRecordNotify = (*ppRecNotifyFunction)->fnStopNotify;
				if(fnStopRecordNotify != NULL)
				{
					tempMetaStatus = (*fnStopRecordNotify) (masterConHandle);
					if (tempMetaStatus != META_SUCCESS)
					{
						metaStatus = tempMetaStatus;
					}
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(tempMetaStatus == META_SUCCESS)
						&&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP]++;
					}
				}
			}

			if (metaStatus != META_SUCCESS)
			{
				pMasterContext->syncStatus[META_SUP_STATE_STOP] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();

			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (recordCallbackCount[META_SUP_STATE_STOP] == pMasterContext->callbackCount[META_SUP_STATE_STOP])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP] == pMasterContext->callbackCount[META_SUP_STATE_STOP])
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pMasterContext->recordStateNotify)
				{
					if (pMasterContext->bDoingKipul == XTRUE)
					{
						/*
							If we are doing kipul, that means that we got here from
							run(), and thus the callback to meta_prp should be for
							META_STATE_RUN, using the status of META_STATE_RUN.
						*/

						META_PRINT_DEBUG_1( "MetaSupStopRecord: con=0x%lx state META_STATE_RUN",
								  masterConHandle);

						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pMasterContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
						{
							statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_RUN];
						}
						else
						{
							statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_RUN];
						}

						(*(pMasterContext->recordStateNotify)) (masterConHandle,
											  pMasterContext->connectionHandle,
											  META_STATE_RUN,
											  META_PREPARE_ACTIVITY_UNDEF,
											  statusToNotify,
											  pMasterContext->errorType,
											  pMasterContext->packetNumber,
											  pMasterContext->packetTime);
					}
					else
					{
						META_PRINT_DEBUG_1( "MetaSupStopRecord: con=0x%lx state META_STATE_STOP",
								  masterConHandle);

						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pMasterContext->syncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
						{
							statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_STOP];
						}
						else
						{
							statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_STOP];
						}

						(*(pMasterContext->recordStateNotify)) (masterConHandle,
											  pMasterContext->connectionHandle,
											  META_STATE_STOP,
											  META_PREPARE_ACTIVITY_UNDEF,
											  statusToNotify,
											  pMasterContext->errorType,
											  pMasterContext->packetNumber,
											  pMasterContext->packetTime);
					}
				}
				pMasterContext->callbackCount[META_SUP_STATE_STOP]	= 0;
				pMasterContext->syncStatus[META_SUP_STATE_STOP]		= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_STOP]	= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP]	= XFALSE;

				/*
					We got here by one of two ways:
					a) a successful recording call to stop()
								OR
					b) an unsuccessful recording and thus stop() was called
					   as a result of kipul of run()

					In case (b), since the callback to meta_prp of run() was called
					from here and not from run() (either MetaSupRunRecord or
					handleRunRecordNotify()), the status of run was never reset to
					success, thus reset it here.  The callbackCount was never reset
					either so reset it here [RONNI - TBD- Check this? ].  In case (a), it means that the
					run() was successful, so the status was reset to success already,
					so it does no harm that we are doing it here again.
				*/
				pMasterContext->callbackCount[META_SUP_STATE_RUN]			= 0;
				pMasterContext->syncStatus[META_SUP_STATE_RUN]				= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_RUN]				= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN]	= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		} /* if (pMasterContext->shouldCallNotifyFunc == XTRUE) */
	} /* if (metaStatus == META_SUCCESS) */

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if (bGenerateCallback == XTRUE)
	{
		if(bGotContext == XTRUE)
		{
			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1(
								"MetaSupStopRecord: generating callback as a result of error "
								"con=0x%lx state META_STATE_STOP",
								masterConHandle);

				(*(pMasterContext->recordStateNotify)) (masterConHandle,
														pMasterContext->connectionHandle,
														META_STATE_STOP,
														META_PREPARE_ACTIVITY_UNDEF,
														metaStatus,
														pMasterContext->errorType,
														pMasterContext->packetNumber,
														pMasterContext->packetTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				Note that in MetaSupAsyncStopRecord we checked that we
				could get the context, so if we could get it there, we should
				be able to get it here.
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "MetaSupStopRecord con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the stop activity will "
								"be stuck!!!  ",
								masterConHandle);
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupFreeRecord -- perform Record Free services
 *
 * This function is called from module meta_prp, when a recording is freed.
 * In response, it calls all registered Free Notification Functions;
 *
 * INPUTS
 *		masterConHandle			Metadata Context
*       prepareActivity         the activity type
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupFreeRecord	(META_CONTEXT				masterConHandle,
								 META_PREPARE_ACTIVITY		prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaSupFreeRecord");

	META_STATUS						metaStatus;

	metaStatus = MetaUtlSetContextState(masterConHandle, META_STATE_FREE);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to set record state, status=%d",
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		if (META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP == prepareActivity)
		{
			metaStatus = freeRecordConfigRasp(masterConHandle);
		}
		else
		{
			/*
	          CQ192164 In this activity we are discarding variables that were saved at prepare
	          stage if there was no streaming
			*/
			metaStatus = freeRecordOpenIndex(masterConHandle);
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * MetaSupCloseRecord -- perform Record Close services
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

META_STATUS MetaSupCloseRecord	(META_CONTEXT				masterConHandle,
									META_ACTION_TYPE			actionType)
{
	META_DEBUG_DEFINE_FUNC("MetaSupCloseRecord");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_MASTER_CONTEXT			   *pMasterContext;
	META_REC_STATE_NOTIFY_FUNCS	  **ppRecNotifyFunction;
	META_FN_CLOSE_NOTIFY			fnCloseRecordNotify;
	MASTER_CONTEXT_INFO				masterConInfo;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;

	bGotContext				= XFALSE;
	metaStatus				= META_SUCCESS;
	/*
	  If it is GC, we don't want to generate a callback (although there may
	  be a callback stored if the gc was opened on an existing recording.
	  Otherwise, we want to default bGenerateCallback to true, and then
	  change it once the notification functions are called, as they will cause
	  the callback on their own and thus we won't need to generate the
	  callback.
	*/
	if (	(actionType == META_ACTION_TYPE_GC)
		 || (actionType == META_ACTION_TYPE_PDL)
	   )
	{
		bGenerateCallback = XFALSE;
	}
	else
	{
		bGenerateCallback = XTRUE;
		metaStatus = MetaUtlSetContextState(masterConHandle, META_STATE_CLOSE);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "failed to set record state, status=%d",
				metaStatus);
		}
	}


	/*
	  Get the Context, returning on error.
	 */
	metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupCloseRecord failed to getMasterContext, status=%d",
			metaStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

	if (metaStatus == META_SUCCESS)
	{
		if( 	(actionType == META_ACTION_TYPE_RECORD)
			||	(actionType == META_ACTION_TYPE_PDL)
		  )
		{
			metaStatus = MetaUtlRemoveActiveOperation(masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_RECORDING);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2(
							"MetaSupCloseRecord con=0x%lx: "
							"call to MetaUtlSetIsActiveRecording returned status %d",
							masterConHandle,
							metaStatus);
			}
		}
	}


	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	}

	META_PRINT_DEBUG_3( "MetaSupCloseRecord con=0x%lx, actionType = %s "
							" masterConInfo.actionType = 0x%x",
					masterConHandle,
					(actionType == META_ACTION_TYPE_GC)?"META_ACTION_TYPE_GC":
						((actionType == META_ACTION_TYPE_RECORD)?"META_ACTION_TYPE_RECORD":
							((actionType == META_ACTION_TYPE_PDL)?"META_ACTION_TYPE_PDL":
								((actionType == META_ACTION_TYPE_BDL)?"META_ACTION_TYPE_BDL":
									((actionType == META_ACTION_TYPE_LIVE_TO_HTTP)?"META_ACTION_TYPE_LIVE_TO_HTTP":"unknown")))),
					masterConInfo.actionType);

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Unless this is a data-only recording, call each of the close record
		  notification functions, in order of registration.

		  If we are closing a GC session, and there is still a recording going on, then
		  don't stop the recording (ie don't call all the notification functions).	But DO call
		  MetaRecordDetach as we want the attach count to be decremented (as it was
		  incremented when opening the GC session).

		  If we are closing a recording (regular or BDL), but GC is still going on, so
		  stop the recording (ie call the notification functions), but don't close MetaMan
		  (which is done from MetaRecordDetach when the attach count gets to 0), but call
		  MetaRecordDetach to decrement the attach count.
		*/
		if (	(pMasterContext->shouldCallNotifyFunc == XTRUE)
			 && (	(	(actionType == META_ACTION_TYPE_RECORD)
			 		  ||(actionType == META_ACTION_TYPE_BDL)
			 		  ||(actionType == META_ACTION_TYPE_LIVE_TO_HTTP)
			 		)
				 ||	(	(actionType == META_ACTION_TYPE_GC)
			 		 &&	((masterConInfo.actionType & META_ACTION_TYPE_RECORD) == 0)
		   			)
		   		)
	   		)
		{
			pMasterContext->callbackCount[META_SUP_STATE_CLOSE]					= 0;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE]		= XFALSE;
			pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_CLOSE]					= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_CLOSE]					= META_SUCCESS;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppRecNotifyFunction = &afnRecordStateNotifyFunction[0];
				 ppRecNotifyFunction < &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions];
				 ppRecNotifyFunction++)
			{
				fnCloseRecordNotify = (*ppRecNotifyFunction)->fnCloseNotify;
				if(fnCloseRecordNotify != NULL)
				{
					tempMetaStatus = (*fnCloseRecordNotify) (masterConHandle);

					if (tempMetaStatus != META_SUCCESS)
					{
						metaStatus = tempMetaStatus;
					}
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(tempMetaStatus == META_SUCCESS)
						&&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE]++;
					}
				}
			}

			if (metaStatus != META_SUCCESS)
			{
				pMasterContext->syncStatus[META_SUP_STATE_CLOSE] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();

			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			/*
				NOTE: In PDL, we will be waiting for callback
				from RASP which will never arrive.  That's why we need the
				second condition of the "OR".
			*/
			if (    (		(	 (metaStatus == META_SUCCESS)
							  && (recordCallbackCount[META_SUP_STATE_CLOSE] == pMasterContext->callbackCount[META_SUP_STATE_CLOSE])
							)
						||  (	 (metaStatus != META_SUCCESS)
							  && (pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE] == pMasterContext->callbackCount[META_SUP_STATE_CLOSE])
							)
					)
					|| (masterConInfo.actionType == META_ACTION_TYPE_PDL)
				)
			{
				NDS_OS_Exit_Critical();
				/*
					We assume that in PDL, pMasterContext->recordStateNotify
					will be NULL, since we don't want to call any callback.
				*/
				if (pMasterContext->recordStateNotify)
				{
					if (pMasterContext->bDoingKipul == XTRUE)
					{
						/*
							If we are doing kipul, that means that we got here from
							MetaSupOpenRecord() as a result of synchronous failure of
							one of the notification functions.  Thus the callback to meta_prp should be for
							META_STATE_OPEN, using the status of META_SUP_STATE_OPEN.
						*/

						META_PRINT_DEBUG_1( "MetaSupCloseRecord: con=0x%lx state META_STATE_OPEN",
								  masterConHandle);

						/*
							Meta_prp expects a successful notification for async if the
							sync failed for OPEN.  If we are here in kipul, it means that the
							sync failed for OPEN, thus pass successful status for the async.
						*/

						(*(pMasterContext->recordStateNotify)) (masterConHandle,
											  pMasterContext->connectionHandle,
											  META_STATE_OPEN,
											  META_PREPARE_ACTIVITY_UNDEF,
											  META_SUCCESS,
											  pMasterContext->errorType,
											  pMasterContext->packetNumber,
											  pMasterContext->packetTime);
					}
					else
					{
						META_PRINT_DEBUG_1( "MetaSupCloseRecord: con=0x%lx state META_STATE_CLOSE",
								  masterConHandle);

						/*
							Notify about asynchronous status, since in CLOSE the synchronous
							status is returned synchronously from MetaSupCloseRecord().
						*/
						(*(pMasterContext->recordStateNotify)) (masterConHandle,
											  pMasterContext->connectionHandle,
											  META_STATE_CLOSE,
											  META_PREPARE_ACTIVITY_UNDEF,
											  pMasterContext->asyncStatus[META_SUP_STATE_CLOSE],
											  pMasterContext->errorType,
											  pMasterContext->packetNumber,
											  pMasterContext->packetTime);
					}
				}

				pMasterContext->callbackCount[META_SUP_STATE_CLOSE]	= 0;
				pMasterContext->syncStatus[META_SUP_STATE_CLOSE]	= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_CLOSE]	= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE]		= XFALSE;
				/*
					We got here by one of two ways:
					a) a successful recording call to close()
								OR
					b) an unsuccessful recording and thus close() was called
					   as a result of kipul of open()

					In case (b), since the callback to meta_prp of open() was called
					from here and not from open() (either MetaSupOpenRecord or
					handleOpenRecordNotify()), the status of open was never reset to
					success, thus reset it here.  The callbackCount was never reset
					either so reset it here [RONNI - TBD- Check this? ].In case (a), it means that the
					open() was successful, so the status was reset to success already,
					so it does no harm that we are doing it here again.
				*/
				pMasterContext->callbackCount[META_SUP_STATE_OPEN]	= 0;
				pMasterContext->syncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_OPEN]	= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]		= XFALSE;
				if (actionType == META_ACTION_TYPE_RECORD)
				{
					pMasterContext->shouldCallNotifyFunc = XFALSE;
				}
				/*
					Since we are not waiting for any callbacks, we can
					call detach now (if we were waiting for callbacks, the
					last callback would cause to call detach).
				*/
				META_PRINT_DEBUG_1( "MetaSupCloseRecord: call MetaRecordDetach(con=0x%lx)",
							  masterConHandle);

				tempMetaStatus = MetaRecordDetach(masterConHandle, actionType);
				if (tempMetaStatus != META_SUCCESS)
				{
					metaStatus = tempMetaStatus;
					META_PRINT_FATAL_2( "MetaSupCloseRecord: failed call to MetaRecordDetach(con=0x%lx), status=%d",
								  masterConHandle,
								  metaStatus);
				}
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		}

		/* always call Detach if this is a data-only recording.
		   This is a part of the fix fox CQ153049. Check with Yoav if
		   he agrees with this else. Before the fix, detach was outside
		   the else and so was always called
		*/
		else
		{
			metaStatus = MetaRecordDetach(masterConHandle, actionType);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_2( "MetaSupCloseRecord: failed call to MetaRecordDetach(con=0x%lx), status=%d",
							  masterConHandle,
							  metaStatus);
			}
		}

		/* clear the error status if any of the recording */
		pMasterContext->lastError = META_ERROR_REASON_NO_ERROR;
	} /* if (metaStatus == META_SUCCESS) */

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if (bGenerateCallback == XTRUE)
	{
		if(bGotContext == XTRUE)
		{
			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1(
								"MetaSupCloseRecord: generating callback as a result of error "
								"con=0x%lx state META_STATE_CLOSE",
								masterConHandle);

				(*(pMasterContext->recordStateNotify)) (masterConHandle,
														pMasterContext->connectionHandle,
														META_STATE_CLOSE,
														META_PREPARE_ACTIVITY_UNDEF,
														metaStatus,
														pMasterContext->errorType,
														pMasterContext->packetNumber,
														pMasterContext->packetTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				If we can't get the context, this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "MetaSupCloseRecord con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the close activity will "
								"be stuck!!!  ",
								masterConHandle);
		}
	}


	return(metaStatus);
}
#endif

/*===========================================================================*/
META_STATUS MetaSupStopPlayback	(META_CONTEXT				playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupStopPlayback");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_PLAY_CONTEXT		       *pPlayContext;
	META_PLAY_STATE_NOTIFY_FUNCS  **ppPlayNotifyFunction;
	META_FN_STOP_NOTIFY				fnStopPlayNotify;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;
	META_STATUS						statusToNotify;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;

	/*
	  Get the Context, returning on error.
	 */
	metaStatus = getPlayContext(playConHandle, &pPlayContext);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupStopPlayback failed to getPlayContext, status=%d",
						metaStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Unless this is a data-only playback, call each of the stop play
		  notification functions, in order of registration.
		 */
		if (pPlayContext->shouldCallNotifyFunc == XTRUE)
		{
			pPlayContext->callbackCount[META_SUP_STATE_STOP]				= 0;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP]		= XFALSE;
			pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_STOP]					= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_STOP]					= META_SUCCESS;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppPlayNotifyFunction = &afnPlayStateNotifyFunction[0];
				 ppPlayNotifyFunction < &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions];
				ppPlayNotifyFunction++)
			{
				fnStopPlayNotify = (*ppPlayNotifyFunction)->fnStopNotify;
				if(fnStopPlayNotify != NULL)
				{
					tempMetaStatus = (*fnStopPlayNotify) (playConHandle);
					if (tempMetaStatus != META_SUCCESS)
					{
						metaStatus = tempMetaStatus;
					}
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(tempMetaStatus == META_SUCCESS)
						&&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP]++;
					}
				}
			}

			if (metaStatus != META_SUCCESS)
			{
				pPlayContext->syncStatus[META_SUP_STATE_STOP] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (playCallbackCount[META_SUP_STATE_STOP] == pPlayContext->callbackCount[META_SUP_STATE_STOP])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP] == pPlayContext->callbackCount[META_SUP_STATE_STOP])
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pPlayContext->playStateNotify)
				{
					if (pPlayContext->bDoingKipul == XTRUE)
					{
						/*
							If we are doing kipul, that means that we got here from
							run(), and thus the callback to meta_prp should be for
							META_STATE_RUN, using the status of META_STATE_RUN.
						*/
						META_PRINT_DEBUG_1( "MetaSupStopPlayback: con=0x%lx state META_STATE_RUN",
								  playConHandle);

						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pPlayContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
						{
							statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_RUN];
						}
						else
						{
							statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_RUN];
						}

						(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_RUN,
										  META_PREPARE_ACTIVITY_UNDEF,
										  statusToNotify,
										  pPlayContext->errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
					}
					else
					{
						META_PRINT_DEBUG_1( "MetaSupStopPlay: con=0x%lx state META_STATE_STOP",
								  playConHandle);

						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pPlayContext->syncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
						{
							statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_STOP];
						}
						else
						{
							statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_STOP];
						}

						(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_STOP,
										META_PREPARE_ACTIVITY_UNDEF,
										statusToNotify,
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
					}

				}
				pPlayContext->callbackCount[META_SUP_STATE_STOP]	= 0;
				pPlayContext->syncStatus[META_SUP_STATE_STOP]		= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_STOP]	= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP]		= XFALSE;
				/*
					We got here by one of two ways:
					a) a successful recording call to stop()
								OR
					b) an unsuccessful recording and thus stop() was called
					   as a result of kipul of run()

					In case (b), since the callback to meta_prp of run() was called
					from here and not from run() (either MetaSupRunPlayback or
					handleRunPlayNotify()), the status of run was never reset to
					success, thus reset it here.  The callbackCount was never reset
					either so reset it here [RONNI - TBD- Check this? ].  In case (a), it means that the
					run() was successful, so the status was reset to success already,
					so it does no harm that we are doing it here again.
				*/
				pPlayContext->callbackCount[META_SUP_STATE_RUN]			= 0;
				pPlayContext->syncStatus[META_SUP_STATE_RUN]			= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_RUN]			= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN]		= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		} /* if (pPlayContext->shouldCallNotifyFunc == XTRUE) */
	} /* if (metaStatus == META_SUCCESS) */

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if (bGenerateCallback == XTRUE)
	{
		if(bGotContext == XTRUE)
		{
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1(
								"MetaSupStopPlay: generating callback as a result of error "
								"con=0x%lx state META_STATE_STOP",
								playConHandle);

				(*(pPlayContext->playStateNotify)) (playConHandle,
													pPlayContext->connectionHandle,
													META_STATE_STOP,
													META_PREPARE_ACTIVITY_UNDEF,
													metaStatus,
													pPlayContext->errorType,
													pPlayContext->currentPacket,
													pPlayContext->currentTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				Note that in MetaSupAsyncStopPlayback we checked that we
				could get the context, so if we could get it there, we should
				be able to get it here.
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "MetaSupStopPlayback con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the stop activity will "
								"be stuck!!!  ",
								playConHandle);
		}
	}


	return(metaStatus);
}

/******************************************************************************
 *
 * MetaSupFreePlayback -- perform Playback Free services
 *
 * This function is called from module meta_rpl, when a playback is stopped.
 * In response, it calls all registered Free Notification Functions;
 *
 * INPUTS
 *		playConHandle		Metadata Context for playback
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupFreePlayback	(META_CONTEXT				playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupFreePlayback");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_PLAY_CONTEXT			   *pPlayContext;
	META_PLAY_STATE_NOTIFY_FUNCS  **ppPlayNotifyFunction;
	META_FN_FREE_NOTIFY				fnFreePlayNotify;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;
	META_STATUS						statusToNotify;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;

	/*
	  Get the Context, returning on error.
	 */
	metaStatus = getPlayContext(playConHandle, &pPlayContext);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupStopPlayback failed to getPlayContext, status=%d",
			metaStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Unless this is a data-only playback, call each of the free play
		  notification functions, in order of registration.
		 */
		if (pPlayContext->shouldCallNotifyFunc == XTRUE)
		{
			pPlayContext->callbackCount[META_SUP_STATE_FREE]				= 0;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE]		= XFALSE;
			pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_FREE]					= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_FREE]					= META_SUCCESS;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppPlayNotifyFunction = &afnPlayStateNotifyFunction[0];
				 ppPlayNotifyFunction < &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions];
			 ppPlayNotifyFunction++)
			{
				fnFreePlayNotify = (*ppPlayNotifyFunction)->fnFreeNotify;
				if(fnFreePlayNotify != NULL)
				{
					tempMetaStatus = (*fnFreePlayNotify) (playConHandle);
					if (tempMetaStatus != META_SUCCESS)
					{
						metaStatus = tempMetaStatus;
					}
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(tempMetaStatus == META_SUCCESS)
						&&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE]++;
					}
				}
			}

			if (metaStatus != META_SUCCESS)
			{
				pPlayContext->syncStatus[META_SUP_STATE_FREE] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE] = XTRUE;


			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (playCallbackCount[META_SUP_STATE_FREE] == pPlayContext->callbackCount[META_SUP_STATE_FREE])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE] == pPlayContext->callbackCount[META_SUP_STATE_FREE])
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pPlayContext->playStateNotify)
				{
					if (pPlayContext->bDoingKipul == XTRUE)
					{
						/*
							If we are doing kipul, that means that we got here from
							prepare(), and thus the callback to meta_prp should be for
							META_STATE_PREPARE, using the status of META_SUP_STATE_PREPARE.
						*/
						META_PRINT_DEBUG_1( "MetaSupFreePlayback: con=0x%lx state META_STATE_PREPARE",
								  playConHandle);
						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pPlayContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
						{
							statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_PREPARE];
						}
						else
						{
							statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_PREPARE];
						}


						(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_PREPARE,
										META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
										statusToNotify,
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
					}
					else
					{
						META_PRINT_DEBUG_1( "MetaSupFreePlay: con=0x%lx state META_STATE_FREE",
									  playConHandle);

						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pPlayContext->syncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
						{
							statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_STOP];
						}
						else
						{
							statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_STOP];
						}

						(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_FREE,
										META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
										statusToNotify,
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
					}
				}
				pPlayContext->callbackCount[META_SUP_STATE_FREE]	= 0;
				pPlayContext->syncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE]		= XFALSE;
			/*
					We got here by one of two ways:
					a) a successful recording call to free()
								OR
					b) an unsuccessful recording and thus free() was called
					   as a result of kipul of prepare()

					In case (b), since the callback to meta_prp of prepare() was called
					from here and not from prepare() (either MetaSupPreparePlayback or
					handlePreparePlayNotify()), the status of run was never reset to
					success, thus reset it here.  The callbackCount was never reset
					either so reset it here [RONNI - TBD- Check this? ]. In case (a), it means that the
					run() was successful, so the status was reset to success already,
					so it does no harm that we are doing it here again.
				*/
				pPlayContext->callbackCount[META_SUP_STATE_PREPARE]		= 0;
				pPlayContext->syncStatus[META_SUP_STATE_PREPARE]		= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_PREPARE]		= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]		= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		} /* if (pPlayContext->shouldCallNotifyFunc == XTRUE) */
	} /* if (metaStatus == META_SUCCESS) */

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if (bGenerateCallback == XTRUE)
	{
		if(bGotContext == XTRUE)
		{
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1(
								"MetaSupFreePlay: generating callback as a result of error "
								"con=0x%lx state META_STATE_FREE",
								playConHandle);

				(*(pPlayContext->playStateNotify)) (playConHandle,
													pPlayContext->connectionHandle,
													META_STATE_FREE,
													META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
													metaStatus,
													pPlayContext->errorType,
													pPlayContext->currentPacket,
													pPlayContext->currentTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				Note that in MetaSupAsyncFreePlayback we checked that we
				could get the context, so if we could get it there, we should
				be able to get it here.
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "MetaSupFreePlayback con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the free activity will "
								"be stuck!!!  ",
								playConHandle);
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * MetaSupClosePlayback -- perform Playback Close services
 *
 * This function is called from module meta_rpl, when a playback is stopped.
 * In response, it
 *	1)	calls all registered Close Notification Functions;
 *	2)	detaches from the Context for Playback.
 *
 * INPUTS
 *		playConHandle			Metadata Context for playback
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupClosePlayback	(META_CONTEXT				playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupClosePlayback");
	META_STATUS						metaStatus;
	META_STATUS						tempMetaStatus;
	SUP_PLAY_CONTEXT			   *pPlayContext;
	META_PLAY_STATE_NOTIFY_FUNCS  **ppPlayNotifyFunction;
	META_FN_CLOSE_NOTIFY			fnClosePlayNotify;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;

	/*
	  Get the Context, returning on error.
	 */
	metaStatus = getPlayContext(playConHandle, &pPlayContext);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupStopPlayback failed to getPlayContext, status=%d",
			metaStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Unless this is a data-only playback, call each of the close play
		  notification functions, in order of registration.
		 */
		if (pPlayContext->shouldCallNotifyFunc == XTRUE)
		{
			pPlayContext->callbackCount[META_SUP_STATE_CLOSE]					= 0;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE]			= XFALSE;
			pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_CLOSE]						= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_CLOSE]						= META_SUCCESS;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppPlayNotifyFunction = &afnPlayStateNotifyFunction[0];
				 ppPlayNotifyFunction < &afnPlayStateNotifyFunction[numPlayStateNotifyFunctions];
				 ppPlayNotifyFunction++)
			{
				fnClosePlayNotify = (*ppPlayNotifyFunction)->fnCloseNotify;
				if(fnClosePlayNotify != NULL)
				{
					tempMetaStatus = (*fnClosePlayNotify) (playConHandle);
					if (tempMetaStatus != META_SUCCESS)
					{
						metaStatus = tempMetaStatus;
					}
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(tempMetaStatus == META_SUCCESS)
						&&	((*ppPlayNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE]++;
					}
				}
			}

			if (metaStatus != META_SUCCESS)
			{
				pPlayContext->syncStatus[META_SUP_STATE_CLOSE] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (playCallbackCount[META_SUP_STATE_CLOSE] == pPlayContext->callbackCount[META_SUP_STATE_CLOSE])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE] == pPlayContext->callbackCount[META_SUP_STATE_CLOSE])
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pPlayContext->playStateNotify)
				{
					if (pPlayContext->bDoingKipul == XTRUE)
					{
						/*
							If we are doing kipul, that means that we got here from
							MetaSupOpenPlayback() as a result of synchronous failure of
							one of the notification functions.  Thus the callback to meta_prp should be for
							META_STATE_OPEN, using the status of META_SUP_STATE_OPEN.
						*/
						META_PRINT_DEBUG_1( "MetaSupClosePlayback: con=0x%lx state META_STATE_OPEN",
								  playConHandle);

						/*
							Meta_prp expects a successful notification for async if the
							sync failed for OPEN.  If we are here in kipul, it means that the
							sync failed for OPEN, thus pass successful status for the async.
						*/
						(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_OPEN,
										META_PREPARE_ACTIVITY_UNDEF,
										META_SUCCESS,
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
					}
					else
					{
						META_PRINT_DEBUG_1( "MetaSupClosePlay: con=0x%lx state META_STATE_CLOSE",
									  playConHandle);

						/*
							Notify about asynchronous status, since in CLOSE the synchronous
							status is returned synchronously from MetaSupClosePlayback().
						*/
						(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_CLOSE,
										META_PREPARE_ACTIVITY_UNDEF,
										pPlayContext->asyncStatus[META_SUP_STATE_CLOSE],
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
					}
				}
				pPlayContext->callbackCount[META_SUP_STATE_CLOSE]	= 0;
				pPlayContext->syncStatus[META_SUP_STATE_CLOSE]		= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_CLOSE]		= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE]			= XFALSE;
				/*
					We got here by one of two ways:
					a) a successful recording call to close()
								OR
					b) an unsuccessful recording and thus close() was called
					   as a result of kipul of open()

					In case (b), since the callback to meta_prp of open() was called
					from here and not from open() (either MetaSupOpenPlayback or
					handleOpenPlayNotify()), the status of open was never reset to
					success, thus reset it here.  The callbackCount was never reset
					either so reset it here [RONNI - TBD- Check this? ]. In case (a), it means that the
					run() was successful, so the status was reset to success already,
					so it does no harm that we are doing it here again.
				*/
				pPlayContext->callbackCount[META_SUP_STATE_OPEN]	= 0;
				pPlayContext->syncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]			= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		} /* if (pPlayContext->shouldCallNotifyFunc == XTRUE) */

		tempMetaStatus = MetaPlayDetach(playConHandle);
		if (tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_2( "MetaSupClosePlay: call to MetaPlayDetach failed con=0x%lx status %d",
								  playConHandle, metaStatus);
			metaStatus = tempMetaStatus;
		}
	} /* if (metaStatus == META_SUCCESS) */

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Don't generate a callback for a minimal playback.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	*/
	if (	(bGenerateCallback == XTRUE)
		 &&	(pPlayContext->shouldCallNotifyFunc == XTRUE)
	   )
	{
		if (bGotContext == XTRUE)
		{
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1(
								"MetaSupClosePlay: generating callback as a result of error "
								"con=0x%lx state META_STATE_CLOSE",
								playConHandle);

				(*(pPlayContext->playStateNotify)) (playConHandle,
													pPlayContext->connectionHandle,
													META_STATE_CLOSE,
													META_PREPARE_ACTIVITY_UNDEF,
													metaStatus,
													pPlayContext->errorType,
													pPlayContext->currentPacket,
													pPlayContext->currentTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "MetaSupClosePlayback con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the close activity will "
								"be stuck!!!  ",
								playConHandle);
		}
	}

	return(metaStatus);
}

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaSupStopConversion	(META_CONTEXT			masterConHandle,
									 XBOOL					resumeLater)
{
	META_DEBUG_DEFINE_FUNC("MetaSupStopConversion");

	if (ConvertHandlerFunction == NULL)
	{
		META_PRINT_FATAL_0( "MetaSupStopConversion: No Conversion Function registered!");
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
META_STATUS MetaReportRecordError	(META_CONTEXT			masterConHandle,
							 META_ERROR_TYPE		errorType,
							 META_STATUS			errorStatus,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				errorTime,
							 META_ERROR_REASON		errorReason)
{
	META_DEBUG_DEFINE_FUNC("MetaReportRecordError");
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_ERROR_6( "MetaReportRecordError(con=0x%lx,typ=%u,stat=%u,pkt=%s,tim=%s, error=%d)",
				  masterConHandle,
				  errorType,
				  errorStatus,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				  MetaUtlXi64ToHex(errorTime, hex64Buffer2),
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
	if (MetaUtlTestInvalidUI64(&errorTime))
	{
		XI64SetLong(&errorTime, 0, 0);
	}

	/*
	  If an event notification function has been registered, call it.
	  Make sure that the function is called only once for a given session.
	 */
	if (pMasterContext->fnRecordErrorNotify)
	{
		(*pMasterContext->fnRecordErrorNotify) (masterConHandle, errorType, errorStatus, packetNumber, errorTime);
	}

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaSupGetLastError (META_CONTEXT	masterConHandle,
								 META_ERROR_REASON *pErrorReason)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetLastError");
SUP_MASTER_CONTEXT *pMasterContext;
	META_STATUS metaStatus;

	META_PRINT_DEBUG_2( "MetaSupGetLastError(mcon=0x%lx,pErrorReason=0x%lx)",
		masterConHandle,
		pErrorReason);

	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "MetaSupGetLastError(mcon=0x%lx,pErrorReason=0x%lx) - cannot get the master context",
			masterConHandle,
			pErrorReason);
		return metaStatus;
}

	return (pMasterContext->lastError);
}
#endif

/*===========================================================================*/
META_STATUS MetaReportPlayError(	META_CONTEXT			playConHandle,
							 META_ERROR_TYPE		errorType,
							 META_STATUS			errorStatus,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				errorTime)
{
	META_DEBUG_DEFINE_FUNC("MetaReportPlayError");
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	META_PRINT_FATAL_5( "MetaReportPlayError(con=0x%lx,typ=%u,stat=%u,pkt=%s,tim=%s)",
				  playConHandle,
				  errorType,
				  errorStatus,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				  MetaUtlXi64ToHex(errorTime, hex64Buffer2));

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
	if (MetaUtlTestInvalidUI64(&errorTime))
	{
		XI64SetLong(&errorTime, 0, 0);
	}

	/*
	  If an event notification function has been registered, call it.
	  Make sure that the function is called only once for a given session.
	 */
	if (pPlayContext->fnPlaybackErrorNotify)
	{
		(*pPlayContext->fnPlaybackErrorNotify) (playConHandle, errorType, errorStatus, packetNumber, errorTime);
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
	META_DEBUG_DEFINE_FUNC("MetaSupAdviseRange");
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
	taskMsg.contextHandle						= playConHandle;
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
	META_DEBUG_DEFINE_FUNC("MetaSupSetPlaybackRangeMode");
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
	taskMsg.contextHandle						= playConHandle;
	taskMsg.perMsgData.playRangeMode			= mode;
	return(sendMessageToTask(&taskMsg));
}
#endif

#ifdef META_BUILD_LEGACY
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
	taskMsg.contextHandle						= playConHandle;
	taskMsg.perMsgData.rangeData.rangeStart		= rangeStart;
	taskMsg.perMsgData.rangeData.rangeLength	= rangeLength;
	return(sendMessageToTask(&taskMsg));
}
#endif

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
	META_DEBUG_DEFINE_FUNC("MetaSupGetNextEntriesByTypePacketNum");

	META_STATUS				metaStatus;
#ifdef HR20
	int						refPol;
	int						pol;
	META_PACKET_NUM			refPolStartPacketNum;
	META_PACKET_NUM			refPolEndPacketNum;
	META_PACKET_NUM			polStartPacketNum;
	META_PACKET_NUM			polEndPacketNum;
	META_PACKET_NUM			frameEndPacketNum;
	unsigned int			i;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_3( "MetaSupGetNextEntriesByTypePacketNum entering playCon=0x%lx packetNum=%s entryCount=%d",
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

				META_PRINT_DEBUG_2( "MetaSupGetNextEntriesByTypePacketNum condition ADVISE_SCAN_MODE base=%s minEntries=%d",
						MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer),
						pCondition->conditionParams.scanMode.minEntryCount);

				/* the 'real' function does not return status */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, pCondition->conditionParams.scanMode.basePacketNumber, &refPol, &refPolStartPacketNum, &refPolEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_FATAL_1( "MetaSupGetNextEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer));
					return (metaStatus);
				}
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, &pol, &polStartPacketNum, &polEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_FATAL_1( "MetaSupGetNextEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				/* if nether ref position and target position are clear and they have same polarity, adjust target */
				if ((pol != SCRAMBLING_NONE && refPol != SCRAMBLING_NONE) &&
					(pol == refPol))
				{
					/* the adjusted target is returned to caller to ensure it knows about the adjustment */
					XI64Add(pPacketNum, &polEndPacketNum, &One64);
				}
				break;
#endif
			default:
				META_PRINT_FATAL_1( "MetaSupGetNextEntriesByTypePacketNum unknown condition type=%d",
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
		META_PRINT_FATAL_1( "MetaSupGetNextEntriesByTypePacketNum: MetaSupGetNextEntriesByType ret %d",
					metaStatus);
	}

	META_PRINT_DEBUG_3( "MetaSupGetNextEntriesByTypePacketNum req %u, ret %u; first packet %s.",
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
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, NULL, NULL, &polEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_FATAL_1( "MetaSupGetNextEntriesByTypePacketNum failed to get pol end for packet num =%s",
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
				META_PRINT_FATAL_1( "MetaSupGetNextEntriesByTypePacketNum unknown condition type=%d",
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
	META_DEBUG_DEFINE_FUNC("MetaSupGetPreviousEntriesByTypePacketNum");
	META_STATUS				metaStatus;
#ifdef HR20
	int						refPol;
	int						pol;
	META_PACKET_NUM			refPolStartPacketNum;
	META_PACKET_NUM			refPolEndPacketNum;
	META_PACKET_NUM			polStartPacketNum;
	META_PACKET_NUM			polEndPacketNum;
	unsigned int			i;
#endif
#ifndef META_NON_DEBUG
		META_HEX64				hex64Buffer;
		UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_3( "MetaSupGetPreviousEntriesByTypePacketNum entering playCon=0x%lx packetNum=%s entryCount=%d",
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
				META_PRINT_DEBUG_2( "MetaSupGetPreviousEntriesByTypePacketNum condition ADVISE_SCAN_MODE base=%s minEntries=%d",
						MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer),
						pCondition->conditionParams.scanMode.minEntryCount);

				/* the 'real' function does not return status */
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, pCondition->conditionParams.scanMode.basePacketNumber, &refPol, &refPolStartPacketNum, &refPolEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_FATAL_1( "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(pCondition->conditionParams.scanMode.basePacketNumber, hex64Buffer));
					return (metaStatus);
				}
				if ((metaStatus = MetaSupGetPolByPacketNum(playConHandle, *pPacketNum, &pol, &polStartPacketNum, &polEndPacketNum)) != META_SUCCESS)
				{
					META_PRINT_FATAL_1( "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol for packet num =%s",
							MetaUtlXi64ToHex(*pPacketNum, hex64Buffer));
					return (metaStatus);
				}
				/* if nether ref position and target position are clear and they have same polarity, adjust target */
				if ((pol != SCRAMBLING_NONE && refPol != SCRAMBLING_NONE) &&
					(pol == refPol))
				{
					/* the adjusted target is returned to caller to ensure it knows about the adjustment */
					XI64Sub(pPacketNum, &polStartPacketNum, &One64);
				}
				break;
#endif
			default:
				META_PRINT_FATAL_1( "MetaSupGetPreviousEntriesByTypePacketNum unknown condition type=%d",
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
		META_PRINT_FATAL_1( "MetaSupGetPreviousEntriesByTypePacketNum: MetaSupGetNextEntriesByType ret %d",
					metaStatus);
	}

	META_PRINT_DEBUG_3( "MetaSupGetPreviousEntriesByTypePacketNum req %u, ret %u; first packet %s.",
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
					META_PRINT_FATAL_1( "MetaSupGetPreviousEntriesByTypePacketNum failed to get pol start for packet num =%s",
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
				META_PRINT_FATAL_1( "MetaSupGetPreviousEntriesByTypePacketNum unknown condition type=%d",
						pCondition->conditionType);
				return (META_FAIL_INVALID_CONDITION);
		}
	}

		/* check if need to remove some entries due to added conditions */
	return(metaStatus);

}

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaSupNotifyPlaySpeedReport	(META_CONTEXT			playConHandle,
											 int					playbackSpeed)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId						= MSG_REPORT_SPEED;
	taskMsg.contextHandle				= playConHandle;
	taskMsg.perMsgData.playbackSpeed	= playbackSpeed;
	return(sendMessageToTask(&taskMsg));
}
#endif
/*===========================================================================*/
META_STATUS MetaSchedAssignNotify(	META_CONTEXT					playConHandle,
									META_VARIABLE					variableHandle,
									META_ASSIGNMENT				assignHandle,
									META_FN_ASSIGN_NOTIFY			fnAssignNotify)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId									= MSG_PMT_ASSIGN_NOTIFY;
	taskMsg.contextHandle							= playConHandle;
	taskMsg.perMsgData.notifyData.variableHandle	= variableHandle;
	taskMsg.perMsgData.notifyData.assignHandle		= assignHandle;
	taskMsg.perMsgData.notifyData.fnAssignNotify	= fnAssignNotify;
	return(sendMessageToTask(&taskMsg));
}

/*===========================================================================*/
META_STATUS MetaSchedBufferNotify	(META_CONTEXT				playConHandle,
									 META_VARIABLE				variableHandle,
									 META_FN_BUF_CHANGED_NOTIFY	fnBufferNotify)
{
	TASK_MSG				taskMsg;

	/*
	  Copy the parameters into a message, and send it to the Task to process.
	 */
	taskMsg.msgId									= MSG_BUFFER_ASSIGN_NOTIFY;
	taskMsg.contextHandle							= playConHandle;
	taskMsg.perMsgData.notifyBuffer.variableHandle	= variableHandle;
	taskMsg.perMsgData.notifyBuffer.fnBufferNotify	= fnBufferNotify;
	return(sendMessageToTask(&taskMsg));
}

/*===========================================================================*/
META_STATUS MetaSupSetPlaybackPacket	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSupSetPlaybackPacket");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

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
	taskMsg.contextHandle			= playConHandle;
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

    META_PRINT_DEBUG_2( "MetaSupSetPlaybackPacket con=0x%lx set the current pos to %s",
					pPlayContext->playConHandle,
                    MetaUtlXi64ToHex(packetNumber, hex64Buffer));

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
									 META_TIME				playbackTime,
									 META_PACKET_NUM	   *pPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSupSetPlaybackTime");
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;
	META_PLAYBACK_TYPE			playType;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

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
		META_PRINT_FATAL_2( "MetaSupSetPlaybackTime: called on Context=0x%lx playback type=%d!",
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
	taskMsg.contextHandle	= playConHandle;

    metaStatus = MetaIndexGetOffset(playConHandle, playbackTime, &taskMsg.perMsgData.packetNumber);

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
	  Set the current packet number and playbackTime.
	 */
	META_PRINT_DEBUG_2( "MetaSupSetPlaybackTime con=0x%lx set the current pos to %s",
						playConHandle,
						MetaUtlXi64ToHex(taskMsg.perMsgData.packetNumber, hex64Buffer));
	NDS_OS_Enter_Critical();
	pPlayContext->currentPacket	= taskMsg.perMsgData.packetNumber;
	pPlayContext->currentTime	= playbackTime;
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

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaSupSetPlaybackTimeByType   (META_CONTEXT			playConHandle,
											META_TIME				playbackTime,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry)
{
	META_DEBUG_DEFINE_FUNC("MetaSupSetPlaybackTimeByType");
	META_STATUS					metaStatus;
	int							osStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	TASK_MSG					taskMsg;
	META_ENTRY					entry;
	META_PLAYBACK_TYPE			playType;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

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
		META_PRINT_FATAL_2( "MetaSupSetPlaybackTimeByType: called on Context=0x%lx playback type=%d!",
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
	taskMsg.contextHandle	= playConHandle;
	metaStatus = MetaIndexGetEntryByTimeType(playConHandle, playbackTime, type, &entry);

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
    META_PRINT_DEBUG_2( "MetaSupSetPlaybackTimeByType con=0x%lx set the current pos to %s",
					pPlayContext->playConHandle,
                    MetaUtlXi64ToHex(entry.packetNum, hex64Buffer));
	pPlayContext->currentPacket	= entry.packetNum;
	pPlayContext->currentTime	= entry.time;
	NDS_OS_Exit_Critical();

	/*
	  Now send the message to the Task, for it to process the request.
	 */
	if ((osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, &taskMsg, sizeof(taskMsg))) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1( "MetaSupSetPlaybackTimeType: NDS_OS_Send_MessageEx returned status %d!",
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

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaSupGetPlaybackTimeByType   (META_CONTEXT            playConHandle,
											META_TIME				playbackTime,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetPlaybackTimeByType");

	META_STATUS					metaStatus;
    SUP_PLAY_CONTEXT         *pPlayContext;
	META_PLAYBACK_TYPE			playType;

	if (!pEntry)
	{
		META_PRINT_ERROR_0( "MetaSupGetPlaybackTimeType is called with NULL entry!");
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
        META_PRINT_ERROR_2( "MetaSupGetPlaybackTimeByType: called on Context=0x%lx playback type=%d!",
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

    metaStatus = MetaIndexGetEntryByTimeType(playConHandle, playbackTime, type, pEntry);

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
	META_DEBUG_DEFINE_FUNC("MetaSupGetNextEntriesByType");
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
		META_PRINT_FATAL_2( "MetaSupGetNextEntriesByType: called on Context=0x%lx playback type=%d!",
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
	META_DEBUG_DEFINE_FUNC("MetaSupGetPreviousEntriesByType");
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
		META_PRINT_FATAL_2( "MetaSupGetPreviousEntriesByType: called on Context=0x%lx playback type=%d!",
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
	META_DEBUG_DEFINE_FUNC("MetaSupConvertTime");

	META_STATUS				status;
	META_STATUS				endStatus;
	META_TIME				absoluteTime;
#ifdef META_BUILD_MHA
	META_TIME				lastRelTime;
	META_PACKET_NUM			cutPktNum;
	META_TIME				cutTime;
	char					cFileDirName[MHA_MAX_DIR_NAME];
#else
	META_PACKET_NUM			basePacket;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	endStatus = META_SUCCESS;
	status = META_SUCCESS;

#ifndef META_BUILD_MHA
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

		if (	(status != META_SUCCESS)
			&&	(status != META_WARN_AFTER_END)
			&&	(status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}
		break;
	case META_ORIGIN_END:
		MetaUtlSetInvalidUI64(&basePacket);

		status = MetaIndexGetTime(playConHandle, basePacket, &absoluteTime);

		if (	(status != META_SUCCESS)
			&&	(status != META_WARN_AFTER_END)
			&&	(status != META_WARN_BEFORE_BEGIN))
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
		META_PRINT_FATAL_1( "MetaSupConvertTime: Invalid time origin %d!",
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
		META_PRINT_FATAL_1( "MetaSupConvertTime: Invalid time origin %d!",
					  timeOrigin);
		return(META_FAIL_INVALID_TIME);
	}
#else	/*	MHA	*/
	/*	This API will be called with REAL play con handle (otherwise,
		MetaSupConvertTimeByCfileDirName should be called */

	status = MetaCloneGetCfileDirNameByRealPlayConHandle(playConHandle, cFileDirName);
	if (status != META_SUCCESS)
	{
		return(status);
	}
	endStatus = calcAbsTimeForConvertTimeByCfileDirName(cFileDirName,
														playConHandle,
														timeOrigin,
														timeOffset,
														&absoluteTime);
	if (	(endStatus != META_SUCCESS)
		&&	(endStatus != META_WARN_AFTER_END)
		&&	(endStatus != META_WARN_BEFORE_BEGIN))
	{
		return (endStatus);
	}
#endif

	/*	Return the time and/or convert it to a packet number, as requested.	*/
	status = calcPacketAndTimeForConvertTime(playConHandle,
											 absoluteTime,
											 pNewTime,
											 pPacketNumber);

	if (	(status == META_SUCCESS)
		&&	(endStatus != META_SUCCESS)
		)
	{
		status = endStatus;
	}

	META_PRINT_DEBUG_3( "MetaSupConvertTime returning (%s) time=%s, packet=%s.",
						MetaUtlStatusToString(status),
					  ((pNewTime) ? MetaUtlXi64ToHex(*pNewTime, hex64Buffer) : "-"),
					  ((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "-"));

	return(status);
}
#endif

#ifdef META_BUILD_MHA
/*===========================================================================*/
META_STATUS MetaSupConvertTimeByCfileDirName(char					*cFileDirName,
											 META_CONTEXT			playConHandle,
											 int					timeOrigin,
											 META_TIME				timeOffset,
											 META_TIME			   *pNewTime,
											 META_PACKET_NUM	   *pPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSupConvertTimeByCfileDirName");

	META_STATUS				status;
	META_STATUS				endStatus;
	META_TIME				absoluteTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	endStatus = calcAbsTimeForConvertTimeByCfileDirName(cFileDirName,
														playConHandle,
														timeOrigin,
														timeOffset,
														&absoluteTime);

	META_GO_SET_ERROR_3(	(endStatus == META_SUCCESS)
						||	(endStatus == META_WARN_AFTER_END)
						||	(endStatus == META_WARN_BEFORE_BEGIN),
						status,
						endStatus,
						"cFileDirName=%s, con=0x%lx, calcAbsTimeForConvertTimeByCfileDirName returned status=%s",
						cFileDirName,
						playConHandle,
						MetaUtlStatusToString(endStatus));

	/*	Return the time and/or convert it to a packet number, as requested.	*/
	status = calcPacketAndTimeForConvertTime(playConHandle,
											 absoluteTime,
											 pNewTime,
											 pPacketNumber);

	if (	(status == META_SUCCESS)
		&&	(endStatus != META_SUCCESS)
		)
	{
		status = endStatus;
	}

META_EXIT_POINT:
	META_PRINT_DEBUG_3( "cFileDirName=%s returning time=%s, packet=%s.",
						cFileDirName,
						((pNewTime) ? MetaUtlXi64ToHex(*pNewTime, hex64Buffer) : "-"),
						((pPacketNumber) ? MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2) : "-"));

	return(status);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupConvertPacket (META_CONTEXT        playConHandle,
                                  META_PACKET_NUM     packetNumber,
                                  META_TIME          *pTime,
                                  META_PACKET_NUM    *pNewPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaSupConvertPacket");
	META_STATUS				status;
	META_STATUS				tmpStatus;
	META_PACKET_NUM         pktNum;
	META_TIME               packetTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status = MetaIndexGetTime(playConHandle, packetNumber, &packetTime);
	if (   (status != META_SUCCESS)
		&& (status != META_WARN_AFTER_END)
		&& (status != META_WARN_BEFORE_BEGIN))
		{
			return(status);
		}

	if (   (status == META_WARN_AFTER_END)
		|| (status == META_WARN_BEFORE_BEGIN))
	{
		tmpStatus = MetaIndexGetOffset(playConHandle, packetTime, &pktNum);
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

	if(pTime)
	{
		 *pTime = packetTime;
	}

	if(pNewPacketNumber)
	{
		*pNewPacketNumber = pktNum;
	}

	META_PRINT_DEBUG_3( "MetaSupConvertPacket returning (status=%d, time=%s, packet=%s)",
		status,
		(pTime ? MetaUtlXi64ToHex(*pTime, hex64Buffer) : "-"),
		(pNewPacketNumber ? MetaUtlXi64ToHex(*pNewPacketNumber, hex64Buffer2) : "-"));

return(status);
}
#endif

#ifdef META_BUILD_ES_PES_INDEXING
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
	META_DEBUG_DEFINE_FUNC("MetaSupConvertPtsToTimeAndPacket");

	META_STATUS 			metaStatus;
	META_PACKET_NUM			searchStartPkt;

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
			META_PRINT_ERROR_2( "MetaSupGetPlaybackPosition con=0x%lx returned status = %d",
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
			META_PRINT_ERROR_1( "MetaIndexConvertPtsToTimeAndPacket returned status = %d",
						  metaStatus);
		}
	}
	else
	{
		META_PRINT_WARN_1( "origin = %d not currently supported",
					  origin);

		metaStatus = META_FAIL_INVALID_PARAM;
	}

	return (metaStatus);
}


#endif
/*===========================================================================*/
#ifdef HR20
META_STATUS MetaSupGetAdviseModeMinJump	(META_CONTEXT			playConHandle,
										 META_TIME			   *pMinJump)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetAdviseModeMinJump");
	META_STATUS		metaStatus;

	if (MinJumpHandlerFunction == NULL)
	{
		META_PRINT_FATAL_0( "MetaSupGetAdviseModeMinJump: No Conversion Function registered!");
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
	META_DEBUG_DEFINE_FUNC("MetaSupGetPolByPacketNum");
	META_STATUS		metaStatus;

	if (PolByPacketNumHandlerFunction == NULL)
	{
		META_PRINT_FATAL_0( "MetaSupGetPolByPacketNum: No get polarity by packet number Function registered!");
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
	META_DEBUG_DEFINE_FUNC("MetaSupGetPlaybackPosition");
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_PACKET_NUM				currentPacket;
	META_TIME					currentTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

    META_PRINT_TRACE_1( "MetaSupGetPlaybackPosition con=0x%lx ", playConHandle);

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
    META_PRINT_DEBUG_2( "MetaSupGetPlaybackPosition con=0x%lx, current pkt=%s ",
        playConHandle,
        MetaUtlXi64ToHex(currentPacket, hex64Buffer));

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
 * MetaSupRecordNotify -- A notification of the status of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		state				The relevant state
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime			Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupRecordNotify	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_STATE		state,
								 META_STATUS			status,
								 META_ERROR_TYPE		errorType,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("MetaSupRecordNotify");
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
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
	if (MetaUtlTestInvalidUI64(&packetTime))
	{
		XI64SetLong(&packetTime, 0, 0);
	}

	switch (state)
	{
	case META_STATE_OPEN:
		metaStatus = handleOpenRecordNotify(masterConHandle, status, errorType, packetNumber, packetTime);
		break;

	case META_STATE_PREPARE:
		metaStatus = handlePrepareRecordNotify(masterConHandle, status, errorType, packetNumber, packetTime);
		break;

	case META_STATE_RUN:
		metaStatus = handleRunRecordNotify(masterConHandle, status, errorType, packetNumber, packetTime);
		break;
	/*
	  An error occured during the RUN state
	 */
	case META_STATE_RUNNING:
		metaStatus = handleRunningRecordNotify(masterConHandle, status, errorType, packetNumber, packetTime);
		break;

	case META_STATE_STOP:
		metaStatus = handleStopRecordNotify(masterConHandle, status, errorType, packetNumber, packetTime);
		break;

	case META_STATE_FREE:
		metaStatus = handleFreeRecordNotify(masterConHandle, status, errorType, packetNumber, packetTime);
		break;

	case META_STATE_CLOSE:
		metaStatus = handleCloseRecordNotify(masterConHandle, status, errorType, packetNumber, packetTime);
		break;
	default:
		META_PRINT_DEBUG_2( "MetaSupRecordNotify unknown state: con=0x%lx state %d",
						  masterConHandle,
						  state);
		metaStatus = META_FAILURE;
	}

	return(metaStatus);
}
#endif
#if 0
/*
	This function never called
*/
/******************************************************************************
 *
 * MetaSupPlayNotify -- A notification of the status of the playback
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the Play Context
 *		state				The relevant state
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaSupPlayNotify	(META_CONTEXT			playConHandle,
								 META_CONTEXT_STATE		state,
								 META_STATUS			status,
								 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("MetaSupPlayNotify");
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	switch (state)
	{
	case META_STATE_OPEN:
		metaStatus = handleOpenPlayNotify(playConHandle, status, errorType);
		break;

	case META_STATE_PREPARE:
		metaStatus = handlePreparePlayNotify(playConHandle, status, errorType);
		break;

	case META_STATE_RUN:
		metaStatus = handleRunPlayNotify(playConHandle, status, errorType);
		break;
	/*
	  An error occured during the RUN state
	 */
	case META_STATE_RUNNING:
		metaStatus = handleRunningPlayNotify(playConHandle, status, errorType);
		break;

	case META_STATE_STOP:
		metaStatus = handleStopPlayNotify(playConHandle, status, errorType);
		break;

	case META_STATE_FREE:
		metaStatus = handleFreePlayNotify(playConHandle, status, errorType);
		break;

	case META_STATE_CLOSE:
		metaStatus = handleClosePlayNotify(playConHandle, status, errorType);
		break;
	default:
		META_PRINT_DEBUG_2( "MetaSupPlayNotify unknown state: con=0x%lx state %d",
						  playConHandle,
						  state);
		metaStatus = META_FAILURE;
	}

	return(metaStatus);
}
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
META_STATUS MetaReportRecordStarted	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaReportRecordStarted");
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
		META_PRINT_DEBUG_2( "fnRecordStart: %u(con=0x%lx)",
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
	META_DEBUG_DEFINE_FUNC("MetaReportRecordStopped");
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
		META_PRINT_DEBUG_2( "fnRecordStop: %p(con=0x%lx)",
					pMasterContext->fnRecordStopNotify,
					masterConHandle);

		(*pMasterContext->fnRecordStopNotify) (masterConHandle);
	}
	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaReportPlayStopped	(META_CONTEXT			playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaReportPlayStopped");
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	Get the Context to ensure it is valid, returning on error.
	*/
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if (pPlayContext->fnPlayStopNotify)
	{
		META_PRINT_DEBUG_2( "MetaReportPlayStopped: %p(con=0x%lx)",
			pPlayContext->fnPlayStopNotify,
			playConHandle);

		(*pPlayContext->fnPlayStopNotify)(playConHandle);
	}
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaReportVerifierRange	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		startPacketNumber,
									 META_PACKET_NUM		endPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaReportVerifierRange");
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_PACKET_NUM				currentPacketNumber;
	META_TIME					currentTime;
	META_TIME				   *pCurrentTime;
	META_PLAYBACK_TYPE			playType;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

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

		META_PRINT_DEBUG_4( "fnRange: %s:%s, pkt=%s, tim=%s",
					  MetaUtlXi64ToHex(startPacketNumber, hex64Buffer),
					  MetaUtlXi64ToHex(endPacketNumber, hex64Buffer2),
					  MetaUtlXi64ToHex(currentPacketNumber, hex64Buffer3),
					  MetaUtlXi64ToHex(currentTime, hex64Buffer4));

		(*pPlayContext->fnPlaybackRangeNotify) (playConHandle, startPacketNumber, endPacketNumber, currentPacketNumber, currentTime);
		pPlayContext->isRangeReported = XTRUE;
	}

	return(META_SUCCESS);
}


#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
META_STATUS MetaRepConversionProgress	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		conversionPacket,
										 META_STATUS			conversionStatus)
{
	META_DEBUG_DEFINE_FUNC("MetaRepConversionProgress");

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
	META_DEBUG_DEFINE_FUNC("MetaRepConversionEnd");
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
		META_PRINT_FATAL_1( "MetaRepConversionEnd: invalid handle %u!",
					  masterConHandle);
	}
	else
	{
	META_PRINT_DEBUG_2( "MetaRepConversionEnd(con=0x%lx); rec=0x%lx.",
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
	META_DEBUG_DEFINE_FUNC("MetaRecordAttach");
	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;

	/*
	  Get a pointer to the Master Context.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "MetaRecordAttach: invalid handle %lu!",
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
	META_PRINT_DEBUG_3( "MetaRecordAttach(con=0x%lx); rec=0x%x play=%u.",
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
	META_DEBUG_DEFINE_FUNC("MetaPlayAttach");
	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get a pointer to the Context.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "MetaPlayAttach: invalid handle %lu!",
					  playConHandle);
	}
	else
	{
		META_PRINT_DEBUG_2( "MetaPlayAttach(con=0x%lx); play=%u.",
					  playConHandle,
					  pPlayContext->playAttachCount);

		pPlayContext->playAttachCount++;
	}

	return(metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaRecordDetach	(META_CONTEXT			masterConHandle,
									 META_ACTION_TYPE		actionType)
{
	META_DEBUG_DEFINE_FUNC("MetaRecordDetach");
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
			META_PRINT_FATAL_1( "MetaRecordDetach: invalid handle %lu!",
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
		META_PRINT_DEBUG_3( "MetaRecordDetach(M.con=0x%lx); rec=0x%x, play=%u.",
					  masterConHandle,
					  pMasterContext->recordAttachCount,
					  pPlayContext->playAttachCount);

		if (   pMasterContext->recordAttachCount == 0
			|| pPlayContext->playAttachCount == 0)
		{
			META_PRINT_FATAL_2( "MetaRecordDetach: No Record/play attachments to M.Con 0x%lx P.Con 0x%lx!",
						  masterConHandle,
						  masterConInfo.playConHandle);
			metaStatus = META_FAIL_INVALID_CONTEXT_MODE;
		}
		else
		{
			pMasterContext->recordAttachCount--;
			pPlayContext->playAttachCount--;
			/*
			 update last MBLOCK only if it is the last opened record or append
			 [the attach count already decreased].
			 (record and truncate are both record)
			  TODO!!!!!!!!!!!!!!!!!!!!
			  If there is more than one actionType bit set here, that means
			  that the attachCount >= 1.
			  Thus, MetaRecordDetach won't call MetaManStopRecord, and thus
			  MetaUtlRecordPlayDetach won't be called.  But we must remove the
			  actionType bit of what we are closing, so do so here as
			  a temporary patch until we have a more general solution.
			  If actionType is record then only if the attach count is 1 it
			  is the last record since the attach count 1 is related to the GC.
			  Reminder: only record and GC can be set together.
			*/

			if (masterConInfo.actionType == (META_ACTION_TYPE_RECORD|META_ACTION_TYPE_GC))
			{
				if (	(META_ACTION_TYPE_GC == actionType)
					/*it is the last record so remove its action type*/
					||	(	(META_ACTION_TYPE_RECORD == actionType)
						&&	(pMasterContext->recordAttachCount == 1)
						)
					)
				{
					META_PRINT_DEBUG_2(
						"MetaRecordDetach: M.Con 0x%lx removing action type=%s",
						masterConHandle,
						((actionType == META_ACTION_TYPE_GC)?"META_ACTION_TYPE_GC":"META_ACTION_TYPE_RECORD"));

					metaStatus = MetaUtlSetActionType(
											masterConHandle,
											XTRUE,
											(masterConInfo.actionType &~actionType));
					if (metaStatus != META_SUCCESS)
					{
						META_PRINT_ERROR_2(
										"MetaRecordDetach con=0x%lx: "
										"call to MetaUtlSetActionType returned status %d",
										masterConHandle,
										metaStatus);
					}
					/* it is the last record so update the last MBLOCK*/
					if ((META_ACTION_TYPE_RECORD == actionType)
						&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE))
					{
						metaStatus = MetaManUpdateLastEntryToLastMblock (masterConHandle);
						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_ERROR_2(
											"MetaRecordDetach con=0x%lx: "
											"call to MetaManUpdateLastEntryToLastMblock returned status %d",
											masterConHandle,
											metaStatus);
						}
					}
				}
			}
			/* only one connection is open record/pdl/gc */
			else
			{
			/*
				update last MBLOCK only if it is the last opened record or append
				[the attach count already decreased].
				(record and truncate are both record)
			*/
				if (	(META_ARE_FILES_USED_IN_REC(actionType))
					&&	(	(actionType == META_ACTION_TYPE_PDL)
						||	(	(actionType == META_ACTION_TYPE_RECORD)
							&&	(0 == pMasterContext->recordAttachCount)
							)
						)
					&&  (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				  )

				{
					metaStatus = MetaManUpdateLastEntryToLastMblock (masterConHandle);

				}
			}

			if(   pMasterContext->recordAttachCount == 0
			   && pPlayContext->playAttachCount == 0)
			{
				pMasterContext->masterConHandle = META_NULL_HANDLE;
				pPlayContext->playConHandle		= META_NULL_HANDLE;
				pMasterContext->packetSize		= 0U;

				tempStatus = MetaManStopRecord(masterConHandle, XTRUE);
				if (tempStatus != META_SUCCESS)
				{
					metaStatus = tempStatus;
				}

				pMasterContext->fnRecordStartNotify = NULL;
				pMasterContext->fnRecordStopNotify = NULL;
				pMasterContext->fnRecordErrorNotify = NULL;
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
	META_DEBUG_DEFINE_FUNC("MetaPlayDetach");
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
			META_PRINT_FATAL_1( "MetaPlayDetach: invalid handle %lu!",
						  playConHandle);
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "MetaPlayDetach(con=0x%lx); rec=0x%x, play=%u.",
					  playConHandle,
					  pMasterContext->recordAttachCount,
					  pPlayContext->playAttachCount);

		if (pPlayContext->playAttachCount == 0)
		{
			META_PRINT_FATAL_1( "MetaPlayDetach: No Play attachments to Context %lu!",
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
				 pPlayContext->fnPlayStopNotify		 = NULL;
				 pPlayContext->playStateNotify		 = NULL;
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
				 /*
				     Passing actionType from masterConInfo since if we got here,
				     the recordAttachCount was only 1 before, which means that
				     the action type has only one bit set, so it will be either for GC or
				     for RECORD, not both at this point.
				 */

				 if (	((masterConInfo.actionType == META_ACTION_TYPE_RECORD)
					 ||	(masterConInfo.actionType == META_ACTION_TYPE_PDL))
					 && (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE))
				 {
					 tempStatus = MetaManUpdateLastEntryToLastMblock (masterConInfo.masterConHandle);

					 if ( (metaStatus == META_SUCCESS) && (tempStatus != META_SUCCESS) )
					 {
						 metaStatus = tempStatus;
					 }
				 }

				 metaStatus = MetaManStopRecord(masterConInfo.masterConHandle, XFALSE);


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
#ifdef META_BUILD_LEGACY
META_STATUS MetaSupGetPmtByTime		(META_CONTEXT			playConHandle,
									 const char				*pmtVariableName,
									 int					timeOrigin,
									 META_TIME				timeOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetPmtByTime");
	META_STATUS					metaStatus;
	META_STATUS                 convertStatus;
	TASK_MSG					taskMsg;

	META_TIME				absoluteTime;
	META_PACKET_NUM         reqPkt;


	META_PRINT_DEBUG_1( "MetaSupGetPmtByTime(con=%u)", playConHandle);

	/*
	  Convert the time to an absolute time.
	 */
	convertStatus = MetaSupConvertTime(playConHandle, timeOrigin, timeOffset, &absoluteTime, &reqPkt);

	if ( (convertStatus != META_SUCCESS)
			&& (convertStatus != META_WARN_AFTER_END)
			&& (convertStatus != META_WARN_BEFORE_BEGIN))
	{
		return(convertStatus);
	}

	taskMsg.msgId = MSG_GET_PMT_ONLY;
	taskMsg.contextHandle = playConHandle;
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
#endif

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
	return (MetaManFlushRecord(masterConHandle, XFALSE));
}

/*===========================================================================*/
META_STATUS MetaSupAsyncPrepareRecord	(META_CONTEXT			masterConHandle,
	 									 META_PREPARE_ACTIVITY	prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncPrepareRecord");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncPrepareRecord(con=%lu)", masterConHandle);

	/*
	  Get the Context.
	  If inside MetaSupPrepareRecord we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupPrepareRecord we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncPrepareRecord failed to getMasterContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */
		taskMsg.msgId = MSG_PREPARE_RECORD;
		taskMsg.contextHandle = masterConHandle;
		taskMsg.perMsgData.prepareActivity = prepareActivity;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncPrepareRecord: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupAsyncRunRecord	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncRunRecord");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncRunRecord(con=%lu)", masterConHandle);

	/*
	  Get the Context.
	  If inside MetaSupRunRecord we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupRunRecord we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncRunRecord failed to getMasterContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */

		taskMsg.msgId = MSG_RUN_RECORD;
		taskMsg.contextHandle = masterConHandle;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncRunRecord: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupAsyncStopRecord	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncStopRecord");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncStopRecord(con=%lu)", masterConHandle);

	/*
	  Get the Context.
	  If inside MetaSupStopRecord we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupStopRecord we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncStopRecord failed to getMasterContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */

		taskMsg.msgId = MSG_STOP_RECORD;
		taskMsg.contextHandle = masterConHandle;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncStopRecord: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupAsyncFreeRecord	(META_CONTEXT		masterConHandle,
									 META_PREPARE_ACTIVITY	prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncFreeRecord");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncFreeRecord(con=%lu)", masterConHandle);

	/*
	  Get the Context.
	  If inside MetaSupFreeRecord we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupFreeRecord we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncFreeRecord failed to getMasterContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */

		taskMsg.msgId = MSG_FREE_RECORD;
		taskMsg.contextHandle = masterConHandle;
		taskMsg.perMsgData.prepareActivity = prepareActivity;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncFreeRecord: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupAsyncPreparePlayback	(META_CONTEXT			playConHandle,
	 									 META_PREPARE_ACTIVITY	prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncPreparePlayback");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncPreparePlay(con=%lu)", playConHandle);

	/*
	  Get the Context.
	  If inside MetaSupPreparePlayback we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupPreparePlayback we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getPlayContext(playConHandle, &pPlayContext);
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncPreparePlayback failed to getPlayContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */

		taskMsg.msgId = MSG_PREPARE_PLAY;
		taskMsg.contextHandle = playConHandle;
		taskMsg.perMsgData.prepareActivity = prepareActivity;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncPreparePlay: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupAsyncRunPlayback	(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncRunPlayback");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncRunPlay(con=%lu)", playConHandle);

	/*
	  Get the Context.
	  If inside MetaSupRunPlayback we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupRunPlayback we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getPlayContext(playConHandle, &pPlayContext);
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncRunPlayback failed to getPlayContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */

		taskMsg.msgId = MSG_RUN_PLAY;
		taskMsg.contextHandle = playConHandle;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncPreparePlay: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupAsyncStopPlayback	(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncStopPlayback");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncStopPlay(con=%lu)", playConHandle);

	/*
	  Get the Context.
	  If inside MetaSupStopPlayback we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupStopPlayback we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getPlayContext(playConHandle, &pPlayContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncStopPlayback failed to getPlayContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */

		taskMsg.msgId = MSG_STOP_PLAY;
		taskMsg.contextHandle = playConHandle;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncStopPlay: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupAsyncFreePlayback	(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupAsyncFreePlayback");
	META_STATUS					metaStatus;
	TASK_MSG					taskMsg;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	META_PRINT_DEBUG_1( "MetaSupAsyncFreePlay(con=%lu)", playConHandle);

	/*
	  Get the Context.
	  If inside MetaSupFreePlayback we cannot get the context,
	  we have no way of sending a callback to meta_prp (as it is stored in the
	  context).  So we check that we can get the context here (since if here
	  we are able to, then most likely in MetaSupFreePlayback we will be able to.
	  If here we are unable to get the context, we return a failure status.
	  Meta_prp, upon receiving the failure status, knows not to wait for the
	  asyncrhonous callback.
	 */

	metaStatus = getPlayContext(playConHandle, &pPlayContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaSupAsyncFreePlayback failed to getPlayContext, status=%d",
			metaStatus);
	}
	else
	{
		/*
		  Prepare message to send to task.
		 */

		taskMsg.msgId = MSG_FREE_PLAY;
		taskMsg.contextHandle = playConHandle;

		metaStatus = sendMessageToTask(&taskMsg);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
							"MetaSupAsyncFreePlay: failed to sendMessageToTask (con=0x%lx)",
							taskMsg.contextHandle);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSupInvalidateCurPos	(META_CONTEXT		playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupInvalidateCurPos");

    META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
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
		META_PRINT_FATAL_2( "MetaSupSetPlaybackTime: called on Context=0x%lx playback type=%d!",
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

   	NDS_OS_Enter_Critical();
    META_PRINT_DEBUG_1( "MetaSupInvalidateCurPos con=0x%lx invalidate the current pos",
					playConHandle);
	MetaUtlSetInvalidUI64(&pPlayContext->currentPacket);
	MetaUtlSetInvalidUI64(&pPlayContext->currentTime);
	NDS_OS_Exit_Critical();

    return (META_SUCCESS);

}

/*===========================================================================*/
META_STATUS MetaSupUpdateCurPos	(META_CONTEXT		playConHandle)
{
    return(MetaVarUpdateCurrentPos(playConHandle));
}

/*===========================================================================*/
META_STATUS MetaSupMblockRefreshTimerTick(XULONG userDataHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupMblockRefreshTimerTick");

	TASK_MSG taskMsg;


	META_PRINT_DEBUG_1(
				"MetaSupMblockRefreshTimerTick was called con=0x%lx",
				userDataHandle);

	taskMsg.msgId = MSG_MBLOCK_REFRESH;
	taskMsg.contextHandle = (META_CONTEXT)userDataHandle;
	return(sendMessageToTask(&taskMsg));
}

/*===========================================================================*/
META_STATUS MetaSupDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaSupDeleteFiles");

	META_STATUS		metaStatus;
	META_CONTEXT	masterConHandle;

	metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle);

	/*
	  If delete was called and the directory is used then it is a bug.
	  We assume that mfs calls delete only after the session with MFS was
	  closed and all vfiles were deleted.
	  Regarding PDL, we assume the same.
	*/
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_FATAL_2(
				"MetaSupDeleteFiles: dir [%s], mCon[0x%lx] is still active,"
				" cannot delete",
				(char*)directoryHandle,
				masterConHandle);

		metaStatus = META_FAILURE;
	}
	/* The directory is not used, files can be deleted */
	else
	{
		metaStatus = META_SUCCESS;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaManDeleteFiles(directoryHandle);
	}

	if(fnDeleteFilesNotifyFunction != NULL)
	{
		(*(fnDeleteFilesNotifyFunction))(directoryHandle);
	}

	return(metaStatus);
}

/*===========================================================================*/
#ifndef META_BUILD_HN_CLIENT
META_STATUS MetaSupGetPlaybackByDirByTimeOrBytes(
										META_FILE_DIR	directoryHandle,
										META_URL		dest_url,
										XI64            absTime,
										XI64            bytes,
										META_CONTEXT	*pPlayConHandle,
										XBOOL			*pbNewPlayOpened)
{
	META_DEBUG_DEFINE_FUNC("MetaSupGetPlaybackByDirByTimeOrBytes");

	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	META_CONTEXT				masterConHandle;
	XBOOL						bLookForRealPlay;
	XBOOL						bSemRequired;
	META_CONTEXT_OFF			contextOff;
	unsigned int				packetSize;
	META_PACKET_NUM 			packetSize64;
	META_PACKET_NUM 			requestedPacket;
#ifdef META_MFS_PLATFORM
	META_PACKET_NUM				startPkt;
	META_TIME					startTime;
	META_PACKET_NUM				endPkt;
	META_TIME					endTime;
#endif
#ifndef META_NON_DEBUG
	META_HEX64		            hex64Buffer;
	META_HEX64		            hex64Buffer1;
	META_HEX64		            hex64Buffer2;
	META_HEX64		            hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	META_PRINT_DEBUG_3	("dir=%s, time=%s, byte=%s",
		(char*)directoryHandle,
		MetaUtlXi64ToHex(absTime, hex64Buffer),
		MetaUtlXi64ToHex(bytes, hex64Buffer1));

	*pbNewPlayOpened	= XFALSE;
	bLookForRealPlay	= XTRUE;
	bSemRequired		= XFALSE;
	packetSize			= 0U;

	if	(	(MetaUtlTestInvalidUI64(&absTime))
		&&	(MetaUtlTestInvalidUI64(&bytes)))
	{
		/*
			if there are no requested position, use the minimal play of new
			playback, since a real playback may be outside the boundaries
		*/
		bLookForRealPlay = XFALSE;
	}

	metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
	/*** START of Critical Section ***/

	if (metaStatus == META_SUCCESS)
	{
		bSemRequired		= XTRUE;

		/* looking for master context for this dir */
		metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			*pbNewPlayOpened	= XTRUE;
			/*
				changing the status, since it's legitimate that there is no
				record to the requested directory
			*/
			metaStatus			= META_SUCCESS;
		}
	}
	else
	{
		META_PRINT_ERROR_2(
			"MetaUtlAcquireContextSem (start/stop sem) failed (status = %s [%u]",
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}

	/*
		The Master Context is allocated so there must be a play context, either
		a real play context or the play context of the master context.
		Use an already allocated play context.
		if using a real playback, verify that the playback include the requested
		position in its boundaries
	*/

	if	(	(metaStatus == META_SUCCESS)
		&&	(*pbNewPlayOpened == XFALSE))
	{
		if (bLookForRealPlay == XTRUE)
		{
			contextOff = 0;
			while (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaUtlGetNextRealPlayContext(masterConHandle, &contextOff, pPlayConHandle);

				/*
					in case we want to verify the boundaries according to byte
					we need to convert the bytes to packet
				*/
				if	(	(metaStatus == META_SUCCESS)
					&&	(!MetaUtlTestInvalidUI64(&bytes))
					&&	(packetSize == 0U))
				{
					metaStatus = MetaSupGetTransportPacketSize(*pPlayConHandle, &packetSize);
					if(metaStatus != META_SUCCESS)
					{
						META_PRINT_FATAL_2(
							"MetaSupGetTransportPacketSize failed "
							"(metaStatus = %s [%d]).",
							MetaUtlStatusToString(metaStatus),
							metaStatus);
					}
					else
					{
						XI64SetLong(&packetSize64, 0, (XULONG)packetSize);
						XI64Div(&requestedPacket, &bytes, &packetSize64);
						META_PRINT_DEBUG_2	(
							"packet size=%u, pakcet=%s",
							packetSize,
							MetaUtlXi64ToHex(requestedPacket, hex64Buffer));
					}
				}

#ifdef META_MFS_PLATFORM
				/* verifying that the playback is inside the boundaries */
				if	(metaStatus == META_SUCCESS)
				{
					MetaMfsGetPlaybackBoundaries (
									*pPlayConHandle,
									XTRUE,
									NULL,
									NULL,
									&startPkt,
									&startTime,
									&endPkt,
									&endTime);
					META_PRINT_DEBUG_5 (
						"playCon=0x%lx, boundaries: pkt %s:%s, time %s:%s",
						*pPlayConHandle,
						MetaUtlXi64ToHex(startPkt, hex64Buffer),
						MetaUtlXi64ToHex(endPkt, hex64Buffer1),
						MetaUtlXi64ToHex(startTime, hex64Buffer2),
						MetaUtlXi64ToHex(endTime, hex64Buffer3));

					/* verify the boundaries according to byte/packet */
					if (!MetaUtlTestInvalidUI64(&bytes))
					{
						if	(	(XI64GE(&requestedPacket, &startPkt))
							&&	(!XI64GR(&requestedPacket, &endPkt)))
						{
							/* use this play context */
							META_PRINT_DEBUG_1	(
								"playCon=0x%lx has the right boundaries",
								*pPlayConHandle);
							break;
						}
					}
					/* verify the boundaries according to time*/
					else
					{
						if	(	(XI64GE(&absTime, &startTime))
							&&	(!XI64GR(&absTime, &endTime)))
						{
							/* use this play context */
							META_PRINT_DEBUG_1	(
								"playCon=0x%lx has the right boundaries",
								*pPlayConHandle);
							break;
						}
					}
				}
#endif
				contextOff++;
			}
		}

		/*
			we didn't find a real playback (or didn't look for it),
			so use the minimal playback
		*/
		if	(	(metaStatus == META_FAIL_NO_AVAIL_CONTEXT)
			||	(	(bLookForRealPlay == XFALSE)
				&&	(metaStatus == META_SUCCESS)))
		{
			metaStatus = MetaUtlGetMinimalPlayContext(masterConHandle, pPlayConHandle);
			if (metaStatus != META_SUCCESS)
			{
				if (metaStatus == META_FAIL_NO_AVAIL_CONTEXT)
				{
					META_PRINT_DEBUG_0 (
						"There is no minimal palyback, opening a new playback");
					*pbNewPlayOpened = XTRUE;
					metaStatus = META_SUCCESS;
				}
				else
				{
					/* error */
					META_PRINT_ERROR_3 (
						"MetaUtlGetMinimalPlayContext (master_con 0x%lx) failed "
						"(status = %s [%u]",
						masterConHandle,
						MetaUtlStatusToString(metaStatus),
						metaStatus);
				}
			}
			else
			{
				/* use minimal playback */
				META_PRINT_DEBUG_1	(
					"using minimal playContext playCon=0x%lx",
					*pPlayConHandle);
			}
		}

		/*
			increase the attach count to avoid closing the playback
			(by its creator) while we using it.
		*/
		if	(	(metaStatus == META_SUCCESS)
			&&	(*pbNewPlayOpened == XFALSE))
		{
			META_PRINT_DEBUG_3	(
				"there is a playback for dir %s using it. "
				"master_con=0x%lx, playCon=0x%lx",
				(char*)directoryHandle,
				masterConHandle,
				*pPlayConHandle);
			metaStatus = MetaPlayAttach (*pPlayConHandle);
		}
	}

	/*** END of Critical Section ***/
	if (bSemRequired == XTRUE)
	{
		tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE);
		if	(	(tempStatus != META_SUCCESS)
			&&	(metaStatus == META_SUCCESS)
			)
		{
			metaStatus = tempStatus;
		}
	}

	/* there is a NO master context for the requested directory open new one */
	if	(	(metaStatus == META_SUCCESS)
		&&	(*pbNewPlayOpened == XTRUE))
	{
		META_PRINT_DEBUG_1	("there is no any playback for dir %s open new one",
			(char*)directoryHandle);

		metaStatus = MetaSupOpenPlayback(
			NULL,
			directoryHandle,
			dest_url,
			NULL,
			NULL,
			META_ACTION_TYPE_GENERAL,
			NULL,
			NULL,
			pPlayConHandle);
	}

	return(metaStatus);
}
#endif
/*===========================================================================*/
#ifndef META_BUILD_HN_CLIENT
META_STATUS MetaSupReleasePlayback(	META_CONTEXT	playConHandle,
									XBOOL			bClosePlayback)
{
	META_STATUS					metaStatus;

	/*
		If a convert used an existing playback, and the playback is closed in the
		middle of the convert, the playback (in terms of MDI) won't really be closed
		until after the convert finishes.
	*/
	if (bClosePlayback == XTRUE)
	{
		metaStatus = MetaSupClosePlayback(playConHandle);
	}
	else
	{
		metaStatus = MetaPlayDetach(playConHandle);
	}

	return(metaStatus);
}
#endif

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
static void playDriverPositionTask	(void				   *mdiDummy)
{
	META_DEBUG_DEFINE_FUNC("playDriverPositionTask");

	TASK_MSG						taskMsg;
	META_PLAY_NOTIFY_FUNCS		  **ppPlayNotifyFunctions;
	META_FN_PL_POS_NOTIFY			fnPlayPositionNotify;
	META_FN_PL_RANGE_MODE_NOTIFY	fnPlayRangeModeNotify;
#ifdef META_BUILD_LEGACY
	META_FN_PL_RANGE_NOTIFY			fnPlayRangeNotify;
	META_FN_PL_SPEED_NOTIFY			fnPlaySpeedNotify;
	META_FN_PL_ADVISE_RANGE_NOTIFY	fnPlayAdviseRangeNotify;
#endif
	int								creationComplete;
	META_PLAYBACK_TYPE				playType;

	/*
	  Wait for the Context Control Semaphore to be released, before starting.
	 */
	creationComplete = (MetaUtlAcquireContextSem(META_NULL_HANDLE) == META_SUCCESS) &&
					   (MetaUtlReleaseContextSem(META_NULL_HANDLE) == META_SUCCESS);
	META_PRINT_DEBUG_0( "playDriverPositionTask starting ...");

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
			if (MetaUtlGetPlaybackType(taskMsg.contextHandle, &playType) != META_SUCCESS)

			{
				META_PRINT_FATAL_1( "playDriverPositionTask: failed to get playback type "
									"taskMsg.contextHandle=0x%lx",
										taskMsg.contextHandle);
				break;
			}

			if (playType != META_PLAYBACK_CLIENT)
			{
				if (MetaVarSetPlayPacket(taskMsg.contextHandle, taskMsg.perMsgData.packetNumber) != META_SUCCESS)
				{
					/*
					  MetaVarSetPlayPacket reported an error, but stay in the loop.
					 */
					break;
				}
			}
			fnReportPlaybackPacket(taskMsg.contextHandle, taskMsg.perMsgData.packetNumber);
			break;
		case MSG_PMT_ASSIGN_NOTIFY:
			/*
			  Function MetaSchedAssignNotify has sent us this message, with
			  parameters to be passed back to an Assignment Notification function.
			  The function to be called is not included in the .h file, as it
			  will be removed once we have removed the restriction described in
			  MetaSchedAssignNotify's header.
			 */
			(*taskMsg.perMsgData.notifyData.fnAssignNotify) (	taskMsg.contextHandle, taskMsg.perMsgData.notifyData.variableHandle, taskMsg.perMsgData.notifyData.assignHandle);
			break;
		case MSG_BUFFER_ASSIGN_NOTIFY:
			/*
			  Function MetaSchedBufferNotify has sent us this message, with
			  parameters to be passed back to an Assignment Notification function.
			  The function to be called is not included in the .h file, as it
			  will be removed once we have removed the restriction described in
			  MetaSchedBufferNotify's header.
			 */
			(*taskMsg.perMsgData.notifyBuffer.fnBufferNotify) (taskMsg.contextHandle, taskMsg.perMsgData.notifyBuffer.variableHandle);
			break;
		case MSG_GENERAL_NOTIFY:
			(*taskMsg.perMsgData.notifyGeneral.fnGeneralNotify)(taskMsg.perMsgData.notifyGeneral.cookie);
		case MSG_TERM_NOTIFY:
			handleTermNotify();
			break;
		case MSG_REPORT_PACKET:
			/*
			  Call each playback position notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aActivePlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aActivePlayNotifyFunctions[numActivePlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlayPositionNotify = (*ppPlayNotifyFunctions)->fnPlayPositionNotify;
				if (fnPlayPositionNotify)
				{
					(*fnPlayPositionNotify) (taskMsg.contextHandle, taskMsg.perMsgData.packetNumber);
				}
			}
			break;
		case MSG_SET_PLAY_RANGE_MODE:
			/*
			  Call each set mode playback notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aActivePlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aActivePlayNotifyFunctions[numActivePlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlayRangeModeNotify = (*ppPlayNotifyFunctions)->fnPlayRangeModeNotify;
				if (fnPlayRangeModeNotify)
				{
					(*fnPlayRangeModeNotify) (taskMsg.contextHandle, taskMsg.perMsgData.playRangeMode);
				}
			}
			break;
#ifdef META_BUILD_LEGACY
		case MSG_ADVISE_RANGE:
			/*
			Call each of the advise range notification functions, in order of registration.
			*/
			for (ppPlayNotifyFunctions = &aActivePlayNotifyFunctions[0];
					ppPlayNotifyFunctions < &aActivePlayNotifyFunctions[numActivePlayNotifyFunctions];
					ppPlayNotifyFunctions++)
			{
				fnPlayAdviseRangeNotify = (*ppPlayNotifyFunctions)->fnPlayAdviseRangeNotify;
				if (fnPlayAdviseRangeNotify)
				{
					(*fnPlayAdviseRangeNotify) (taskMsg.contextHandle, taskMsg.perMsgData.adviseRange.rangeStart, taskMsg.perMsgData.adviseRange.rangeLength);
				}
			}
			break;
		case MSG_REQUEST_RANGE:
			/*
			  Call each playback range notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aActivePlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aActivePlayNotifyFunctions[numActivePlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlayRangeNotify = (*ppPlayNotifyFunctions)->fnPlayRangeNotify;
				if (fnPlayRangeNotify)
				{
					(*fnPlayRangeNotify) (taskMsg.contextHandle, taskMsg.perMsgData.rangeData.rangeStart, taskMsg.perMsgData.rangeData.rangeLength);
				}
			}
			break;
		case MSG_REPORT_SPEED:
			/*
			  Call each playback speed notification function that has been
			  registered.
			 */
			for (ppPlayNotifyFunctions = &aActivePlayNotifyFunctions[0];
				 ppPlayNotifyFunctions < &aActivePlayNotifyFunctions[numActivePlayNotifyFunctions];
				 ppPlayNotifyFunctions++)
			{
				fnPlaySpeedNotify = (*ppPlayNotifyFunctions)->fnPlaySpeedNotify;
				if (fnPlaySpeedNotify)
				{
					(*fnPlaySpeedNotify) (taskMsg.contextHandle, taskMsg.perMsgData.playbackSpeed);
				}
			}
			break;
		case MSG_GET_PMT_ONLY:
			if (MetaSrvGetPmtByTime(taskMsg.contextHandle,
									taskMsg.perMsgData.getPmtMsg.pmtReqPkt,
									taskMsg.perMsgData.getPmtMsg.pmtVarName)!= META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSrvGetPmtByTime: failed to get PMT");
			}
			break;
#endif
		case MSG_FLUSH_ALL:
			/* flush_all message */
			if (MetaUtlFlushAll()!= META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaUtlFlushAll: failed");
			}
			break;
		case MSG_PREPARE_RECORD:
			if (MetaSupPrepareRecord(taskMsg.contextHandle, taskMsg.perMsgData.prepareActivity) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupPrepareRecord: failed");
			}
			break;
		case MSG_RUN_RECORD:
			if (MetaSupRunRecord(taskMsg.contextHandle) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupRunRecord: failed");
			}
			break;
		case MSG_STOP_RECORD:
			if (MetaSupStopRecord(taskMsg.contextHandle) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupStopRecord: failed");
			}
			break;
		case MSG_FREE_RECORD:
			if (MetaSupFreeRecord(taskMsg.contextHandle, taskMsg.perMsgData.prepareActivity) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupFreeRecord: failed");
			}
			break;
		case MSG_PREPARE_PLAY:
			if (MetaSupPreparePlayback(taskMsg.contextHandle, taskMsg.perMsgData.prepareActivity) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupPreparePlayback: failed");
			}
			break;
		case MSG_RUN_PLAY:
			if (MetaSupRunPlayback(taskMsg.contextHandle) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupRunPlayback: failed");
			}
			break;
		case MSG_STOP_PLAY:
			if (MetaSupStopPlayback(taskMsg.contextHandle) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupStopPlayback: failed");
			}
			break;
		case MSG_FREE_PLAY:
			if (MetaSupFreePlayback(taskMsg.contextHandle) != META_SUCCESS)
			{
				META_PRINT_ERROR_0( "MetaSupFreePlayback: failed");
			}
			break;
		    case MSG_MBLOCK_REFRESH:
			if (mblockRefresh(taskMsg.contextHandle) != META_SUCCESS)
			{
			    META_PRINT_ERROR_0( "MetaSupMblockRefresh: failed");
			}
			break;
		default:
			META_PRINT_FATAL_1( "playDriverPositionTask: Invalid message ID %u!",
						  taskMsg.msgId);
			break;
		}
	}

	/*
	  An error occurred.  Report it and go into an infinite loop.
	 */
	META_PRINT_FATAL_0( "playDriverPositionTask fatal error!");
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
	taskMsg.contextHandle			= playConHandle;
	taskMsg.perMsgData.packetNumber	= packetNumber;
	return(sendMessageToTask(&taskMsg));
}

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * handleOpenRecordNotify -- A notification of the open state of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime			Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleOpenRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleOpenRecordNotify");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleOpenRecordNotify con=0x%lx, status=%d, pMasterContext->syncStatus=%d, pMasterContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				masterConHandle,
				status,
				pMasterContext->syncStatus[META_SUP_STATE_OPEN],
				pMasterContext->asyncStatus[META_SUP_STATE_OPEN],
				pMasterContext->callbackCount[META_SUP_STATE_OPEN] +1,
				recordCallbackCount[META_SUP_STATE_OPEN],
				(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)?"XTRUE":"XFALSE");

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pMasterContext->callbackCount[META_SUP_STATE_OPEN]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pMasterContext->asyncStatus[META_SUP_STATE_OPEN] == META_SUCCESS)
	   )
	{
		pMasterContext->asyncStatus[META_SUP_STATE_OPEN]	= status;
		pMasterContext->errorType							= errorType;
		pMasterContext->packetNumber						= packetNumber;
		pMasterContext->packetTime							= packetTime;
	}

	/*
		If syncStatus was succesful, that means all the synchronous notifications
		were successful, so we wait for all the asynchronous callbacks.
		If syncStatus was failure, that means that perhaps not all the tasks got their
		messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

	*/

	if	(	(		(pMasterContext->syncStatus[META_SUP_STATE_OPEN] == META_SUCCESS)
       			&&	(pMasterContext->callbackCount[META_SUP_STATE_OPEN] == recordCallbackCount[META_SUP_STATE_OPEN])
        		&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)
			)
  	    ||  (		(pMasterContext->syncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
        		&&	(pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN] == pMasterContext->callbackCount[META_SUP_STATE_OPEN])
           		&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)
				&&	(pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
       		)
	   )
	{
		NDS_OS_Exit_Critical();
		if (pMasterContext->recordStateNotify)
		{
			META_PRINT_DEBUG_1( "fnRecordOpen: con=0x%lx state META_STATE_OPEN",
						  masterConHandle);

			/*
				Notify with synchronous error if there was
				(using current errorType, packetNumber, and packetTime) ???;
				otherwise notify with async status using errorType,
				packetNumber, and packetTime of masterContext (which is of the
				first async error)
			*/
			if (pMasterContext->syncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
			{
				(*(pMasterContext->recordStateNotify)) (masterConHandle,
									  pMasterContext->connectionHandle,
									  META_STATE_OPEN,
									  META_PREPARE_ACTIVITY_UNDEF,
									  pMasterContext->syncStatus[META_SUP_STATE_OPEN],
									  errorType,
									  packetNumber,
									  packetTime);
			}
			else if (pMasterContext->asyncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
			{
				(*(pMasterContext->recordStateNotify)) (masterConHandle,
									  pMasterContext->connectionHandle,
									  META_STATE_OPEN,
									  META_PREPARE_ACTIVITY_UNDEF,
									  pMasterContext->asyncStatus[META_SUP_STATE_OPEN],
									  pMasterContext->errorType,
									  pMasterContext->packetNumber,
									  pMasterContext->packetTime);
			}
			else
			{
				(*(pMasterContext->recordStateNotify)) (masterConHandle,
									  pMasterContext->connectionHandle,
									  META_STATE_OPEN,
									  META_PREPARE_ACTIVITY_UNDEF,
									  pMasterContext->asyncStatus[META_SUP_STATE_OPEN],
									  errorType,
									  packetNumber,
									  packetTime);
			}
		}
		pMasterContext->callbackCount[META_SUP_STATE_OPEN]	= 0;
		pMasterContext->syncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
		pMasterContext->asyncStatus[META_SUP_STATE_OPEN]	= META_SUCCESS;
		pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] = XFALSE;
	}
	else
	{
		NDS_OS_Exit_Critical();
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * handlePrepareRecordNotify -- A notification of the prepare state of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime				Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handlePrepareRecordNotify	(META_CONTEXT			masterConHandle,
												 META_STATUS			status,
												 META_ERROR_TYPE		errorType,
												 META_PACKET_NUM		packetNumber,
												 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handlePrepareRecordNotify");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	META_STATUS					statusToNotify;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handlePrepareRecordNotify con=0x%lx, status=%d, pMasterContext->syncStatus=%d, pMasterContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				masterConHandle,
				status,
				pMasterContext->syncStatus[META_SUP_STATE_PREPARE],
				pMasterContext->asyncStatus[META_SUP_STATE_PREPARE],
				pMasterContext->callbackCount[META_SUP_STATE_PREPARE] +1,
				recordCallbackCount[META_SUP_STATE_PREPARE],
				(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)?"XTRUE":"XFALSE");

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pMasterContext->callbackCount[META_SUP_STATE_PREPARE]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pMasterContext->asyncStatus[META_SUP_STATE_PREPARE] == META_SUCCESS)
	   )
	{
		pMasterContext->asyncStatus[META_SUP_STATE_PREPARE]	= status;
		pMasterContext->errorType							= errorType;
		pMasterContext->packetNumber						= packetNumber;
		pMasterContext->packetTime							= packetTime;
	}

	/*
		If syncStatus was succesful, that means all the synchronous notifications
		were successful, so we wait for all the asynchronous callbacks.
		If syncStatus was failure, that means that perhaps not all the tasks got their
		messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

	*/
	if	(	(		(pMasterContext->syncStatus[META_SUP_STATE_PREPARE] == META_SUCCESS)
       			&&	(pMasterContext->callbackCount[META_SUP_STATE_PREPARE] == recordCallbackCount[META_SUP_STATE_PREPARE])
        		&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)
			)
  	    ||  (		(pMasterContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
        		&&	(pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE] == pMasterContext->callbackCount[META_SUP_STATE_PREPARE])
           		&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)
				&&	(pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
       		)
	   )
	{
		NDS_OS_Exit_Critical();

		/*
			If we got here with asyncStatus error and syncStatus succes -
			it means that the synchronous calls of MetaSupPrepareRecord passed,
			but one or more asynchronous failed.  Do kipul by calling
			MetaSupAsyncFreeRecord().
		*/
		if (	(pMasterContext->asyncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
			 &&	(pMasterContext->syncStatus[META_SUP_STATE_PREPARE] == META_SUCCESS)
		   )
		{
			pMasterContext->bDoingKipul = XTRUE;
			metaStatus = MetaSupAsyncFreeRecord(masterConHandle, META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1( "handlePrepareRecordNotify con=0x%lx: failed call to MetaSupAsyncFreeRecord",
					masterConHandle);
				/* what to do here? */
			}
		}
		else if (pMasterContext->recordStateNotify)
		{
			META_PRINT_DEBUG_1( "fnRecordPrepare: con=0x%lx state META_STATE_PREPARE",
						  masterConHandle);
			/*
				Notify with synchronous error if there was, otherwise notify
				with asyncStatus (which is success (since if asyncStatus was
				failure, we would do kipul by calling MetaSupAsyncFreeRecord()
				above and wouldn't get here)
				Use current errorType, packetNumber, and packetTime for both
				cases ???;
			*/
			if (pMasterContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
			{
				statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_PREPARE];
			}
			else
			{
				statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_PREPARE];
			}

			(*(pMasterContext->recordStateNotify)) (masterConHandle,
								  pMasterContext->connectionHandle,
								  META_STATE_PREPARE,
								  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
								  statusToNotify,
								  errorType,
								  packetNumber,
								  packetTime);
			pMasterContext->syncStatus[META_SUP_STATE_PREPARE]	= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_PREPARE]	= META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] = XFALSE;
		}
		pMasterContext->callbackCount[META_SUP_STATE_PREPARE]	= 0;
	}
	else
	{
		NDS_OS_Exit_Critical();
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * handleRunRecordNotify -- A notification of the run state of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime				Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleRunRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleRunRecordNotify");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	META_STATUS					statusToNotify;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleRunRecordNotify con=0x%lx, status=%d, pMasterContext->syncStatus=%d, pMasterContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				masterConHandle,
				status,
				pMasterContext->syncStatus[META_SUP_STATE_RUN],
				pMasterContext->asyncStatus[META_SUP_STATE_RUN],
				pMasterContext->callbackCount[META_SUP_STATE_RUN] +1,
				recordCallbackCount[META_SUP_STATE_RUN],
				(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)?"XTRUE":"XFALSE");

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pMasterContext->callbackCount[META_SUP_STATE_RUN]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pMasterContext->asyncStatus[META_SUP_STATE_RUN] == META_SUCCESS)
	   )
	{
		pMasterContext->asyncStatus[META_SUP_STATE_RUN]	= status;
		pMasterContext->errorType						= errorType;
		pMasterContext->packetNumber					= packetNumber;
		pMasterContext->packetTime						= packetTime;
	}

	/*
		If syncStatus was succesful, that means all the synchronous notifications
		were successful, so we wait for all the asynchronous callbacks.
		If syncStatus was failure, that means that perhaps not all the tasks got their
		messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

	*/
	if	(	(		(pMasterContext->syncStatus[META_SUP_STATE_RUN] == META_SUCCESS)
       			&&	(pMasterContext->callbackCount[META_SUP_STATE_RUN] == recordCallbackCount[META_SUP_STATE_RUN])
        		&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)
			)
  	    ||  (		(pMasterContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
        		&&	(pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN] == pMasterContext->callbackCount[META_SUP_STATE_RUN])
           		&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)
				&&	(pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
       		)
	   )
	{
		NDS_OS_Exit_Critical();

		/*
			If we got here with asyncStatus error and syncStatus succes -
			it means that the synchronous calls of MetaSupRunRecord passed,
			but one or more asynchronous failed.  Do kipul by calling
			MetaSupAsyncStopRecord().
		*/
		if (	(pMasterContext->asyncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
			 &&	(pMasterContext->syncStatus[META_SUP_STATE_RUN] == META_SUCCESS)
		   )
		{
			pMasterContext->bDoingKipul = XTRUE;
			metaStatus = MetaSupAsyncStopRecord(masterConHandle);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1( "handleRunRecordNotify con=0x%lx: failed call to MetaSupAsyncStopRecord",
					masterConHandle);
				/* what to do here? */
			}
		}
		else if (pMasterContext->recordStateNotify)
		{
			META_PRINT_DEBUG_1( "fnRecordRun: con=0x%lx state META_STATE_RUN",
						  masterConHandle);
			/*
				Notify with synchronous error if there was, otherwise notify
				with asyncStatus (which is success (since if asyncStatus was
				failure, we would do kipul by calling MetaSupAsyncRunRecord()
				above and wouldn't get here)
				Use current errorType, packetNumber, and packetTime for both
				cases ???;
			*/
			if (pMasterContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
			{
				statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_RUN];
			}
			else
			{
				statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_RUN];
			}

			(*(pMasterContext->recordStateNotify)) (masterConHandle,
								  pMasterContext->connectionHandle,
								  META_STATE_RUN,
								  META_PREPARE_ACTIVITY_UNDEF,
								  statusToNotify,
								  errorType,
								  packetNumber,
								  packetTime);
			pMasterContext->syncStatus[META_SUP_STATE_RUN]	= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_RUN]	= META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] = XFALSE;
		}
		pMasterContext->callbackCount[META_SUP_STATE_RUN]	= 0;
	}
	else
	{
		NDS_OS_Exit_Critical();
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * handleRunningRecordNotify -- A notification of the running state of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime				Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleRunningRecordNotify	(META_CONTEXT			masterConHandle,
												 META_STATUS			status,
												 META_ERROR_TYPE		errorType,
												 META_PACKET_NUM		packetNumber,
												 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleRunningRecordNotify");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	META_PRINT_DEBUG_2(
				"handleRunningRecordNotify con=0x%lx, status=%d",
				masterConHandle,
				status);

	if (pMasterContext->fnRecordErrorNotify)
	{
		META_PRINT_DEBUG_1( "fnRecordError: con=0x%lx",
					  masterConHandle);

		(*(pMasterContext->fnRecordErrorNotify)) (masterConHandle, errorType, status, packetNumber, packetTime);
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * handleStopRecordNotify -- A notification of the stop state of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime				Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleStopRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleStopRecordNotify");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleStopRecordNotify con=0x%lx, status=%d, pMasterContext->syncStatus=%d, pMasterContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				masterConHandle,
				status,
				pMasterContext->syncStatus[META_SUP_STATE_STOP],
				pMasterContext->asyncStatus[META_SUP_STATE_STOP],
				pMasterContext->callbackCount[META_SUP_STATE_STOP] +1,
				recordCallbackCount[META_SUP_STATE_STOP],
				(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)?"XTRUE":"XFALSE");

	if (pMasterContext->bDoingKipul == XTRUE)
	{
		META_PRINT_DEBUG_4(
					"handleStopRecordNotify bDoingKipul=%s, numKipulCallbacksToWaitForOnError=%d "
					"bDoneWithAsyncKipulIfNeeded=%s bSyncNotificationsDone[META_SUP_STATE_RUN]=%s",
					(pMasterContext->bDoingKipul == XTRUE)?"XTRUE":"XFALSE",
					pMasterContext->numKipulCallbacksToWaitForOnError,
					(pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)?"XTRUE":"XFALSE",
					(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)?"XTRUE":"XFALSE");
	}

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pMasterContext->callbackCount[META_SUP_STATE_STOP]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pMasterContext->asyncStatus[META_SUP_STATE_STOP] == META_SUCCESS)
	   )
	{
		pMasterContext->asyncStatus[META_SUP_STATE_STOP]	= status;
		pMasterContext->errorType							= errorType;
		pMasterContext->packetNumber						= packetNumber;
		pMasterContext->packetTime							= packetTime;
	}

	/*
		If bDoingKipul == XTRUE that means that we got here as a result of
		Kipul due to error from run.
	*/

	if (pMasterContext->bDoingKipul == XTRUE)
	{
		/*
			In a case of kipul, we can get here by one of two ways:
			a) If kipul was initiated from within handleRunRecordNotify by a call to MetaSupAsyncStopRecord
			b) If kipul was initiated from within MetaSupRunRecord

			In case (a) above, numKipulCallbacksToWaitForOnError will have a zero value, so the "if"
			below will not be true, but the "else if" will be true if we have finished the kipul.
			In case (b) above, numKipulCallbacksToWaitForOnError will have a non-zero value, so
			the "if" below will be true if we have finished the kipul.
		*/
		if (pMasterContext->callbackCount[META_SUP_STATE_STOP] == pMasterContext->numKipulCallbacksToWaitForOnError)
		{
			pMasterContext->bDoneWithAsyncKipulIfNeeded = XTRUE;
			if (pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)
			{
				NDS_OS_Exit_Critical();

				pMasterContext->callbackCount[META_SUP_STATE_STOP]	= 0;

				if (pMasterContext->recordStateNotify)
				{
					META_PRINT_DEBUG_1( "fnRecordStop: con=0x%lx state META_STATE_RUN",
								  masterConHandle);

					/*
						If we got here, it means there was sync error of run and kipul was done
						from within MetaSupRunRecord.
						Notify with synchronous error of run (use current errorType, packetNumber,
						and packetTime ???)
					*/
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_RUN,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pMasterContext->syncStatus[META_SUP_STATE_RUN],
										  errorType,
										  packetNumber,
										  packetTime);
				}
				pMasterContext->bDoingKipul = XFALSE;
				pMasterContext->callbackCount[META_SUP_STATE_STOP]	= 0;
				pMasterContext->callbackCount[META_SUP_STATE_RUN]	= 0;
				pMasterContext->syncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] = XFALSE;
				pMasterContext->syncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
			} /* pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE */
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else if (	(pMasterContext->callbackCount[META_SUP_STATE_STOP] == recordCallbackCount[META_SUP_STATE_STOP])
				&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)
				)
		{
			NDS_OS_Exit_Critical();

			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1( "fnRecordStop: con=0x%lx state META_STATE_RUN",
							  masterConHandle);
				/*
					If we got here, it means there was async error of run and kipul was done
					from handleRunRecordNotify by calling MetaSupAsyncStopRecord.
					Notify with asynchronous error of run (using errorType, packetNumber,
						and packetTime from masterContext)
				*/
				(*(pMasterContext->recordStateNotify)) (masterConHandle,
									  pMasterContext->connectionHandle,
									  META_STATE_RUN,
									  META_PREPARE_ACTIVITY_UNDEF,
									  pMasterContext->asyncStatus[META_SUP_STATE_RUN],
									  pMasterContext->errorType,
									  pMasterContext->packetNumber,
									  pMasterContext->packetTime);
			}
			pMasterContext->bDoingKipul = XFALSE;
			pMasterContext->callbackCount[META_SUP_STATE_STOP]	= 0;
			pMasterContext->callbackCount[META_SUP_STATE_RUN]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] = XFALSE;
			pMasterContext->syncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP] = XFALSE;
		} /* pMasterContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE */
		else
		{
			NDS_OS_Exit_Critical();
		}
	} /* pMasterContext->bDoingKipul == XTRUE */
	else  /*pMasterContext->bDoingKipul == FALSE - we are in STOP*/
	{
		/*
			If syncStatus was succesful, that means all the synchronous notifications
			were successful, so we wait for all the asynchronous callbacks.
			If syncStatus was failure, that means that perhaps not all the tasks got their
			messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

		*/
		if	(	(		(pMasterContext->syncStatus[META_SUP_STATE_STOP] == META_SUCCESS)
       				&&	(pMasterContext->callbackCount[META_SUP_STATE_STOP] == recordCallbackCount[META_SUP_STATE_STOP])
        			&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)
				)
  			||  (		(pMasterContext->syncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
        			&&	(pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP] == pMasterContext->callbackCount[META_SUP_STATE_STOP])
           			&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)
       			)
		   )
		{
			NDS_OS_Exit_Critical();
			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1( "fnRecordStop: con=0x%lx state META_STATE_STOP",
							  masterConHandle);

				/*
					Notify with synchronous error if there was
					(using current errorType, packetNumber, and packetTime) ???;
					otherwise notify with async status using errorType,
					packetNumber, and packetTime of masterContext (which is of the
					first async error)
				*/
				if (pMasterContext->syncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_STOP,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pMasterContext->syncStatus[META_SUP_STATE_STOP],
										  errorType,
										  packetNumber,
										  packetTime);
				}
				else if (pMasterContext->asyncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_STOP,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pMasterContext->asyncStatus[META_SUP_STATE_STOP],
										  pMasterContext->errorType,
										  pMasterContext->packetNumber,
										  pMasterContext->packetTime);
				}
				else
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_STOP,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pMasterContext->asyncStatus[META_SUP_STATE_STOP],
										  errorType,
										  packetNumber,
										  packetTime);
				}
			}
			pMasterContext->callbackCount[META_SUP_STATE_STOP]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_STOP]		= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_STOP]	= META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_STOP] = XFALSE;
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * handleFreeRecordNotify -- A notification of the free state of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime				Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleFreeRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleFreeRecordNotify");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleFreeRecordNotify con=0x%lx, status=%d, pMasterContext->syncStatus=%d, pMasterContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				masterConHandle,
				status,
				pMasterContext->syncStatus[META_SUP_STATE_FREE],
				pMasterContext->asyncStatus[META_SUP_STATE_FREE],
				pMasterContext->callbackCount[META_SUP_STATE_FREE] +1,
				recordCallbackCount[META_SUP_STATE_FREE],
				(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)?"XTRUE":"XFALSE");

	if (pMasterContext->bDoingKipul == XTRUE)
	{
		META_PRINT_DEBUG_4(
					"handleFreeRecordNotify bDoingKipul=%s, numKipulCallbacksToWaitForOnError=%d "
					"bDoneWithAsyncKipulIfNeeded=%s bSyncNotificationsDone[META_SUP_STATE_PREPARE]=%s",
					(pMasterContext->bDoingKipul == XTRUE)?"XTRUE":"XFALSE",
					pMasterContext->numKipulCallbacksToWaitForOnError,
					(pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)?"XTRUE":"XFALSE",
					(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)?"XTRUE":"XFALSE");
	}

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pMasterContext->callbackCount[META_SUP_STATE_FREE]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pMasterContext->asyncStatus[META_SUP_STATE_FREE] == META_SUCCESS)
	   )
	{
		pMasterContext->asyncStatus[META_SUP_STATE_FREE]	= status;
		pMasterContext->errorType							= errorType;
		pMasterContext->packetNumber						= packetNumber;
		pMasterContext->packetTime							= packetTime;
	}

	/*
		If bDoingKipul == XTRUE that means that we got here as a result of
		Kipul due to error from prepare.
	*/

	if (pMasterContext->bDoingKipul == XTRUE)
	{
		/*
			In a case of kipul, we can get here by one of two ways:
			a) If kipul was initiated from within handlePrepareRecordNotify by a call to MetaSupAsyncFreeRecord
			b) If kipul was initiated from within MetaSupPrepareRecord

			In case (a) above, numKipulCallbacksToWaitForOnError will have a zero value, so the "if"
			below will not be true, but the "else if" will be true if we have finished the kipul.
			In case (b) above, numKipulCallbacksToWaitForOnError will have a non-zero value, so
			the "if" below will be true if we have finished the kipul.
		*/
		if (pMasterContext->callbackCount[META_SUP_STATE_FREE] == pMasterContext->numKipulCallbacksToWaitForOnError)
		{
			pMasterContext->bDoneWithAsyncKipulIfNeeded = XTRUE;
			if (pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)
			{
				NDS_OS_Exit_Critical();

				pMasterContext->callbackCount[META_SUP_STATE_FREE]	= 0;

				if (pMasterContext->recordStateNotify)
				{
					META_PRINT_DEBUG_1( "fnRecordFree: con=0x%lx state META_STATE_PREPARE",
								  masterConHandle);
					/*
						If we got here, it means there was sync error of prepare and kipul was done
						from within MetaSupPrepareRecord.
						Notify with synchronous error of prepare (use current errorType, packetNumber,
						and packetTime ???)
					*/

					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_PREPARE,
										  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
										  pMasterContext->syncStatus[META_SUP_STATE_PREPARE],
										  errorType,
										  packetNumber,
										  packetTime);
				}
				pMasterContext->bDoingKipul = XFALSE;
				pMasterContext->callbackCount[META_SUP_STATE_FREE]		= 0;
				pMasterContext->callbackCount[META_SUP_STATE_PREPARE]	= 0;
				pMasterContext->syncStatus[META_SUP_STATE_PREPARE]		= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_PREPARE]		= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] = XFALSE;
				pMasterContext->syncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] = XFALSE;
			} /* pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE */
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else if (	(pMasterContext->callbackCount[META_SUP_STATE_FREE] == recordCallbackCount[META_SUP_STATE_FREE])
				 &&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)
				)
		{
			NDS_OS_Exit_Critical();

			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1( "fnRecordFree: con=0x%lx state META_STATE_PREPARE",
							  masterConHandle);
				/*
					If we got here, it means there was async error of prepare and kipul was done
					from handlePrepareRecordNotify by calling MetaSupAsyncFreeRecord.   .
					Notify with asynchronous error of prepare (using errorType, packetNumber,
						and packetTime from masterContext)
				*/
				(*(pMasterContext->recordStateNotify)) (masterConHandle,
									  pMasterContext->connectionHandle,
									  META_STATE_PREPARE,
									  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
									  pMasterContext->asyncStatus[META_SUP_STATE_PREPARE],
									  pMasterContext->errorType,
									  pMasterContext->packetNumber,
									  pMasterContext->packetTime);
			}
			pMasterContext->bDoingKipul								= XFALSE;
			pMasterContext->callbackCount[META_SUP_STATE_FREE]		= 0;
			pMasterContext->callbackCount[META_SUP_STATE_PREPARE]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_PREPARE]		= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_PREPARE]		= META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] = XFALSE;
			pMasterContext->syncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] = XFALSE;
		} /* pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE */
		else
		{
			NDS_OS_Exit_Critical();
		}
	} /* pMasterContext->bDoingKipul == XTRUE */
	else  /*pMasterContext->bDoingKipul == FALSE - we are in FREE*/
	{
		/*
			If syncStatus was succesful, that means all the synchronous notifications
			were successful, so we wait for all the asynchronous callbacks.
			If syncStatus was failure, that means that perhaps not all the tasks got their
			messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

		*/
		if	(	(		(pMasterContext->syncStatus[META_SUP_STATE_FREE] == META_SUCCESS)
       				&&	(pMasterContext->callbackCount[META_SUP_STATE_FREE] == recordCallbackCount[META_SUP_STATE_FREE])
        			&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)
				)
  			||  (		(pMasterContext->syncStatus[META_SUP_STATE_FREE] != META_SUCCESS)
        			&&	(pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE] == pMasterContext->callbackCount[META_SUP_STATE_FREE])
           			&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)
       			)
		   )
		{
			NDS_OS_Exit_Critical();
			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1( "fnRecordFree: con=0x%lx state META_STATE_FREE",
							  masterConHandle);

				/*
					Notify with synchronous error if there was
					(using current errorType, packetNumber, and packetTime) ???;
					otherwise notify with async status using errorType,
					packetNumber, and packetTime of masterContext (which is of the
					first async error)
				*/
				if (pMasterContext->syncStatus[META_SUP_STATE_FREE] != META_SUCCESS)
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_FREE,
										  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
										  pMasterContext->syncStatus[META_SUP_STATE_FREE],
										  errorType,
										  packetNumber,
										  packetTime);
				}
				else if (pMasterContext->asyncStatus[META_SUP_STATE_FREE] != META_SUCCESS)
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_FREE,
										  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
										  pMasterContext->asyncStatus[META_SUP_STATE_FREE],
										  pMasterContext->errorType,
										  pMasterContext->packetNumber,
										  pMasterContext->packetTime);
				}
				else
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_FREE,
										  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
										  pMasterContext->asyncStatus[META_SUP_STATE_FREE],
										  errorType,
										  packetNumber,
										  packetTime);
				}
			}
			pMasterContext->callbackCount[META_SUP_STATE_FREE]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_FREE]	= META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] = XFALSE;
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * handleCloseRecordNotify -- A notification of the close state of the recording
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		masterConHandle		Handle of the Record Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *		packetNumber		Relevant only if the status is not success, the
 *							packet number at which the error occured
 *		packetTime				Relevant only if the status is not success, the
 *							time at which the error occured
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleCloseRecordNotify	(META_CONTEXT			masterConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType,
											 META_PACKET_NUM		packetNumber,
											 META_TIME				packetTime)
{
	META_DEBUG_DEFINE_FUNC("handleCloseRecordNotify");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;

	XCONNECTION                 masterConXcon;
	META_STATUS                 masterConSyncStatus;
	META_STATUS                 masterConAsyncStatus;
	META_ERROR_TYPE             masterConErrorType;
	META_PACKET_NUM             masterConPktNum;
	META_TIME                   masterConTime;
	MASTER_CONTEXT_INFO			masterConInfo;


	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1("MetaUtlGetMasterContextInfo failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleCloseRecordNotify con=0x%lx, status=%d, pMasterContext->syncStatus=%d, pMasterContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				masterConHandle,
				status,
				pMasterContext->syncStatus[META_SUP_STATE_CLOSE],
				pMasterContext->asyncStatus[META_SUP_STATE_CLOSE],
				pMasterContext->callbackCount[META_SUP_STATE_CLOSE] +1,
				recordCallbackCount[META_SUP_STATE_CLOSE],
				(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] == XTRUE)?"XTRUE":"XFALSE");

	if (pMasterContext->bDoingKipul == XTRUE)
	{
		META_PRINT_DEBUG_4(
					"handleCloseRecordNotify bDoingKipul=%s, numKipulCallbacksToWaitForOnError=%d "
					"bDoneWithAsyncKipulIfNeeded=%s bSyncNotificationsDone[META_SUP_STATE_OPEN]=%s",
					(pMasterContext->bDoingKipul == XTRUE)?"XTRUE":"XFALSE",
					pMasterContext->numKipulCallbacksToWaitForOnError,
					(pMasterContext->bDoneWithAsyncKipulIfNeeded == XTRUE)?"XTRUE":"XFALSE",
					(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)?"XTRUE":"XFALSE");
	}

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pMasterContext->callbackCount[META_SUP_STATE_CLOSE]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pMasterContext->asyncStatus[META_SUP_STATE_CLOSE] == META_SUCCESS)
	   )
	{
		pMasterContext->asyncStatus[META_SUP_STATE_CLOSE]	= status;
		pMasterContext->errorType							= errorType;
		pMasterContext->packetNumber						= packetNumber;
		pMasterContext->packetTime							= packetTime;
	}


	/*
		If bDoingKipul == XTRUE that means that we got here as a result of
		Kipul due to error from open.
	*/

	if (pMasterContext->bDoingKipul == XTRUE)
	{
		/*
			In a case of kipul, we get here only if kipul was initiated from within MetaSupOpenRecord
		*/
		if (pMasterContext->callbackCount[META_SUP_STATE_CLOSE] == pMasterContext->numKipulCallbacksToWaitForOnError)
		{
			pMasterContext->bDoneWithAsyncKipulIfNeeded = XTRUE;
			if (pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)
			{
				NDS_OS_Exit_Critical();

				/* save all the master context information before calling to detach.
				   we need it to call the prp callback.
				*/
				masterConXcon				= pMasterContext->connectionHandle;
				masterConSyncStatus			= pMasterContext->syncStatus[META_SUP_STATE_CLOSE];

				/* Since this is the last callback we waited, we can now call detach. */
				META_PRINT_DEBUG_1( "handleCloseRecordNotify: call MetaRecordDetach(con=0x%lx ) ",
								  masterConHandle);

				/*
					Although For GC (and PDL), there are no asynchronous callbacks (since the rasp is the only
					async callback that we have, and it is not called for GC(and PDL)), for BDL the rasp is
					used.  Thus we need to pass the actionType to MetaRecordDetach and not a hard-coded action
					type of RECORD.
				*/
				if ((metaStatus = MetaRecordDetach(masterConHandle, masterConInfo.actionType)) != META_SUCCESS)
				{
					META_PRINT_ERROR_1("MetaRecordDetach failed on con=0x%lx", masterConHandle);
					/*	Do not return here as meta_prp has not yet been notified (and won't return without this notification)
						thus returning will cause the box to hang
					*/
				}

				if (pMasterContext->recordStateNotify)
				{
					META_PRINT_DEBUG_1( "fnRecordClose: con=0x%lx state META_STATE_OPEN",
								  masterConHandle);
					/*
						If we got here, it means there was sync error of open and kipul was done
						from within MetaSupOpenRecord.
						Notify with synchronous error of open (use current errorType, packetNumber,
						and packetTime ???)
					*/
					if (metaStatus != META_SUCCESS)
					{
						(*(pMasterContext->recordStateNotify)) (masterConHandle,
												masterConXcon,
												META_STATE_OPEN,
												META_PREPARE_ACTIVITY_UNDEF,
												metaStatus,
												errorType,
												packetNumber,
												packetTime);
					}
					else
					{
						(*(pMasterContext->recordStateNotify)) (masterConHandle,
												masterConXcon,
												META_STATE_OPEN,
												META_PREPARE_ACTIVITY_UNDEF,
												masterConSyncStatus,
												errorType,
												packetNumber,
												packetTime);
					}
				}
				pMasterContext->bDoingKipul = XFALSE;
				pMasterContext->callbackCount[META_SUP_STATE_OPEN]	= 0;
				pMasterContext->callbackCount[META_SUP_STATE_CLOSE]	= 0;
				pMasterContext->syncStatus[META_SUP_STATE_OPEN] = META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_OPEN] = META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] = XFALSE;
				pMasterContext->syncStatus[META_SUP_STATE_CLOSE] = META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_CLOSE] = META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] = XFALSE;
				pMasterContext->shouldCallNotifyFunc = XFALSE;
			} /* pMasterContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE */
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
	} /* if (pMasterContext->bDoingKipul == XTRUE) */
	else  /* (pMasterContext->bDoingKipul == XFALSE)*/
	{
		/*
			If syncStatus was successful, that means all the synchronous notifications
			were successful, so we wait for all the asynchronous callbacks.
			If syncStatus was failure, that means that perhaps not all the tasks got their
			messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

		*/
		if	(	(		(pMasterContext->syncStatus[META_SUP_STATE_CLOSE] == META_SUCCESS)
       				&&	(pMasterContext->callbackCount[META_SUP_STATE_CLOSE] == recordCallbackCount[META_SUP_STATE_CLOSE])
        			&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] == XTRUE)
				)
  			||  (		(pMasterContext->syncStatus[META_SUP_STATE_CLOSE] != META_SUCCESS)
        			&&	(pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE] == pMasterContext->callbackCount[META_SUP_STATE_CLOSE])
           			&&	(pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] == XTRUE)
       			)
		   )
		{
			NDS_OS_Exit_Critical();

			/* save all the master context information before calling to detach.
			   we need it to call the prp callback.
			*/
			masterConXcon				= pMasterContext->connectionHandle;
			masterConSyncStatus			= pMasterContext->syncStatus[META_SUP_STATE_CLOSE];
			masterConAsyncStatus		= pMasterContext->asyncStatus[META_SUP_STATE_CLOSE];
			masterConErrorType			= pMasterContext->errorType;
			masterConPktNum				= pMasterContext->packetNumber;
			masterConTime				= pMasterContext->packetTime;

			/* Since this is the last callback we waited, we can now call detach. */
			META_PRINT_DEBUG_1( "handleCloseRecordNotify: call MetaRecordDetach(con=0x%lx ) ",
							  masterConHandle);

			/*
				Although For GC (and PDL), there are no asynchronous callbacks (since the rasp is the only
				async callback that we have, and it is not called for GC(and PDL)), for BDL the rasp is
				used.  Thus we need to pass the actionType to MetaRecordDetach and not a hard-coded action
				type of RECORD.
			*/
			if ((metaStatus = MetaRecordDetach(masterConHandle, masterConInfo.actionType)) != META_SUCCESS)
			{
				META_PRINT_ERROR_1("MetaRecordDetach failed on con=0x%lx", masterConHandle);
				/*	Do not return here as meta_prp has not yet been notified (and won't return without this notification)
					thus returning will cause the box to hang
				*/
			}

			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1( "fnRecordClose: con=0x%lx state META_STATE_CLOSE",
							  masterConHandle);
				/*
					Notify with synchronous error if there was
					(using current errorType, packetNumber, and packetTime) ???;
					otherwise notify with async status using errorType,
					packetNumber, and packetTime of masterContext (which is of the
					first async error)
				*/
				if (metaStatus != META_SUCCESS)
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
											masterConXcon,
											META_STATE_CLOSE,
											META_PREPARE_ACTIVITY_UNDEF,
											metaStatus,
											errorType,
											packetNumber,
											packetTime);
				}
				else if (pMasterContext->syncStatus[META_SUP_STATE_CLOSE] != META_SUCCESS)
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
											masterConXcon,
											META_STATE_CLOSE,
											META_PREPARE_ACTIVITY_UNDEF,
											masterConSyncStatus,
											errorType,
											packetNumber,
											packetTime);
				}
				else if (pMasterContext->asyncStatus[META_SUP_STATE_CLOSE] != META_SUCCESS)
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
											masterConXcon,
											META_STATE_CLOSE,
											META_PREPARE_ACTIVITY_UNDEF,
											masterConAsyncStatus,
											masterConErrorType,
											masterConPktNum,
											masterConTime);
				}
				else
				{
					(*(pMasterContext->recordStateNotify)) (masterConHandle,
											masterConXcon,
											META_STATE_CLOSE,
											META_PREPARE_ACTIVITY_UNDEF,
											masterConAsyncStatus,
											errorType,
											packetNumber,
											packetTime);
				}
			}
			pMasterContext->callbackCount[META_SUP_STATE_CLOSE]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_CLOSE]	= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_CLOSE]	= META_SUCCESS;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] = XFALSE;
			pMasterContext->shouldCallNotifyFunc = XFALSE;
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
	} /* (pMasterContext->bDoingKipul == XFALSE) */

	return(metaStatus);
}
#endif

#if 0
/* never  used */
/******************************************************************************
 *
 * handleOpenPlayNotify -- A notification of the open state of the playback
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the playback Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleOpenPlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("handleOpenPlayNotify");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleOpenPlayNotify con=0x%lx, status=%d, pPlayContext->syncStatus=%d, pPlayContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				playConHandle,
				status,
				pPlayContext->syncStatus[META_SUP_STATE_OPEN],
				pPlayContext->asyncStatus[META_SUP_STATE_OPEN],
				pPlayContext->callbackCount[META_SUP_STATE_OPEN] +1,
				playCallbackCount[META_SUP_STATE_OPEN],
				(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)?"XTRUE":"XFALSE");

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pPlayContext->callbackCount[META_SUP_STATE_OPEN]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pPlayContext->asyncStatus[META_SUP_STATE_OPEN] == META_SUCCESS)
	   )
	{
		pPlayContext->asyncStatus[META_SUP_STATE_OPEN]	= status;
		pPlayContext->errorType		= errorType;
	}

	/*
		If syncStatus was succesful, that means all the synchronous notifications
		were successful, so we wait for all the asynchronous callbacks.
		If syncStatus was failure, that means that perhaps not all the tasks got their
		messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

	*/
	if	(	(		(pPlayContext->syncStatus[META_SUP_STATE_OPEN] == META_SUCCESS)
       			&&	(pPlayContext->callbackCount[META_SUP_STATE_OPEN] == playCallbackCount[META_SUP_STATE_OPEN])
        		&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)
			)
  	    ||  (		(pPlayContext->syncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
        		&&	(pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_OPEN] == pPlayContext->callbackCount[META_SUP_STATE_OPEN])
           		&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)
				&&	(pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
       		)
	   )
	{
		NDS_OS_Exit_Critical();
		if (pPlayContext->playStateNotify)
		{
			META_PRINT_DEBUG_1( "fnPlayOpen: con=0x%lx state META_STATE_OPEN",
						  playConHandle);

			/*
				Notify with synchronous error if there was
				(using current errorType ???;
				otherwise notify with async status using errorType
				of playContext (which is of the
				first async error)
			*/
			if (pPlayContext->syncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
			{
				(*(pPlayContext->playStateNotify)) (playConHandle,
									pPlayContext->connectionHandle,
									META_STATE_OPEN,
									META_PREPARE_ACTIVITY_UNDEF,
									pPlayContext->syncStatus[META_SUP_STATE_OPEN],
									errorType,
									pPlayContext->currentPacket,
									pPlayContext->currentTime);
			}
			else if (pPlayContext->asyncStatus[META_SUP_STATE_OPEN] != META_SUCCESS)
			{
				(*(pPlayContext->playStateNotify)) (playConHandle,
									pPlayContext->connectionHandle,
									META_STATE_OPEN,
									META_PREPARE_ACTIVITY_UNDEF,
									pPlayContext->asyncStatus[META_SUP_STATE_OPEN],
									pPlayContext->errorType,
									pPlayContext->currentPacket,
									pPlayContext->currentTime);
			}
			else
			{
				(*(pPlayContext->playStateNotify)) (playConHandle,
									pPlayContext->connectionHandle,
									META_STATE_OPEN,
									META_PREPARE_ACTIVITY_UNDEF,
									pPlayContext->asyncStatus[META_SUP_STATE_OPEN],
									errorType,
									pPlayContext->currentPacket,
									pPlayContext->currentTime);
			}
		}
		pPlayContext->callbackCount[META_SUP_STATE_OPEN]	= 0;
		pPlayContext->syncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
		pPlayContext->asyncStatus[META_SUP_STATE_OPEN]		= META_SUCCESS;
		pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]		= XFALSE;
	}
	else
	{
		NDS_OS_Exit_Critical();
	}

	return(metaStatus);
}
#endif

#if 0
/* never  used */
/******************************************************************************
 *
 * handlePreparePlayNotify -- A notification of the prepare state of the playback
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the playback Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handlePreparePlayNotify	(META_CONTEXT			playConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("handlePreparePlayNotify");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_STATUS					statusToNotify;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handlePreparePlayNotify con=0x%lx, status=%d, pPlayContext->syncStatus=%d, pPlayContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				playConHandle,
				status,
				pPlayContext->syncStatus[META_SUP_STATE_PREPARE],
				pPlayContext->asyncStatus[META_SUP_STATE_PREPARE],
				pPlayContext->callbackCount[META_SUP_STATE_PREPARE] +1,
				playCallbackCount[META_SUP_STATE_PREPARE],
				(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)?"XTRUE":"XFALSE");

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pPlayContext->callbackCount[META_SUP_STATE_PREPARE]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pPlayContext->asyncStatus[META_SUP_STATE_PREPARE] == META_SUCCESS)
	   )
	{
		pPlayContext->asyncStatus[META_SUP_STATE_PREPARE]	= status;
		pPlayContext->errorType								= errorType;
	}

	/*
		If syncStatus was succesful, that means all the synchronous notifications
		were successful, so we wait for all the asynchronous callbacks.
		If syncStatus was failure, that means that perhaps not all the tasks got their
		messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

	*/
	if	(	(		(pPlayContext->syncStatus[META_SUP_STATE_PREPARE] == META_SUCCESS)
       			&&	(pPlayContext->callbackCount[META_SUP_STATE_PREPARE] == playCallbackCount[META_SUP_STATE_PREPARE])
        		&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)
			)
  	    ||  (		(pPlayContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
        		&&	(pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_PREPARE] == pPlayContext->callbackCount[META_SUP_STATE_PREPARE])
           		&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)
				&&	(pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
       		)
	   )
	{
		NDS_OS_Exit_Critical();
		/*
			If we got here with asyncStatus error and syncStatus succes -
			it means that the synchronous calls of MetaSupPreparePlayback passed,
			but one or more asynchronous failed.  Do kipul by calling
			MetaSupAsyncFreePlayback().
		*/
		if (	(pPlayContext->asyncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
			 &&	(pPlayContext->syncStatus[META_SUP_STATE_PREPARE] == META_SUCCESS)
		   )
		{
			pPlayContext->bDoingKipul = XTRUE;
			metaStatus = MetaSupAsyncFreePlayback(playConHandle);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1( "handlePreparePlayNotify con=0x%lx: failed call to MetaSupAsyncFreePlayback",
					playConHandle);
				/* what to do here? */
			}
		}
		else if (pPlayContext->playStateNotify)
		{
			META_PRINT_DEBUG_1( "fnPlayPrepare: con=0x%lx state META_STATE_PREPARE",
						  playConHandle);
			/*
				Notify with synchronous error if there was, otherwise notify
				with asyncStatus (which is success (since if asyncStatus was
				failure, we would do kipul by calling MetaSupAsyncFreePlayback()
				above and wouldn't get here)
				Use current errorType for both
				cases ???;
			*/
			if (pPlayContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
			{
				statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_PREPARE];
			}
			else
			{
				statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_PREPARE];
			}

			(*(pPlayContext->playStateNotify)) (playConHandle,
									pPlayContext->connectionHandle,
									META_STATE_PREPARE,
									META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
									statusToNotify,
									errorType,
									pPlayContext->currentPacket,
									pPlayContext->currentTime);
			pPlayContext->syncStatus[META_SUP_STATE_PREPARE]	= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_PREPARE]	= META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]		= XFALSE;
		}
		pPlayContext->callbackCount[META_SUP_STATE_PREPARE]	= 0;
	}
	else
	{
		NDS_OS_Exit_Critical();
	}

	return(metaStatus);
}
#endif

#if 0
/* never  used */
/******************************************************************************
 *
 * handleRunPlayNotify -- A notification of the run state of the playback
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the playback Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleRunPlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("handleRunPlayNotify");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	META_STATUS					statusToNotify;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleRunPlayNotify con=0x%lx, status=%d, pPlayContext->syncStatus=%d, pPlayContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				playConHandle,
				status,
				pPlayContext->syncStatus[META_SUP_STATE_RUN],
				pPlayContext->asyncStatus[META_SUP_STATE_RUN],
				pPlayContext->callbackCount[META_SUP_STATE_RUN] +1,
				playCallbackCount[META_SUP_STATE_RUN],
				(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)?"XTRUE":"XFALSE");

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pPlayContext->callbackCount[META_SUP_STATE_RUN]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pPlayContext->asyncStatus[META_SUP_STATE_RUN] == META_SUCCESS)
	   )
	{
		pPlayContext->asyncStatus[META_SUP_STATE_RUN]	= status;
		pPlayContext->errorType		= errorType;
	}

	/*
		If syncStatus was succesful, that means all the synchronous notifications
		were successful, so we wait for all the asynchronous callbacks.
		If syncStatus was failure, that means that perhaps not all the tasks got their
		messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

	*/
	if	(	(		(pPlayContext->syncStatus[META_SUP_STATE_RUN] == META_SUCCESS)
       			&&	(pPlayContext->callbackCount[META_SUP_STATE_RUN] == playCallbackCount[META_SUP_STATE_RUN])
        		&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)
			)
  	    ||  (		(pPlayContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
        		&&	(pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_RUN] == pPlayContext->callbackCount[META_SUP_STATE_RUN])
           		&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)
				&&	(pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)
       		)
	   )
	{
		NDS_OS_Exit_Critical();
		/*
			If we got here with asyncStatus error and syncStatus succes -
			it means that the synchronous calls of MetaSupRunPlayback passed,
			but one or more asynchronous failed.  Do kipul by calling
			MetaSupAsyncStopPlayback().
		*/
		if (	(pPlayContext->asyncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
			 &&	(pPlayContext->syncStatus[META_SUP_STATE_RUN] == META_SUCCESS)
		   )
		{
			pPlayContext->bDoingKipul = XTRUE;
			metaStatus = MetaSupAsyncStopPlayback(playConHandle);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1( "handleRunPlayNotify con=0x%lx: failed call to MetaSupAsyncStopPlayback",
					playConHandle);
				/* what to do here? */
			}
		}
		else if (pPlayContext->playStateNotify)
		{
			META_PRINT_DEBUG_1( "fnPlayRun: con=0x%lx state META_STATE_RUN",
						  playConHandle);
			/*
				Notify with synchronous error if there was, otherwise notify
				with asyncStatus (which is success (since if asyncStatus was
				failure, we would do kipul by calling MetaSupAsyncStopPlayback()
				above and wouldn't get here)
				Use current errorType for both
				cases ???;
			*/
			if (pPlayContext->syncStatus[META_SUP_STATE_RUN] != META_SUCCESS)
			{
				statusToNotify = pPlayContext->syncStatus[META_SUP_STATE_RUN];
			}
			else
			{
				statusToNotify = pPlayContext->asyncStatus[META_SUP_STATE_RUN];
			}

			(*(pPlayContext->playStateNotify)) (playConHandle,
									pPlayContext->connectionHandle,
									META_STATE_RUN,
									META_PREPARE_ACTIVITY_UNDEF,
									statusToNotify,
									errorType,
									pPlayContext->currentPacket,
									pPlayContext->currentTime);
			pPlayContext->syncStatus[META_SUP_STATE_RUN]	= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_RUN]	= META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN]		= XFALSE;
		}
		pPlayContext->callbackCount[META_SUP_STATE_RUN]	= 0;
	}
	else
	{
		NDS_OS_Exit_Critical();
	}

	return(metaStatus);
}
#endif

#if 0
/* never  used */
/******************************************************************************
 *
 * handleRunningPlayNotify -- A notification of the running state of the playback
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the playback Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleRunningPlayNotify	(META_CONTEXT			playConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("handleRunningPlayNotify");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_2(
				"handleRunningPlayNotify con=0x%lx, status=%d",
				playConHandle,
				status);

	if (pPlayContext->fnPlaybackErrorNotify)
	{
		META_PRINT_DEBUG_1( "fnPlayError: con=0x%lx",
					  playConHandle);

		(*(pPlayContext->fnPlaybackErrorNotify)) (playConHandle,
												  errorType,
												  status,
												  pPlayContext->currentPacket,
												  pPlayContext->currentTime);
	}

	return(metaStatus);
}
#endif

#if 0
/* never  used */
/******************************************************************************
 *
 * handleStopPlayNotify -- A notification of the stop state of the playbck
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the playback Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleStopPlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("handleStopPlayNotify");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleStopPlayNotify con=0x%lx, status=%d, pPlayContext->syncStatus=%d, pPlayContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				playConHandle,
				status,
				pPlayContext->syncStatus[META_SUP_STATE_STOP],
				pPlayContext->asyncStatus[META_SUP_STATE_STOP],
				pPlayContext->callbackCount[META_SUP_STATE_STOP] +1,
				playCallbackCount[META_SUP_STATE_STOP],
				(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)?"XTRUE":"XFALSE");

	if (pPlayContext->bDoingKipul == XTRUE)
	{
		META_PRINT_DEBUG_4(
					"handleStopPlayNotify bDoingKipul=%s, numKipulCallbacksToWaitForOnError=%d "
					"bDoneWithAsyncKipulIfNeeded=%s bSyncNotificationsDone[META_SUP_STATE_RUN]=%s",
					(pPlayContext->bDoingKipul == XTRUE)?"XTRUE":"XFALSE",
					pPlayContext->numKipulCallbacksToWaitForOnError,
					(pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)?"XTRUE":"XFALSE",
					(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)?"XTRUE":"XFALSE");
	}

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pPlayContext->callbackCount[META_SUP_STATE_STOP]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pPlayContext->asyncStatus[META_SUP_STATE_STOP] == META_SUCCESS)
	   )
	{
		pPlayContext->asyncStatus[META_SUP_STATE_STOP]	= status;
		pPlayContext->errorType		= errorType;
	}


	/*
		If bDoingKipul == XTRUE that means that we got here as a result of
		Kipul due to error from run.
	*/

	if (pPlayContext->bDoingKipul == XTRUE)
	{
		/*
			In a case of kipul, we can get here by one of two ways:
			a) If kipul was initiated from within handleRunPlayNotify by a call to MetaSupAsyncStopPlayback
			b) If kipul was initiated from within MetaSupRunPlayback

			In case (a) above, numKipulCallbacksToWaitForOnError will have a zero value, so the "if"
			below will not be true, but the "else if" will be true if we have finished the kipul.
			In case (b) above, numKipulCallbacksToWaitForOnError will have a non-zero value, so
			the "if" below will be true if we have finished the kipul.
		*/
		if (pPlayContext->callbackCount[META_SUP_STATE_STOP] == pPlayContext->numKipulCallbacksToWaitForOnError)
		{
			pPlayContext->bDoneWithAsyncKipulIfNeeded = XTRUE;
			if (pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE)
			{
				NDS_OS_Exit_Critical();

				pPlayContext->callbackCount[META_SUP_STATE_STOP]	= 0;

				if (pPlayContext->playStateNotify)
				{
					META_PRINT_DEBUG_1( "fnPlayStop: con=0x%lx state META_STATE_RUN",
								  playConHandle);
					/*
						If we got here, it means there was sync error of run and kipul was done
						from within MetaSupRunPlayback.
						Notify with synchronous error of run (use current errorType)
					*/
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_RUN,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pPlayContext->syncStatus[META_SUP_STATE_RUN],
										  errorType,
										  pPlayContext->currentPacket,
											  pPlayContext->currentTime);
				}
				pPlayContext->callbackCount[META_SUP_STATE_RUN]	= 0;
				pPlayContext->callbackCount[META_SUP_STATE_STOP]	= 0;
				pPlayContext->bDoingKipul = XFALSE;
				pPlayContext->syncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN]		= XFALSE;
				pPlayContext->syncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP]		= XFALSE;
			} /* pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE */
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else if (	(pPlayContext->callbackCount[META_SUP_STATE_STOP] == playCallbackCount[META_SUP_STATE_STOP])
				 &&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)
				)
		{
			NDS_OS_Exit_Critical();

			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1( "fnPlayStop: con=0x%lx state META_STATE_RUN",
							  playConHandle);
				/*
					If we got here, it means there was async error of run and kipul was done
					from handleRunPlayNotify by calling MetaSupAsyncStopPlayback.
					Notify with asynchronous error of run (using errorType, packetNumber,
						and packetTime from playContext)
				*/
				(*(pPlayContext->playStateNotify)) (playConHandle,
									  pPlayContext->connectionHandle,
									  META_STATE_RUN,
									  META_PREPARE_ACTIVITY_UNDEF,
									  pPlayContext->asyncStatus[META_SUP_STATE_RUN],
									  pPlayContext->errorType,
									  pPlayContext->currentPacket,
									  pPlayContext->currentTime);
			}
			pPlayContext->bDoingKipul = XFALSE;
			pPlayContext->callbackCount[META_SUP_STATE_RUN]	= 0;
			pPlayContext->callbackCount[META_SUP_STATE_STOP]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_RUN] = META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN]		= XFALSE;
			pPlayContext->syncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_STOP] = META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP]		= XFALSE;
		} /* pPlayContext->bSyncNotificationsDone[META_SUP_STATE_RUN] == XTRUE */
		else
		{
			NDS_OS_Exit_Critical();
		}
	} /* pPlayContext->bDoingKipul == XTRUE */
	else  /*pPlayContext->bDoingKipul == FALSE - we are in STOP*/
	{
		/*
			If syncStatus was succesful, that means all the synchronous notifications
			were successful, so we wait for all the asynchronous callbacks.
			If syncStatus was failure, that means that perhaps not all the tasks got their
			messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

		*/
		if	(	(		(pPlayContext->syncStatus[META_SUP_STATE_STOP] == META_SUCCESS)
       				&&	(pPlayContext->callbackCount[META_SUP_STATE_STOP] == playCallbackCount[META_SUP_STATE_STOP])
        			&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)
				)
  			||  (		(pPlayContext->syncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
        			&&	(pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_STOP] == pPlayContext->callbackCount[META_SUP_STATE_STOP])
           			&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP] == XTRUE)
       			)
		   )
		{
			NDS_OS_Exit_Critical();
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1( "fnPlayStop: con=0x%lx state META_STATE_STOP",
							  playConHandle);

				/*
					Notify with synchronous error if there was
					(using current errorType) ???;
					otherwise notify with async status using errorType of playContext
					(which is of the first async error)
				*/
				if (pPlayContext->syncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_STOP,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pPlayContext->syncStatus[META_SUP_STATE_STOP],
										  errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
				}
				else if (pPlayContext->asyncStatus[META_SUP_STATE_STOP] != META_SUCCESS)
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_STOP,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pPlayContext->asyncStatus[META_SUP_STATE_STOP],
										  pPlayContext->errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
				}
				else
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_STOP,
										  META_PREPARE_ACTIVITY_UNDEF,
										  pPlayContext->asyncStatus[META_SUP_STATE_STOP],
										  errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
				}
			}
			pPlayContext->callbackCount[META_SUP_STATE_STOP]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_STOP]		= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_STOP]	= META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_STOP]		= XFALSE;
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
	}

	return(metaStatus);
}
#endif

#if 0
/* never  used */
/******************************************************************************
 *
 * handleFreePlayNotify -- A notification of the free state of the playback
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the playback Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleFreePlayNotify	(META_CONTEXT			playConHandle,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("handleFreePlayNotify");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleFreePlayNotify con=0x%lx, status=%d, pPlayContext->syncStatus=%d, pPlayContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				playConHandle,
				status,
				pPlayContext->syncStatus[META_SUP_STATE_FREE],
				pPlayContext->asyncStatus[META_SUP_STATE_FREE],
				pPlayContext->callbackCount[META_SUP_STATE_FREE] +1,
				playCallbackCount[META_SUP_STATE_FREE],
				(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)?"XTRUE":"XFALSE");

	if (pPlayContext->bDoingKipul == XTRUE)
	{
		META_PRINT_DEBUG_4(
					"handleFreePlayNotify bDoingKipul=%s, numKipulCallbacksToWaitForOnError=%d "
					"bDoneWithAsyncKipulIfNeeded=%s bSyncNotificationsDone[META_SUP_STATE_FREE]=%s",
					(pPlayContext->bDoingKipul == XTRUE)?"XTRUE":"XFALSE",
					pPlayContext->numKipulCallbacksToWaitForOnError,
					(pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)?"XTRUE":"XFALSE",
					(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)?"XTRUE":"XFALSE");
	}

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pPlayContext->callbackCount[META_SUP_STATE_FREE]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pPlayContext->asyncStatus[META_SUP_STATE_FREE] == META_SUCCESS)
	   )
	{
		pPlayContext->asyncStatus[META_SUP_STATE_FREE]	= status;
		pPlayContext->errorType							= errorType;
	}


	/*
		If bDoingKipul == XTRUE that means that we got here as a result of
		Kipul due to error from prepare.
	*/

	if (pPlayContext->bDoingKipul == XTRUE)
	{
		/*
			In a case of kipul, we can get here by one of two ways:
			a) If kipul was initiated from within handlePreparePlayNotify by a call to MetaSupAsyncPreparePlayback
			b) If kipul was initiated from within MetaSupPreparePlayback

			In case (a) above, numKipulCallbacksToWaitForOnError will have a zero value, so the "if"
			below will not be true, but the "else if" will be true if we have finished the kipul.
			In case (b) above, numKipulCallbacksToWaitForOnError will have a non-zero value, so
			the "if" below will be true if we have finished the kipul.
		*/
		if (pPlayContext->callbackCount[META_SUP_STATE_FREE] == pPlayContext->numKipulCallbacksToWaitForOnError)
		{
			pPlayContext->bDoneWithAsyncKipulIfNeeded = XTRUE;
			if (pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE)
			{
				NDS_OS_Exit_Critical();

				pPlayContext->callbackCount[META_SUP_STATE_FREE]	= 0;

				if (pPlayContext->playStateNotify)
				{
					META_PRINT_DEBUG_1( "fnPlayFree: con=0x%lx state META_STATE_PREPARE",
								  playConHandle);
					/*
						If we got here, it means there was sync error of prepare and kipul was done
						from within MetaSupPreparePlayback.
						Notify with synchronous error of prepare (use current errorType)
					*/
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_PREPARE,
										  META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
										  pPlayContext->syncStatus[META_SUP_STATE_PREPARE],
										  errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
				}
				pPlayContext->bDoingKipul = XFALSE;
				pPlayContext->callbackCount[META_SUP_STATE_PREPARE]	= 0;
				pPlayContext->callbackCount[META_SUP_STATE_FREE]	= 0;
				pPlayContext->syncStatus[META_SUP_STATE_FREE] = META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_FREE] = META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE]		= XFALSE;
				pPlayContext->syncStatus[META_SUP_STATE_PREPARE] = META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_PREPARE] = META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]		= XFALSE;
			} /* pPlayContext->syncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE */
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else if (	(pPlayContext->callbackCount[META_SUP_STATE_FREE] == playCallbackCount[META_SUP_STATE_FREE])
				 &&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)
				)
		{
			NDS_OS_Exit_Critical();

			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1( "fnPlayFree: con=0x%lx state META_STATE_PREPARE",
							  playConHandle);

				/*
					If we got here, it means there was async error of prepare and kipul was done
					from handlePreparePlayNotify by calling MetaSupAsyncFreePlayback.
					Notify with asynchronous error of prepare (using errorType  from playContext)
				*/
				(*(pPlayContext->playStateNotify)) (playConHandle,
									  pPlayContext->connectionHandle,
									  META_STATE_PREPARE,
									  META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
									  pPlayContext->asyncStatus[META_SUP_STATE_PREPARE],
									  pPlayContext->errorType,
									  pPlayContext->currentPacket,
									  pPlayContext->currentTime);
			}
			pPlayContext->bDoingKipul = XFALSE;
			pPlayContext->callbackCount[META_SUP_STATE_PREPARE]	= 0;
			pPlayContext->callbackCount[META_SUP_STATE_FREE]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_FREE] = META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_FREE] = META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE]		= XFALSE;
			pPlayContext->syncStatus[META_SUP_STATE_PREPARE] = META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_PREPARE] = META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]		= XFALSE;
		} /* pPlayContext->syncNotificationsDone[META_SUP_STATE_PREPARE] == XTRUE */
		else
		{
			NDS_OS_Exit_Critical();
		}
	} /* pPlayContext->bDoingKipul == XTRUE */
	else  /*pPlayContext->bDoingKipul == FALSE - we are in FREE*/
	{
		/*
			If syncStatus was succesful, that means all the synchronous notifications
			were successful, so we wait for all the asynchronous callbacks.
			If syncStatus was failure, that means that perhaps not all the tasks got their
			messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

		*/
		if	(	(		(pPlayContext->syncStatus[META_SUP_STATE_FREE] == META_SUCCESS)
       				&&	(pPlayContext->callbackCount[META_SUP_STATE_FREE] == playCallbackCount[META_SUP_STATE_FREE])
        			&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)
				)
  			||  (		(pPlayContext->syncStatus[META_SUP_STATE_FREE] != META_SUCCESS)
        			&&	(pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE] == pPlayContext->callbackCount[META_SUP_STATE_FREE])
           			&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE] == XTRUE)
       			)
		   )
		{
			NDS_OS_Exit_Critical();
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1( "fnPlayFree: con=0x%lx state META_STATE_FREE",
							  playConHandle);
				/*
					Notify with synchronous error if there was
					(using current errorType) ???;
					otherwise notify with async status using errorType of playContext
					(which is of the first async error)
				*/
				if (pPlayContext->syncStatus[META_SUP_STATE_FREE] != META_SUCCESS)
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_FREE,
										  META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
										  pPlayContext->syncStatus[META_SUP_STATE_FREE],
										  errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
				}
				else if (pPlayContext->asyncStatus[META_SUP_STATE_FREE] != META_SUCCESS)
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_FREE,
										  META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
										  pPlayContext->asyncStatus[META_SUP_STATE_FREE],
										  pPlayContext->errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
				}
				else
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										  pPlayContext->connectionHandle,
										  META_STATE_FREE,
										  META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
										  pPlayContext->asyncStatus[META_SUP_STATE_FREE],
										  errorType,
										  pPlayContext->currentPacket,
										  pPlayContext->currentTime);
				}
			}
			pPlayContext->callbackCount[META_SUP_STATE_FREE]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_FREE]	= META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_FREE]		= XFALSE;
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
	}

	return(metaStatus);
}
#endif


#if 0
/* never  used */
/******************************************************************************
 *
 * handleClosePlayNotify -- A notification of the close state of the playback
 *
 * This function is called from the MDI modules that their state is changed
 * asynchronously.
 *
 * INPUTS
 *		playConHandle		Handle of the playback Context
 *		status				The status of the state
 *		errorType			If the status is not success, what is the error
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS handleClosePlayNotify	(META_CONTEXT			playConHandle,
											 META_STATUS			status,
											 META_ERROR_TYPE		errorType)
{
	META_DEBUG_DEFINE_FUNC("handleClosePlayNotify");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Get the Context to ensure it is valid, returning on error.
	 */
	if ((metaStatus = getPlayContext(playConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_DEBUG_7(
				"handleClosePlayNotify con=0x%lx, status=%d, pPlayContext->syncStatus=%d, pPlayContext->asyncStatus=%d,"
				"callbackCount=%d, expecting %d, bSyncNotificationsDone = %s",
				playConHandle,
				status,
				pPlayContext->syncStatus[META_SUP_STATE_CLOSE],
				pPlayContext->asyncStatus[META_SUP_STATE_CLOSE],
				pPlayContext->callbackCount[META_SUP_STATE_CLOSE] +1,
				playCallbackCount[META_SUP_STATE_CLOSE],
				(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] == XTRUE)?"XTRUE":"XFALSE");

	if (pPlayContext->bDoingKipul == XTRUE)
	{
		META_PRINT_DEBUG_4(
					"handleClosePlayNotify bDoingKipul=%s, numKipulCallbacksToWaitForOnError=%d "
					"bDoneWithAsyncKipulIfNeeded=%s bSyncNotificationsDone[META_SUP_STATE_OPEN]=%s",
					(pPlayContext->bDoingKipul == XTRUE)?"XTRUE":"XFALSE",
					pPlayContext->numKipulCallbacksToWaitForOnError,
					(pPlayContext->bDoneWithAsyncKipulIfNeeded == XTRUE)?"XTRUE":"XFALSE",
					(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)?"XTRUE":"XFALSE");
	}

	/* CRITICAL SECTION */
	NDS_OS_Enter_Critical();
	pPlayContext->callbackCount[META_SUP_STATE_CLOSE]++;

	/*
		Save the information in the context of the first asynchronous error
	*/
	if (   (status != META_SUCCESS)
		&& (pPlayContext->asyncStatus[META_SUP_STATE_CLOSE] == META_SUCCESS)
	   )
	{
		pPlayContext->asyncStatus[META_SUP_STATE_CLOSE]	= status;
		pPlayContext->errorType		= errorType;
	}

	/*
		If bDoingKipul == XTRUE that means that we got here as a result of
		Kipul due to error from open.
	*/

	if (pPlayContext->bDoingKipul == XTRUE)
	{
		/*
			In a case of kipul, we get here only if kipul was initiated from within MetaSupOpenPlayback
		*/
		if (pPlayContext->callbackCount[META_SUP_STATE_CLOSE] == pPlayContext->numKipulCallbacksToWaitForOnError)
		{
			pPlayContext->bDoneWithAsyncKipulIfNeeded = XTRUE;
			if (pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE)
			{
				NDS_OS_Exit_Critical();

				/* we don't want to do this!!! */
				/* pPlayContext->status			= META_SUCCESS; */

				if (pPlayContext->playStateNotify)
				{
					META_PRINT_DEBUG_1( "fnPlayClose: con=0x%lx state META_STATE_OPEN",
								  playConHandle);
					/*
						If we got here, it means there was sync error of open and kipul was done
						from within MetaSupOpenPlayback.
						Notify with synchronous error of open (use current errorType)
					*/
					(*(pPlayContext->playStateNotify)) (playConHandle,
											pPlayContext->connectionHandle,
											META_STATE_OPEN,
											META_PREPARE_ACTIVITY_UNDEF,
											pPlayContext->syncStatus[META_SUP_STATE_OPEN],
											errorType,
											pPlayContext->currentPacket,
											pPlayContext->currentTime);
				}
				pPlayContext->bDoingKipul = XFALSE;
				pPlayContext->callbackCount[META_SUP_STATE_OPEN]	= 0;
				pPlayContext->callbackCount[META_SUP_STATE_CLOSE]	= 0;
				pPlayContext->syncStatus[META_SUP_STATE_OPEN]	= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_OPEN]	= META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN]		= XFALSE;
				pPlayContext->syncStatus[META_SUP_STATE_CLOSE]	= META_SUCCESS;
				pPlayContext->asyncStatus[META_SUP_STATE_CLOSE] = META_SUCCESS;
				pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE]		= XFALSE;
			} /* pPlayContext->bSyncNotificationsDone[META_SUP_STATE_OPEN] == XTRUE */
			else
			{
				NDS_OS_Exit_Critical();
			}
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
	} /* if (pPlayContext->bDoingKipul == XTRUE) */
	else  /* (pPlayContext->bDoingKipul == XFALSE)*/
	{
		/*
			If syncStatus was succesful, that means all the synchronous notifications
			were successful, so we wait for all the asynchronous callbacks.
			If syncStatus was failure, that means that perhaps not all the tasks got their
			messages, so we only wait for numCallbacksToWaitForOnError asynchronous callbacks.

		*/
		if	(	(		(pPlayContext->syncStatus[META_SUP_STATE_CLOSE] == META_SUCCESS)
       				&&	(pPlayContext->callbackCount[META_SUP_STATE_CLOSE] == playCallbackCount[META_SUP_STATE_CLOSE])
        			&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] == XTRUE)
				)
  			||  (		(pPlayContext->syncStatus[META_SUP_STATE_CLOSE] != META_SUCCESS)
        			&&	(pPlayContext->numCallbacksToWaitForOnError[META_SUP_STATE_CLOSE] == pPlayContext->callbackCount[META_SUP_STATE_CLOSE])
           			&&	(pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE] == XTRUE)
       			)
		   )
		{
			NDS_OS_Exit_Critical();
			if (pPlayContext->playStateNotify)
			{
				META_PRINT_DEBUG_1( "fnPlayClose: con=0x%lx state META_STATE_CLOSE",
							  playConHandle);

				/*
					Notify with synchronous error if there was
					(using current errorType) ???;
					otherwise notify with async status using errorType
					of playContext (which is of the
					first async error)
				*/
				if (pPlayContext->syncStatus[META_SUP_STATE_CLOSE] != META_SUCCESS)
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_CLOSE,
										META_PREPARE_ACTIVITY_UNDEF,
										pPlayContext->syncStatus[META_SUP_STATE_CLOSE],
										errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
				}
				else if (pPlayContext->asyncStatus[META_SUP_STATE_CLOSE] != META_SUCCESS)
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_CLOSE,
										META_PREPARE_ACTIVITY_UNDEF,
										pPlayContext->asyncStatus[META_SUP_STATE_CLOSE],
										pPlayContext->errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
				}
				else
				{
					(*(pPlayContext->playStateNotify)) (playConHandle,
										pPlayContext->connectionHandle,
										META_STATE_CLOSE,
										META_PREPARE_ACTIVITY_UNDEF,
										pPlayContext->asyncStatus[META_SUP_STATE_CLOSE],
										errorType,
										pPlayContext->currentPacket,
										pPlayContext->currentTime);
				}
			}
			pPlayContext->callbackCount[META_SUP_STATE_CLOSE]	= 0;
			pPlayContext->syncStatus[META_SUP_STATE_CLOSE]		= META_SUCCESS;
			pPlayContext->asyncStatus[META_SUP_STATE_CLOSE]		= META_SUCCESS;
			pPlayContext->bSyncNotificationsDone[META_SUP_STATE_CLOSE]		= XFALSE;
		}
		else
		{
			NDS_OS_Exit_Critical();
		}
		} /* (pPlayContext->bDoingKipul == XFALSE) */

	return(metaStatus);
}
#endif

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
	META_DEBUG_DEFINE_FUNC("sendMessageToTask");

	int						osStatus;

	if ((osStatus = NDS_OS_Send_MessageEx(playPositionProcessHandle, pTaskMsg, sizeof(*pTaskMsg))) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_2( "meta_sup sendMessageToTask(msgId=%u): NDS_OS_Send_MessageEx returned status %d!",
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
	META_DEBUG_DEFINE_FUNC("getSafeLastTimeAndPacket");

	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	META_CONTEXT				masterConHandle;
	META_TIME					timeOffset;
	META_TIME					safeTimeBack;
	XI64						zero64;


	XI64SetLong(&timeOffset, 0, 0);
	XI64SetLong(&zero64, 0, 0U);

	metaStatus = META_SUCCESS;

	/*
		if backup file is empty, don't copy it and don't call MetaSupConvertFileTime,
		rather set last time and packet to be 0
	*/
	if (!XI64Equal0(&backupFileLength))
	{
		/*	Copy the descriptor backup file (xme) to the descriptor file (xmd).
			Only once recovery is finished, delete the backup file -
			so that in case there is PF during PFR or a failure during PFR,
			we can do recovery the next time around.
			it will be deleted as part of MetaManStopRecord
			(that is called from MetaSupTruncateByPacketByDir)
		*/

		metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
		if (metaStatus == META_SUCCESS)
		{
			/*** START of Critical Section ***/
			metaStatus = MetaManAppendRecord(directoryHandle,
											pStandardRecordParams,
											Invalid64,
											META_ACTION_TYPE_RECORD,
											&masterConHandle);

			/*** END of Critical Section ***/
			tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE);
			if (tempStatus != META_SUCCESS)
			{
				metaStatus = META_FAILURE;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaManCopyBackupFiles(masterConHandle, backupFileLength);
			if (metaStatus != META_SUCCESS)
		    {
			    META_PRINT_ERROR_1("getSafeLastTimeAndPacket: MetaManCopyBackupFiles returned error = %d",
								    metaStatus);
		    }
		}

		if (metaStatus == META_SUCCESS)
		{
			tempStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
			if (tempStatus != META_SUCCESS)
			{
				metaStatus = META_FAILURE;
			}
		}

		/*** START of Critical Section ***/
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaManStopRecord(masterConHandle, XFALSE);

			/*** END of Critical Section ***/
			tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE);
			if (tempStatus != META_SUCCESS)
			{
				metaStatus = META_FAILURE;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			/*	Rename the mit backup files to mti/mta
				Unlike with xme, it is not necessary to wait until the end of PFR
				to remove the MTJ/MTB files, as if there is PF
				during PFR, the recovery will still work the next
				time around as the mtj/b were already renamed to
				mti/a, and MetaMitRecoverFiles will return success
				even if mtj/b don't exist.

				The recovery mechanism is triggered by the existence
				of the xme, which is why it is important for the xme
				not to be deleted until the end of the recovery. Existence
				of mtj/mtb doesn't affect the decision of whether to
				do PFR, so they can be renamed at this point.
			*/
			metaStatus = MetaMitRecoverFiles(directoryHandle);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1("getSafeLastTimeAndPacket: MetaMitRecoverFiles returned error = %d",
									metaStatus);
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaSupConvertFileTime(directoryHandle,
												 META_ORIGIN_END,
												 timeOffset,
												 pLastTime,
												 pLastPacket);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1("getSafeLastTimeAndPacket: MetaSupConvertFileTime returned error %d",
									metaStatus);
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			XI64SetLong(&safeTimeBack, 0, 2*META_FLUSH_PERIOD);

			/*	if pLastTime is more than 2 flush periods, calculate safe time and packet	*/
			if (!XI64GE(&safeTimeBack, pLastTime))
			{
				XI64Sub(&timeOffset, pLastTime, &safeTimeBack);
				metaStatus = MetaSupConvertFileTime(
											directoryHandle,
											META_ORIGIN_RECORD_BEGIN,
											timeOffset,
											pLastTime,
											pLastPacket);
				if(metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_1("getSafeLastTimeAndPacket: MetaSupConvertFileTime returned error %d",
										metaStatus);
				}
			}
			else
			{
				/* pLastTime is less or equal than 2 flush periods => set to 0 both time and packet */
				XI64SetLong(pLastTime, 0, 0);
				XI64SetLong(pLastPacket, 0, 0);
				META_PRINT_WARN_0("getSafeLastTimeAndPacket: recording is shorter "
								  "than two flush periods, return zero in lastTime and lastPkt");

			}
		}
	}
	else
	{
		XI64SetLong(pLastTime, 0, 0);
		XI64SetLong(pLastPacket, 0, 0);
		META_PRINT_WARN_0("getSafeLastTimeAndPacket: backup file length is zero! return zero in lastTime and lastPkt");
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

/******************************************************************************
 * mblockRefresh -  Handle Refresh of mblocks.
 *
 *   Perform mblock refresh in meta_ind and meta_var and reset the refresh timer.
 *
 *   INPUTS:
 *           masterConHandle  the connection handle to refresh.
 *   OUTPUTS:
 *           META_SUCCESS     if successful,
 *           failure status otherwise
 *
 *
 ******************************************************************************/
static META_STATUS mblockRefresh(META_CONTEXT masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("mblockRefresh");

    META_STATUS         status;
    META_STATUS         tmpStatus;
    XULONG              mblockDuration;
    META_ALARM_HANDLE   mblockRefreshTimerHandle;
    SUP_MASTER_CONTEXT *pMasterContext;
	MASTER_CONTEXT_INFO	masterConInfo;

    status = META_SUCCESS;
    tmpStatus = META_SUCCESS;
    mblockDuration = 0;
    mblockRefreshTimerHandle = 0;

	META_PRINT_WARN_1(
				 "Milestone : mblockRefresh for con=0x%lx has been called, and will be performed shortly",
				 masterConHandle);

	status = MetaUtlAddActiveOperation(masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_REFRESH);

	if (status == META_SUCCESS)
	{
		status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
		if (status != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
						"mblockRefresh failed to get Master Context Info, status=%d, masterConHandle=0x%lx",
						status,
						masterConHandle);
		}
	}

	if (status == META_SUCCESS)
	{
		if (META_RECORD_STATE_RUNNING == masterConInfo.recordState)
		{
			if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
			{
				status = MetaManRefreshMblock(	masterConHandle,
												pStandardPlayParams->assignWinWid,
												pStandardPlayParams->valueWinWid,
												pStandardPlayParams->indexWinWid);

			    tmpStatus = MetaManFlushRecord(masterConHandle, XFALSE);
			    if (tmpStatus != META_SUCCESS)
			    {
					META_PRINT_ERROR_1( "mblockRefresh failed to flush record! status=%d",
						     tmpStatus);
					/* return the last error status */
					status = tmpStatus;
			    }

			    if (status == META_SUCCESS)
			    {
					status = getMasterContext(masterConHandle, &pMasterContext);
					if (status != META_SUCCESS)
					{
					    META_PRINT_ERROR_1( "mblockRefresh failed to getMasterContext, status=%d",
							 status);
					}
			    }

				/*
				  get the time to set from meta_mit. This will be received from config file
				  mdi.cfg only if it is not repetitive already
				*/
				if (	(status == META_SUCCESS)
					&&	(XFALSE == pMasterContext->bRefreshTimerRepeating))
			    {
					status = MetaMitGetMblockDuration(&mblockDuration);
					if (status == META_SUCCESS)
					{
						pMasterContext->bRefreshTimerRepeating = XTRUE;

						status = MetaAlmStartMblockRefreshTimer(
											masterConHandle,
											mblockDuration,
											pMasterContext->bRefreshTimerRepeating);
					}
			    }
			}
		}/*else if (META_RECORD_STATE_RUNNING == masterConInfo.recordState)*/
		else
		{
			META_PRINT_DEBUG_0( "mblockRefresh - not refreshing state != META_RECORD_STATE_RUNNING");
	    }
	}

	tmpStatus = MetaUtlRemoveActiveOperation(masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_REFRESH);
	if ((tmpStatus != META_SUCCESS) && (status == META_SUCCESS))
	{
		status = tmpStatus;
	}

    return status;
}


/******************************************************************************
 * canOpenDirForActionType -  Checks if a directory can be open for the given
 *								action type.
 *
 *   INPUTS:
 *           directoryHandle	the directory which is to be opened
 *           actionType			the action type (RECORD or GC) for which the
 *								directory should be opened
 *   OUTPUTS:
 *			 pBCanOpenDir		Whether or not the directory may be opened
 *			 pMasterConHandle		Pointer to the master context handle
 *   RETVAL:
 *           META_SUCCESS     if successful,
 *								failure status otherwise
 *
 *
 ******************************************************************************/
static META_STATUS canOpenDirForActionType(	META_FILE_DIR				directoryHandle,
											META_ACTION_TYPE			actionType,
											XBOOL						*pBCanOpenDir,
											META_CONTEXT			   *pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("canOpenDirForActionType");

	META_STATUS					metaStatus;
	META_STATUS					tempMetaStatus;
	XBOOL						bCanOpenDir;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	META_CONTEXT				masterConHandle;
	MASTER_CONTEXT_INFO			masterConInfo;

	metaStatus	= META_SUCCESS;
	tempMetaStatus	= META_SUCCESS;
	bCanOpenDir	= XFALSE;

	if ((metaStatus = MetaFilesGetMasterContext(directoryHandle, &masterConHandle)) == META_SUCCESS)
	{
		/* This directory is open - check what action types it is open for */
		*pMasterConHandle = masterConHandle;
		metaStatus = getMasterContext(masterConHandle, &pMasterContext);
		if (metaStatus == META_SUCCESS)
		{
			tempMetaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
			if (tempMetaStatus != META_SUCCESS)
			{
				metaStatus = tempMetaStatus;
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			/*
				If it is open for GC, it may be opened for record.  If it
				is open for record, it may be opened for GC.  If it is opened
				for record, it may not be opened again for record.  If it is
				opened for gc, it may not be opened again for gc.
			*/
			if (pMasterContext->recordAttachCount == 0)
			{
				/* No record is open, so open a record */
				bCanOpenDir = XTRUE;
			}
			else
			{
				if	(	(masterConInfo.actionType & META_ACTION_TYPE_GC)
					 && (actionType == META_ACTION_TYPE_GC)
					)
				{
					bCanOpenDir = XFALSE;
					metaStatus = META_FAIL_FILE_ALREADY_OPEN; /* TBD - is this the correct return code? */
					META_PRINT_WARN_3( "canOpenDirForActionType: dir=%s is already open for %s and thus "
									"cannot be opened for %s ",
									(char*)directoryHandle,
									(masterConInfo.actionType & META_ACTION_TYPE_GC)?"GC":"RECORD",
									(actionType & META_ACTION_TYPE_GC)?"GC":"RECORD");
				}
				else
				{
					bCanOpenDir = XTRUE;
				}
			}
		}
	}
	else
	{
		/* This directory is not open for anything, so it can be opened*/
		bCanOpenDir = XTRUE;
		metaStatus = META_SUCCESS;
		*pMasterConHandle = META_NULL_HANDLE;
	}

	*pBCanOpenDir = bCanOpenDir;

	return(metaStatus);
}


/******************************************************************************
 * attachRecordData -  Add another record/gc to the existing gc/record, or open
 *						for append if not open
 *
 *   INPUTS:
 *           directoryHandle	the directory of the record/gc
 *           actionType			the action type (RECORD or GC) for which the
 *								directory should be opened
 *		appendOffset		first packet number in append
 *   OUTPUTS:
 *			 pMasterConHandle	Master context handle of the record/gc in the
 *								given directory
 *   RETVAL:
 *           META_SUCCESS     if successful,
 *								failure status otherwise
 *
 *
 ******************************************************************************/
META_STATUS attachRecordData	(META_FILE_DIR				directoryHandle,
								 META_ACTION_TYPE			actionType,
								 META_PACKET_NUM 			appendOffset,
								 META_CONTEXT			   *pMasterConHandle)
{
	META_DEBUG_DEFINE_FUNC("attachRecordData");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	XBOOL						bDirCanBeOpened;
	XBOOL						bFilesWereAlreadyOpen;
	char						actionTypeStr[25];
#ifndef META_NON_DEBUG
	META_HEX64		            hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	bFilesWereAlreadyOpen = XFALSE;

	memset(actionTypeStr, 0, sizeof(actionTypeStr));
	switch (actionType)
	{
		case META_ACTION_TYPE_GC:
			strcpy(actionTypeStr, "META_ACTION_TYPE_GC");
			break;
		case META_ACTION_TYPE_RECORD:
			strcpy(actionTypeStr, "META_ACTION_TYPE_RECORD");
			break;
#ifdef META_BUILD_MHA
		case META_ACTION_TYPE_PDL:
			strcpy(actionTypeStr, "META_ACTION_TYPE_PDL");
			break;
#endif
		default:
			strcpy(actionTypeStr, "actionType unknown");
			break;
	}

	META_PRINT_DEBUG_3(
				"attachRecordData: %s %s appendOffset=%s",
				(char*)directoryHandle,
				actionTypeStr,
				MetaUtlXi64ToHex(appendOffset, hex64Buffer));

	/*
		If we are opening for append, and a gc already is
		open, then just increment attach count.  If we
		are opening for gc, and a recording already exists,
		then also just increment attach count.
		If we are opening for record (ie MetaSupAttachRecordData)
		and record already exists, so just increment attach count.
		[This occurs after OpenRecord when MS calls us to
		truncate by directory, they first call MetaSrvOpenWriteContext
		to get a handle, which in turn calls MetaSupAttachRecordData.
		We assume that two DEVICEMAN_Open record calls will be
		blocked at a higher level]
		*****************************************************
		* TBD: FIX SO WE DON"T RELY ON THE ABOVE ASSUMPTION *
		*****************************************************
		If we are opening for gc, and the same type already exists, do not allow it.
		If we are opening for append or gc, and nothing is
		open yet, so open with MetaManAppendRecord.
	*/

	/*
		In fusion, we arrive at this function with ACTION_TYPE_RECORD in the following cases:
		1) append
		2) OpenWriteContext (done only during PFR when files are closed) where it is being
		    opened by MS for truncate

		We arrive at this function with ACTION_TYPE_GC if MetaOpenGcSession is called.
	*/


	/*
	  First check that gc or append may be opened (ie that
	*/

	metaStatus = canOpenDirForActionType(directoryHandle, actionType, &bDirCanBeOpened, pMasterConHandle);

	if (metaStatus == META_SUCCESS)
	{
		if (bDirCanBeOpened == XFALSE)
		{
			metaStatus = META_FAIL_FILE_ALREADY_OPEN;
		}
	}

	/*if there files are not open canOpenDirForAction return META_NULL_HANDLE*/
	if (	(META_SUCCESS == metaStatus)
		&&	(META_NULL_HANDLE != *pMasterConHandle))
	{
		metaStatus = getMasterContext(*pMasterConHandle, &pMasterContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	in case the files are not open or it only open for playback
			call to MetaManAppendRecord.
			Don't change the if order since it will might cause to memory corruption
		*/
		if (	(META_NULL_HANDLE == *pMasterConHandle)
			||	(pMasterContext->recordAttachCount == 0))
		{
			metaStatus = MetaManAppendRecord(directoryHandle,
											 pStandardRecordParams,
											 appendOffset,
											 actionType,
											 pMasterConHandle);
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = getMasterContext(*pMasterConHandle, &pMasterContext);
			}
		}
		else
		{
			/* The files were already open so update the action type */
			bFilesWereAlreadyOpen = XTRUE;
		}


		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaUtlGetMasterContextInfo(*pMasterConHandle, XTRUE, &masterConInfo);
		}

		/*
			For multiple file format:
			The first time that it is opened with ACTION_TYPE_RECORD, there must
			be a call to MetaManSetMblockPropertiesForAppend, but this is not
			necessary for GC.
			Check below that the action type called with now is RECORD, and
			that before this call, the action type does not include RECORD.

			To check that the action type before the current call does not include RECORD / PDL (for MHA):
				 	Files were not open
			    	OR   Files were open but not for record / PDL (for MHA)

			Note that if files were not open before attachRecordData and actionType == META_ACTION_TYPE_RECORD,
			masterConInfo.actionType WILL be META_ACTION_TYPE_RECORD as there will
			be a call above to MetaManAppendRecord which will set that as the action type
		*/

		if (	(metaStatus == META_SUCCESS)
			&&	(	(actionType == META_ACTION_TYPE_RECORD)
#ifdef META_BUILD_MHA
				 ||	(actionType == META_ACTION_TYPE_PDL)
#endif
				 )
			&&	(	(bFilesWereAlreadyOpen == XFALSE)
				 ||	(	(bFilesWereAlreadyOpen == XTRUE)
				 	 &&	(	(	((masterConInfo.actionType & META_ACTION_TYPE_RECORD) == 0)
						 	&&	(actionType == META_ACTION_TYPE_RECORD)
							)
#ifdef META_BUILD_MHA
			/* In case there is PDL append while the files are already open for playback */
						 || (	((masterConInfo.actionType & META_ACTION_TYPE_PDL) == 0)
						 	&&	(actionType == META_ACTION_TYPE_PDL)
							)
#endif
						)
					)
				)
			&&  (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			)
		{
			metaStatus = MetaManSetMblockPropertiesForAppend (*pMasterConHandle);
		}

		if (	(metaStatus == META_SUCCESS)
			&& 	(bFilesWereAlreadyOpen == XTRUE)
			&& 	((masterConInfo.actionType & actionType) == 0)
		   )
		{
			/* The files were already open so update the action type */
			metaStatus = MetaUtlSetActionType(
											*pMasterConHandle,
											XTRUE,
											(masterConInfo.actionType|actionType));
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2(
								"attachRecordData con=0x%lx: "
								"call to MetaUtlSetActionType returned status %d",
								*pMasterConHandle,
								metaStatus);
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = getPlayContext(masterConInfo.playConHandle, &pPlayContext);
		}

		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_DEBUG_2( "attachRecordData(con=0x%lx); rec=0x%x.",
						  *pMasterConHandle,
						  pMasterContext->recordAttachCount);

			/*
			  If there was no recording both handles are null and they will be set
			  with the handles, otherwise if there is a recording and they are
			  already set they will be set with the same handles.
			 */
			pMasterContext->masterConHandle	= *pMasterConHandle;
			pPlayContext->playConHandle		= masterConInfo.playConHandle;
			/*
			  If there was no recording both will be 1, otherwise they will be
			  incremented by 1.
			 */
			pMasterContext->recordAttachCount++;
			pPlayContext->playAttachCount++;
		}
	}

	return(metaStatus);
}

/******************************************************************************
*
* freeRecordConfigRasp -- perform Record Free of rasp activity
*
* It calls all registered Free Notification Functions;
*
* INPUTS
*		masterConHandle			Metadata Context
*
* OUTPUTS
*		returns				META_SUCCESS if successful, failure status otherwise
*
******************************************************************************/

META_STATUS freeRecordConfigRasp	(META_CONTEXT				masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("freeRecordConfigRasp");

	META_STATUS						metaStatus;
	META_STATUS						endStatus;
	META_STATUS						tempMetaStatus;
	SUP_MASTER_CONTEXT		       *pMasterContext;
	META_REC_STATE_NOTIFY_FUNCS	  **ppRecNotifyFunction;
	META_FN_FREE_NOTIFY				fnFreeRecordNotify;
	XBOOL							bGenerateCallback;
	XBOOL							bGotContext;
	META_STATUS						statusToNotify;
	MASTER_CONTEXT_INFO				masterConInfo;

	bGenerateCallback	= XTRUE;
	bGotContext			= XFALSE;
	metaStatus			= META_SUCCESS;
	endStatus			= META_SUCCESS;
	tempMetaStatus		= META_SUCCESS;
	/*
	  Get the Context, returning on error.
	 */
	endStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (endStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "freeRecordConfigRasp failed to getMasterContext, status=%d",
			endStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

	if (endStatus == META_SUCCESS)
	{
		endStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
												 XTRUE,
												 &masterConInfo);

		/* if we're going to free the record, first cancel the record mblock
		   refresh timer */
		if (   (endStatus == META_SUCCESS)
			&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		   )
		{
			if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
			{
				/*
					The first timer after append is a non-repeating timer.  There is a race
					condition in which by the time we get around to cancelling the timer
					it has already expired, and then the call to cancel the timer will fail.
					We are aware of this issue and don't treat it as an error.
				*/

			    endStatus = MetaAlmCancelMblockRefreshTimer(masterConHandle);

				if (endStatus != META_SUCCESS)
			    {
					META_PRINT_WARN_1( "freeRecordConfigRasp failed to cancel alarm, status=%d",
				     endStatus);

					endStatus = META_SUCCESS;
				}
			}
		}
	}

	/*
		Even if the alarm cancellation fails, we want to continue with the
		FREE.
	*/
	if (bGotContext == XTRUE)
	{
		/*
		  Unless this is a data-only recording, call each of the free record
		  notification functions, in order of registration.
		 */
		if (pMasterContext->shouldCallNotifyFunc == XTRUE)
		{
			pMasterContext->callbackCount[META_SUP_STATE_FREE]					= 0;
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE]			= XFALSE;
			pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE]	= 0;
			pMasterContext->syncStatus[META_SUP_STATE_FREE]						= META_SUCCESS;
			pMasterContext->asyncStatus[META_SUP_STATE_FREE]					= META_SUCCESS;

			/*
				Since we are calling the notification functions, a callback will
				be generated as a result of the notification functions, so we don't have
				to generate one ourselves.
			*/
			bGenerateCallback = XFALSE;

			for (ppRecNotifyFunction = &afnRecordStateNotifyFunction[0];
				 ppRecNotifyFunction < &afnRecordStateNotifyFunction[numRecordStateNotifyFunctions];
				ppRecNotifyFunction++)
			{
				fnFreeRecordNotify = (*ppRecNotifyFunction)->fnFreeNotify;
				if(fnFreeRecordNotify != NULL)
				{
					tempMetaStatus = (*fnFreeRecordNotify) (masterConHandle);

					if (tempMetaStatus != META_SUCCESS)
					{
						metaStatus = tempMetaStatus;
					}
					/*
						Wait for asynchronous callback from notification function
						ONLY if the synchronous call was successful, as it is
						assumed that if the synchronous call fails, the task didn't
						get the message and thus won't call the callback
					*/
					if (	(tempMetaStatus == META_SUCCESS)
						&&	((*ppRecNotifyFunction)->bWaitForCallback == XTRUE)
					   )
					{
						 pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE]++;
					}
				}
			}

			if (metaStatus != META_SUCCESS)
			{
				pMasterContext->syncStatus[META_SUP_STATE_FREE] = metaStatus;
			}

			/* BEGIN CRITICAL SECTION */
			NDS_OS_Enter_Critical();
			pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE] = XTRUE;

			/*
				If we are not waiting for any callbacks:
					If all notification functions were successful, then make sure that
					the number of callbacks received is the number of modules that registered
					to get callbacks.
					If there was an unsuccessful notification function, then make sure
					that the number of callbacks received is the number of callbacks it is
					expecting to receive on error (since not all the synchronous functions
					may have been called, so not all the asynchronous callbacks that
					registered with this module will necessarily occur)
			*/
			if (    (	 (metaStatus == META_SUCCESS)
					&& (recordCallbackCount[META_SUP_STATE_FREE] == pMasterContext->callbackCount[META_SUP_STATE_FREE])
					)
				||  (	 (metaStatus != META_SUCCESS)
					&& (pMasterContext->numCallbacksToWaitForOnError[META_SUP_STATE_FREE] == pMasterContext->callbackCount[META_SUP_STATE_FREE])
					)
				)
			{
				NDS_OS_Exit_Critical();
				if (pMasterContext->recordStateNotify)
				{
					if (pMasterContext->bDoingKipul == XTRUE)
					{
						/*
							If we are doing kipul, that means that we got here from
							prepare(), and thus the callback to meta_prp should be for
							META_STATE_PREPARE, using the status of META_STATE_PREPARE.
						*/

						META_PRINT_DEBUG_1( "freeRecordConfigRasp: con=0x%lx state META_STATE_PREPARE",
								  masterConHandle);

						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pMasterContext->syncStatus[META_SUP_STATE_PREPARE] != META_SUCCESS)
						{
							statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_PREPARE];
						}
						else
						{
							statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_PREPARE];
						}

						(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_PREPARE,
										  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
										  statusToNotify,
										  pMasterContext->errorType,
										  pMasterContext->packetNumber,
										  pMasterContext->packetTime);
					}
					else
					{
						META_PRINT_DEBUG_1( "freeRecordConfigRasp: con=0x%lx state META_STATE_FREE",
								  masterConHandle);

						/*
							If there is synchronous error, notify about it, otherwise
							notify about asynchronous error.
						*/
						if (pMasterContext->syncStatus[META_SUP_STATE_FREE] != META_SUCCESS)
						{
							statusToNotify = pMasterContext->syncStatus[META_SUP_STATE_FREE];
						}
						else
						{
							statusToNotify = pMasterContext->asyncStatus[META_SUP_STATE_FREE];
						}

						(*(pMasterContext->recordStateNotify)) (masterConHandle,
										  pMasterContext->connectionHandle,
										  META_STATE_FREE,
										  META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
										  statusToNotify,
										  pMasterContext->errorType,
										  pMasterContext->packetNumber,
										  pMasterContext->packetTime);
					}
				}
				pMasterContext->callbackCount[META_SUP_STATE_FREE]		= 0;
				pMasterContext->syncStatus[META_SUP_STATE_FREE]			= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_FREE]		= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_FREE]	= XFALSE;
				/*
					We got here by one of two ways:
					a) a successful recording call to free()
								OR
					b) an unsuccessful recording and thus free() was called
					   as a result of kipul of prepare()

					In case (b), since the callback to meta_prp of prepare() was called
					from here and not from prepare() (either MetaSupPrepareRecord or
					handlePrepareRecordNotify()), the status of prepare was never reset to
					success, thus reset it here.  The callbackCount was never reset
					either so reset it here [RONNI - TBD- Check this? ]. In case (a), it means that the
					prepare() was successful, so the status was reset to success already,
					so it does no harm that we are doing it here again.
				*/
				pMasterContext->callbackCount[META_SUP_STATE_PREPARE]		= 0;
				pMasterContext->syncStatus[META_SUP_STATE_PREPARE]			= META_SUCCESS;
				pMasterContext->asyncStatus[META_SUP_STATE_PREPARE]			= META_SUCCESS;
				pMasterContext->bSyncNotificationsDone[META_SUP_STATE_PREPARE]			= XFALSE;
			}
			else
			{
				NDS_OS_Exit_Critical();
			}
		} /* if (pMasterContext->shouldCallNotifyFunc == XTRUE) */
	} /* if (metaStatus == META_SUCCESS) */

	/*
		Check if we must generate the callback.  If an error occurred
		in the middle and the notification functions weren't called, the
		callback will not be called, so we must generate it here.
		Note that if the failure was that we didn't get the context, there
		is no way to provide the callback since it is context-specific.
	  */
	if (bGenerateCallback == XTRUE)
	{
		if(bGotContext == XTRUE)
		{
			if (pMasterContext->recordStateNotify)
			{
				META_PRINT_DEBUG_1(
								"freeRecordConfigRasp: generating callback as a result of error "
								"con=0x%lx state META_STATE_FREE",
								masterConHandle);

				(*(pMasterContext->recordStateNotify)) (masterConHandle,
														pMasterContext->connectionHandle,
														META_STATE_FREE,
														META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,
														endStatus,
														pMasterContext->errorType,
														pMasterContext->packetNumber,
														pMasterContext->packetTime);
			}
		}
		else
		{
			/*
				We need to generate a callback but we don't have the context!!!
				Note that in MetaSupAsyncFreeRecord we checked that we
				could get the context, so if we could get it there, we should
				be able to get it here.
				If we can't get it here - this is a major FATAL error
			*/
			META_PRINT_FATAL_1( "freeRecordConfigRasp con=0x%lx: must generate a callback "
								"as a result of error, but couldn't get context!!!  Can't "
								"generate the callback, and thus the free activity will "
								"be stuck!!!  ",
								masterConHandle);
		}
	}

	if (endStatus == META_SUCCESS)
	{
		endStatus = metaStatus;
	}

	return(endStatus);
}

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
*
* freeRecordOpenIndex -- perform Record Free of open index activity
*
* It will handle the case of prepare->[run->stop->]free->prepare without streaming
* it will truncate at initial packet in order to discard assignments saved at prepare stage
*
* INPUTS
*		masterConHandle			Metadata Context
*
* OUTPUTS
*		returns				META_SUCCESS if successful, failure status otherwise
*
******************************************************************************/
META_STATUS freeRecordOpenIndex	(META_CONTEXT				masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("freeRecordOpenIndex");

	META_STATUS						metaStatus;
	SUP_MASTER_CONTEXT			   *pMasterContext;
	XBOOL							bGotContext;
	META_TIME						lasrRecTime;
	META_PACKET_NUM					lastRecPacket;
	MASTER_CONTEXT_INFO				masterConInfo;
	int								i;



	bGotContext = XFALSE;

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "failed to getMasterContext, status=%d",
			metaStatus);
	}
	else
	{
		bGotContext = XTRUE;
	}

#ifdef META_BUILD_FUSION
	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MSMIndexerNotifingFree(masterConHandle);
	}

	if (	(META_SUCCESS == metaStatus)
		&&	(XFALSE == pMasterContext->bGotRaspEvent)
		)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "failed call to MetaUtlGetMasterContextInfo, status=%d",
				metaStatus);
		}
		else
		{
			if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
			{
				META_PRINT_WARN_1(
					"masterConHandle=0x%lx CQ192164 FREE "
					"without streaming, Discared Assignments recieved at PREPARE stage",
					masterConHandle);

				metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(masterConHandle,
																   &lastRecPacket,
																   &lasrRecTime);
				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_WARN_3(
						"masterConHandle=0x%lx "
						"MetaIndexGetLastRecordedPacketAndTimeByMaster failed metaStatus=%s [%d]",
						masterConHandle,
						MetaUtlStatusToString(metaStatus),
						metaStatus);
				}
				else
				{
					metaStatus = MetaManTruncateByPacket(masterConHandle, lastRecPacket, lasrRecTime);
					if (metaStatus == META_SUCCESS)
					{
						for (i=0; i<MAX_TRUNCATE_NOTIFY_FUNCS; i++)
						{
							if(fnTruncateNotifyFunction[i] != NULL)
							{
								(*(fnTruncateNotifyFunction[i] ))(masterConHandle, lastRecPacket);
							}
						}

					}
					else /*(META_SUCCESS != metaStatus)*/
					{
						META_PRINT_ERROR_2( "masterConHandle=%lx"
							"MetaManTruncateByPacket failed metaStatus=%d",
							masterConHandle,
							metaStatus);
					}
				}
			}
		}
	}
#endif
	pMasterContext->bGotRaspEvent = XFALSE;

	if (bGotContext == XTRUE)
	{
		if (pMasterContext->recordStateNotify)
		{
			(*(pMasterContext->recordStateNotify)) (masterConHandle,
							  pMasterContext->connectionHandle,
							  META_STATE_FREE,
							  META_PREPARE_ACTIVITY_OPEN_INDEX_FILES,
							  metaStatus,
							  pMasterContext->errorType,
							  pMasterContext->packetNumber,
							  pMasterContext->packetTime);
		}
	}

	return(metaStatus);
}

#endif

#ifdef META_BUILD_MHA
/******************************************************************************
*
* calcAbsTimeForConvertTimeByCfileDirName --
*
* It calculates absolute time according to cFile directory name (MHA), for
* convert time requests.
*
* INPUTS
*		cFileDirName
*		playConHandle		playConHandle
*		timeOrigin			constant indicating origin for timeOffset
*		timeOffset			new position, relative to timeOrigin
*											META_ORIGIN_RECORD_BEGIN
*											META_ORIGIN_FILE_BEGIN
*											META_ORIGIN_END
*											META_ORIGIN_FORWARD
*											META_ORIGIN_BACKWARD
*
* OUTPUTS
*		pAbsTime			absolute time to be converted
*		returns				META_SUCCESS if successful, failure status otherwise
*
******************************************************************************/
static META_STATUS calcAbsTimeForConvertTimeByCfileDirName(char				*cFileDirName,
														   META_CONTEXT		playConHandle,
														   int				timeOrigin,
														   META_TIME		timeOffset,
														   META_TIME		*pAbsTime)
{
	META_DEBUG_DEFINE_FUNC("calcAbsTimeForConvertTimeByCfileDirName");

	META_STATUS				status;
	META_STATUS				tempStatus;
	META_TIME				lastRelTime;
	META_PACKET_NUM			cutPktNum;
	META_TIME				cutTime;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_TIME				lastRecTime;
	META_PACKET_NUM			lastRecPacket;
	XBOOL					bCalcLastOpenEntry;

	MetaUtlSetInvalidUI64(&lastRecTime);
	MetaUtlSetInvalidUI64(&lastRecPacket);

	bCalcLastOpenEntry = XFALSE;

	tempStatus = META_SUCCESS;

	/*	MetaCloneConvertRelativeTimeToAbsoluteTime and
		MetaCloneGetLastRelativeTimeAndPacket might need to call meta_ind
		in case we are in active recording we need to check that we don't
		return time that is AFTER the current lastRecTime.
		in order to prevent meta_clone internal API to call MDI again
		we supply this information up front, even if it will not be needed eventually
	*/
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO(status == META_SUCCESS);

	status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
										 XTRUE,
										 &masterConInfo);
	META_GO(status == META_SUCCESS);

	/*	In MHA, PDL is used for converting MHA legacy files, thus the stream file already exist and
		we can play the content */
	if (	(masterConInfo.actionType & META_ACTION_TYPE_RECORD)
		||	(masterConInfo.actionType & META_ACTION_TYPE_PDL))
	{
		status = MetaIndexGetLastRecordedPacketAndTimeByMaster(
											masterConInfo.masterConHandle,
											&lastRecPacket,
											&lastRecTime);
		META_GO(status == META_SUCCESS);

		bCalcLastOpenEntry = XTRUE;
	}

	switch(timeOrigin)
	{
		case META_ORIGIN_RECORD_BEGIN:
			status = MetaCloneConvertRelativeTimeToAbsoluteTime(cFileDirName,
																timeOffset,
																lastRecTime,
																pAbsTime);
			META_GO(	(status == META_SUCCESS)
					||	(status == META_WARN_AFTER_END)
					||	(status == META_WARN_BEFORE_BEGIN));
			break;
		case META_ORIGIN_FILE_BEGIN:
			status = MetaCloneGetCutPoint(cFileDirName, &cutPktNum, &cutTime);
			META_GO(status == META_SUCCESS);

			XI64Add(pAbsTime, &cutTime, &timeOffset);
			break;
		case META_ORIGIN_FORWARD:
			status = MetaSupGetPlaybackPosition(playConHandle, NULL, pAbsTime);
			META_GO(status == META_SUCCESS);

			XI64Add(pAbsTime, pAbsTime, &timeOffset);
			break;
		case META_ORIGIN_END:
			status = MetaCloneGetLastRelativeTimeAndPacket(	cFileDirName,
															bCalcLastOpenEntry,
															lastRecTime,
															lastRecPacket,
															&lastRelTime,
															NULL);
			META_GO(status == META_SUCCESS);

			/*	If timeOffset would put lastRelTime before the start of the recording,
				set lastRelTime to the start.  Otherwise, set it as requested */
			if (XI64GE(&lastRelTime, &timeOffset))
			{
				XI64Sub(&lastRelTime, &lastRelTime, &timeOffset);
			}
			else
			{
				XI64SetLong(&lastRelTime, 0, 0);
				tempStatus = META_WARN_BEFORE_BEGIN;
			}
			/* 	This call is NOT expected to return AFTER_END or BEFORE_BEGIN,
				since the value was handled above (lastRelTime was set to the
				start in case it was before the start of the recording)	*/
			status = MetaCloneConvertRelativeTimeToAbsoluteTime(cFileDirName,
																lastRelTime,
																lastRecTime,
																pAbsTime);
			META_GO(	(status == META_SUCCESS)
					||	(status == META_WARN_AFTER_END)
					||	(status == META_WARN_BEFORE_BEGIN));

			if (tempStatus != META_SUCCESS)
			{
				status = tempStatus;
			}

			break;
		case META_ORIGIN_BACKWARD:
			if ((status = MetaSupGetPlaybackPosition(playConHandle, NULL, pAbsTime)) != META_SUCCESS)
			{
				return(status);
			}
			if (XI64GE(pAbsTime, &timeOffset))
			{
				XI64Sub(pAbsTime, pAbsTime, &timeOffset);
			}
			else
			{
				XI64SetLong(pAbsTime, 0, 0);
			}
			break;
		default:
			META_PRINT_FATAL_1( "MetaSupConvertTime: Invalid time origin %d!", timeOrigin);
			status = META_FAIL_INVALID_TIME;
	}

META_EXIT_POINT:

	return(status);
}
#endif

/******************************************************************************
*
* calcPacketAndTimeForConvertTime --
*
* It converts absolute time to packet and time
*
* INPUTS
*		playConHandle
*		absoluteTime		time to be converted
*
* OUTPUTS
*		pNewTime			converted time
*		pPacketNumber		converted packet
*		returns				META_SUCCESS / META_WARN_AFTER_END / META_WARN_BEFORE_BEGIN
*							if successful,
*							failure status otherwise
*
******************************************************************************/
static META_STATUS calcPacketAndTimeForConvertTime (META_CONTEXT		playConHandle,
													META_TIME			absoluteTime,
													META_TIME			*pNewTime,
													META_PACKET_NUM		*pPacketNumber)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("calcPacketAndTimeForConvertTime");
#endif

	META_STATUS				status;
	META_STATUS				tmpStatus;
	META_PACKET_NUM         pktNum;

	tmpStatus = META_SUCCESS;

	/*
		Get the offset which corresponds to the calculated time.
		If the time is before the first entry or after the last one,
		re-calculate the time with the appropriate received packet number.
	*/
	status = MetaIndexGetOffset(playConHandle, absoluteTime, &pktNum);
	META_GO(	(status == META_SUCCESS)
			||	(status == META_WARN_AFTER_END)
			||	(status == META_WARN_BEFORE_BEGIN));

	if ( (status == META_WARN_AFTER_END) || (status == META_WARN_BEFORE_BEGIN))
	{
		tmpStatus = status;

		status = MetaIndexGetTime(playConHandle, pktNum, &absoluteTime);
		META_GO(	(status == META_SUCCESS)
				||	(status == META_WARN_AFTER_END)
				||	(status == META_WARN_BEFORE_BEGIN));
	}

	if (pNewTime)
	{
		*pNewTime = absoluteTime;
	}

	if (pPacketNumber)
	{
		*pPacketNumber = pktNum;
	}

	if (tmpStatus != META_SUCCESS)
	{
		status = tmpStatus;
	}

META_EXIT_POINT:

	return(status);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaSupPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaSupPrintRecordStatus");

	META_STATUS					metaStatus;
	SUP_MASTER_CONTEXT		   *pMasterContext;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
		META_HEX64					hex64Buffer;
		META_HEX64					hex64Buffer2;
		UNUSED_ARGUMENT(hex64Buffer);
		UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_1( "%s", helloString);

	META_PRINT_DEBUG_1( "MetaSupPrRecStat: %u open record state notification functions.",
				  numRecordStateNotifyFunctions);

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

	META_PRINT_DEBUG_6( "MetaSupPrRecStat(M.con=0x%lx, P.con 0x%lx):rec=0x%x,play=%u,time=%s,pkt=%s",
				  masterConHandle,
				  masterConInfo.playConHandle,
				  pMasterContext->recordAttachCount,
				  pPlayContext->playAttachCount,
				  MetaUtlXi64ToHex(pPlayContext->currentTime, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer2));

	if ((metaStatus = MetaManRecordContextStat(masterConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaManRecordContextStat(%lu,%u) returned status %u.",
					  masterConHandle,
					  fullStat,
					  metaStatus);
	}

	return(META_SUCCESS);
}
#endif
#endif /*#ifndef META_NON_DEBUG*/

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaSupPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaSupPrintPlayStatus");

	META_STATUS					metaStatus;
	SUP_PLAY_CONTEXT		   *pPlayContext;
	PLAY_CONTEXT_INFO			playConInfo;
#ifndef META_NON_DEBUG
		META_HEX64					hex64Buffer;
		META_HEX64					hex64Buffer2;
		UNUSED_ARGUMENT(hex64Buffer);
		UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_1( "%s", helloString);

	META_PRINT_DEBUG_2( "MetaSupPrPlStat: %u play state notification, %u play notification functions.",
				  numPlayStateNotifyFunctions,
				  numActivePlayNotifyFunctions);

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

	META_PRINT_DEBUG_5( "MetaSupPrPlStat(P.con=0x%lx, M.con %lu):play=%u,time=%s,pkt=%s",
				  playConHandle,
				  playConInfo.masterConHandle,
				  pPlayContext->playAttachCount,
				  MetaUtlXi64ToHex(pPlayContext->currentTime, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer2));

	if ((metaStatus = MetaManPlayContextStat(playConHandle, fullStat)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "MetaManPlayContextStat(%lu,%u) returned status %u.",
					  playConHandle,
					  fullStat,
					  metaStatus);
	}

	return(META_SUCCESS);
}
#endif /*#ifndef META_NON_DEBUG*/

