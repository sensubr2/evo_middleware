/******************************************************************************
 *
 * meta_alm.c -- Meta Manager alarm utility source file
 *
 * This file contains alarm utility function used within the Meta Manager.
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
#ifndef META_NON_DEBUG
#define FILE_NAME			"$Workfile: Meta_alm.c $"
static const char *helloString		= FILE_NAME;
#endif

#include "nds/xstd.h"	   /* for bool */
#include "systemalarm.h"

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_sup.h"
#include "meta_stb.h"
#include "meta_alm.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_ALM_FILE_ID, "META_ALM");


/******************** TYPE DEFINITIONS ****************************************/



/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void flushTimer(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle);

static void mblockRefreshTimerCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle);

static META_STATUS getAlmHandleByMasterHandle(META_CONTEXT				masterConHandle,
											  SYSTEMALARM_ALARM_HANDLE **ppAlmHandle);
/******************** MODULE-LEVEL DATA ***************************************/


/* flush timer structure */

static SYSTEMALARM_ALARM_HANDLE	flushTimerHandle = SYSTEMALARM_HANDLE_ILLEGAL;

static SYSTEMALARM_ALARM_HANDLE	*ArrAlarmHandle;
static XULONG					*PMaxContexts;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaAlmInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaAlmInit");

	META_STATUS					metaStatus;

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d" ,metaStatus);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(SYSTEMALARM_ALARM_HANDLE)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d" ,metaStatus);

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaAlmSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaAlmSecondInit");

	META_STATUS 				metaStatus;

	/*	  Allocate and initialize the DetectContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(SYSTEMALARM_ALARM_HANDLE)), META_NULL_HANDLE, (void **) &ArrAlarmHandle);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

META_EXIT_POINT:
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaAlmStartFlushTimer(void)
{
	META_DEBUG_DEFINE_FUNC("MetaAlmStartFlushTimer");

	META_STATUS				metaStatus;
	SYSTEMALARM_ALARM_INFO	alarm_info;						/* Alarm content info */
	SYSTEM_STATUS			sysStatus;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_1("%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	alarm_info.is_absolute = false;
	alarm_info.alarm_data.rel_info.user_data = 0U; /* we do not need user data passed to the callback */
	alarm_info.alarm_data.rel_info.callback	= flushTimer;
	alarm_info.alarm_data.rel_info.is_repeating	= true;
	alarm_info.alarm_data.rel_info.timeout = (uint32_t)META_FLUSH_PERIOD / (*PMaxContexts);

	META_PRINT_DEBUG_1("MetaAlmStartFlushTimer: setting the flush timer - period = %d", alarm_info.alarm_data.rel_info.timeout);
	sysStatus = SYSTEMALARM_Set(&alarm_info, &flushTimerHandle);
	if( !SYSTEM_STATUS_IS_OK(sysStatus) )
	{
		META_PRINT_ERROR_1(
					"MetaAlmStartFlushTimer: failed call to SYSTEMALARM_Set, sysStatus=0x%x",
					sysStatus);
		metaStatus = META_FAILURE;
	}


	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaAlmCancelFlushTimer(void)
{
	META_DEBUG_DEFINE_FUNC("MetaAlmCancelFlushTimer");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			sysStatus;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_0("shutting down flush timer");
	sysStatus = SYSTEMALARM_Cancel(flushTimerHandle);

	if( !SYSTEM_STATUS_IS_OK(sysStatus) )
	{
		META_PRINT_WARN_1("failed call to SYSTEMALARM_Cancel, sysStatus=%#x", sysStatus);
		metaStatus = META_FAILURE;
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	MetaAlmShutdown(void)
{
	META_DEBUG_DEFINE_FUNC("MetaAlmShutdown");

	META_STATUS				metaStatus;

	if (flushTimerHandle != SYSTEMALARM_HANDLE_ILLEGAL)
	{
		metaStatus = MetaAlmCancelFlushTimer();
	}
	else
	{
		META_PRINT_WARN_0("MetaAlmCancelFlushTimer was not called since flushTimerHandle = SYSTEMALARM_HANDLE_ILLEGAL");
		metaStatus = META_FAIL_INVALID_VALUE;
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaAlmStartMblockRefreshTimer(META_CONTEXT	      masterConHandle,
					   XULONG             mblockTimeMilli,
					   XBOOL			  bRepeating)
{
	META_DEBUG_DEFINE_FUNC("MetaAlmStartMblockRefreshTimer");

	META_STATUS		metaStatus;
	SYSTEMALARM_ALARM_INFO	alarm_info;	/* Alarm content info */
	SYSTEM_STATUS		sysStatus;
	SYSTEMALARM_ALARM_HANDLE	*pAlmHandle;

	metaStatus = META_SUCCESS;


	metaStatus = getAlmHandleByMasterHandle(masterConHandle, &pAlmHandle);


	if (metaStatus == META_SUCCESS)
	{
	    /* save the master context handle, so that when the timer tick we can know
	       which connection to handle */
	    alarm_info.alarm_data.rel_info.user_data    = masterConHandle;
	    alarm_info.is_absolute                      = false;
	    alarm_info.alarm_data.rel_info.callback	= mblockRefreshTimerCallback;
	    /* at start append, the first timer might be shorter than the normal timer,
	       so don't repeat the timer */
		if (XFALSE == bRepeating)
		{
			alarm_info.alarm_data.rel_info.is_repeating = false;
		}
		else
		{
			alarm_info.alarm_data.rel_info.is_repeating = true;
		}
	    alarm_info.alarm_data.rel_info.timeout      = mblockTimeMilli;

	    META_PRINT_DEBUG_2(
			 "MetaAlmStartMblockRefreshTimer: set mblock refresh timer - context=%lu, period = %d",
			 masterConHandle,
			 alarm_info.alarm_data.rel_info.timeout);

	    sysStatus = SYSTEMALARM_Set(&alarm_info, pAlmHandle);
	    if( !SYSTEM_STATUS_IS_OK(sysStatus) )
	    {
		META_PRINT_ERROR_1(
			     "MetaAlmStartMblockRefreshTimer: failed call to SYSTEMALARM_Set, sysStatus=%#x",
			     sysStatus);
		metaStatus = META_FAILURE;
	    }
	}

	return (metaStatus);
}



/*===========================================================================*/
META_STATUS MetaAlmCancelMblockRefreshTimer(META_CONTEXT        masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaAlmCancelMblockRefreshTimer");

	META_STATUS		metaStatus;
	SYSTEM_STATUS		sysStatus;
	SYSTEMALARM_ALARM_HANDLE	*pAlmHandle;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_1(
		     "MetaAlmCancelMblockRefreshTimer: cancel mblock refresh timer - context=%lu",
		     masterConHandle);
	metaStatus = getAlmHandleByMasterHandle(masterConHandle, &pAlmHandle);

	if (META_SUCCESS == metaStatus)
	{
		if (SYSTEMALARM_HANDLE_ILLEGAL != (*pAlmHandle))
		{
			sysStatus = SYSTEMALARM_Cancel((*pAlmHandle));
			/*
				The first refresh timer after append is a non-repeating timer.
				There is a race condition in which by the time we get around to cancelling it
				during FREE, it has already expired and the call to Cancel it will fail.
				This is not an error.
			*/
			if( !SYSTEM_STATUS_IS_OK(sysStatus) )
			{
				META_PRINT_WARN_1(
						 "MetaAlmCancelMblockRefreshTimer: failed call to SYSTEMALARM_Cancel, sysStatus=%#x",
						 sysStatus);
				metaStatus = META_FAILURE;
			}
		}
		else
		{
			/* don't return error at this case, the alarm already canceled */
			META_PRINT_ERROR_0(
				 "MetaAlmCancelMblockRefreshTimer: timer handle invalid!");
		}
		*pAlmHandle = SYSTEMALARM_HANDLE_ILLEGAL;
	}

	return (metaStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/

/*---------------------------------------------------------------------------*/
/** @brief  check whether field contains all zeros
 *
 * This function calls MetaSupFlushTimer which is supposed to send a message
 * to the positioning task.
 *
 *	 @param[in] alarmTag : timer handle.
 *
 *   @return XSTATUS_OK
 */
/*---------------------------------------------------------------------------*/
static void flushTimer(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
	/* We don't need the function's return value, so we ignore it */
	/*lint -save -e534 */
	MetaSupFlushTimer();
	/*lint +e534 */
}

/*---------------------------------------------------------------------------*/
/** @brief Timer Callback for Mblock Refresh
 *
 * This function calls MetaSupMblockRefreshTimer which is supposed to send a message
 * to the positioning task.
 *
 *	 @param[in] handle : timer handle.
 *	 @param[in] user_data_handle : user data that was given to the alarm.
 *
 *   @return XSTATUS_OK
 */
/*---------------------------------------------------------------------------*/
static void mblockRefreshTimerCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
	META_DEBUG_DEFINE_FUNC("mblockRefreshTimerCallback");

	META_PRINT_DEBUG_1(
		"mblockRefreshTimerCallback was called with handle=#%x",
		user_data_handle);

	/* We don't need the function's return value, so we ignore it */
	/*lint -save -e534 */
	MetaSupMblockRefreshTimerTick((XULONG)user_data_handle);
	/*lint +e534 */
	return;
}



/******************************************************************************
*
* getAlmHandleByMasterHandle -- get pointer to a alarm handle
*
* This function returns a pointer to a alarm HAndle, after checking that
* the Master Context Handle is valid.
*
* INPUTS
*		masterConHandle		Context number
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*						failure status if an error occurred
*		ppAlmHandle			-> Alarm Handle if successful
*
*
******************************************************************************/
static META_STATUS getAlmHandleByMasterHandle(META_CONTEXT				 masterConHandle,
											  SYSTEMALARM_ALARM_HANDLE   **ppAlmHandle)
{
	META_DEBUG_DEFINE_FUNC("getAlmHandleByMasterHandle");

	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	Get the Master Context's Offset, returning failure if the Handle is not in the
	array.
	*/
	status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);

	if (META_SUCCESS != status)
	{
		*ppAlmHandle = NULL;
		META_PRINT_ERROR_1(
			"getAlmMasterContext: Failed to get Master Descriptor masterConHandle=0x%lx!",
			masterConHandle);
	}
	else
	{
		*ppAlmHandle = &ArrAlarmHandle[contextOff];
	}

	return(status);
}
