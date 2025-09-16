/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This class implements the high level algorithms
  of the CM and manages the conflicts homogenous collection façade.
  Most calls are delegated to the conflict object - after retrieving the
  object from its handle, a matching call prefixed with CONFLICT_ is called.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "cm_api.h"
#include "array_list.h"
#include "conflict_session.h" /* For initialization */
#include "conflict.h"
#include "watcher.h"
#include "fw_configurator_funcs.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
static CONFLICT_FACTORY	*p_factories [MAX_CONFLICT_FACTORIES];
static int actual_factories = 0; /* The number of actual factories */

/* Conflicts container. Holds pointers to abstract conflicts, which enables
   to view the conflicts as a homogenous collection */
static ARRAY_LIST conflicts;
AL_PRE_INIT_MACRO(CONFLICT*, MAX_CONFLICTS, conflicts_buffer)

/* max length of the string info for conflict handles prints */
#define STRING_INFO_MAX_LEN  (150)

XDEBUG_DEFINE_FILE("cm_api.c", RCM)
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

static  WATCHER_ID      watcher_id;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS ConflictHandleToPtr (
		_in_			XRCM_CONFLICT_HANDLE			handle,
		_out_			CONFLICT						**p_conflict);

PRVFUNC	XSTATUS WatcherCallback(
								_in_	XRCM_JOB_HANDLE		job_handle);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC XSTATUS CM_Init (void)
{
	XDEBUG_DEFINE_FUNC(CM_Init)

	XSTATUS			stat = X_OK;

	AL_INIT_MACRO(conflicts, CONFLICT*, MAX_CONFLICTS, conflicts_buffer);
	SESSION_Init();

	if(XTRUE == FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING))
	{
		/* Init the watcher */
		stat = WATCHER_Create(FF_TIME_PERIOD, &watcher_id);
		XERR_OK_AB(stat);
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
		WATCHER_RegisterClient(watcher_id, WatcherCallback);
		XERR_OK_AB(stat);
#endif 		
	}

	XDEBUG_EXIT_POINT;

	return X_OK;
}

/*===========================================================================*/


#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS CM_Register (void)
{
	XDEBUG_DEFINE_FUNC(CM_Register)

	/* This function is called only when we enter into PVR mode */
	WATCHER_RegisterClient(watcher_id, WatcherCallback);

	return X_OK;
}
#endif 



/*===========================================================================*/
PUBFUNC XSTATUS CM_Term (void)
{
    XDEBUG_DEFINE_FUNC(CM_Term)

    WATCHER_UnRegisterClient(watcher_id);
	
	/* Since this function is now called when reverting from PVR mode to live mode - the next line is commented out,
	because it was relevant only for a total termination of RCM */
#ifdef RCM_CUNIT_TESTS
	actual_factories = 0; 
#endif /*RCM_CUNIT_TESTS*/
    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_GetConflict (
		_in_			CONFLICT_INFO					*p_conflict_info,
		_in_			XCLIENT_ID						client,
		_out_			XRCM_CONFLICT_HANDLE			*p_conflict_handle)
{
	XDEBUG_DEFINE_FUNC(CM_GetConflict)

#ifdef RCM_PATCHES
    /* calling XRCM_GetConflictHandle before RCM initialization causes to return
     *  garbage stat value, TBD: RCM should NOT_INITIALIZED stat */
    XSTATUS stat = X_OK;
#endif
	/* index for iterating over conflict factories */
	int i;

	/* for iterating open conflicts */
	AL_ITERATOR			*p_itr = XNULL;

	XDEBUG_ASSERT(p_conflict_handle && p_conflict_info);

	/* Safe init */
	*p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

    /* ask each conflict factory if this GetConflict info is relevant for it */
	for (i = 0; i < actual_factories &&
		*p_conflict_handle == XRCM_CONFLICT_HANDLE_ILLEGAL ;
		++i)
	{
		stat = CF_GetConflict(
			p_factories[i], p_conflict_info, client, p_conflict_handle);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	if(p_itr)
	{
		stat = AL_CloseIterator(p_itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if(stat != X_OK)
	{
		*p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	}

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	XDEBUG_LOW_REPORT_1(0u, "Returning conflict handle %d", *p_conflict_handle);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_GetConflictInfo(
	_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
	_out_	CONFLICT_INFO				*p_info)
{
	XDEBUG_DEFINE_FUNC(CM_GetConflictInfo)

	XSTATUS		stat = X_OK;
	CONFLICT	*p_conflict = XNULL;

	XDEBUG_ASSERT(p_info);

	/* Get conflict object */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);
	XDEBUG_ASSERT(p_conflict);

	/* extract the info from the conflict */
	stat = CONFLICT_GetInfo(p_conflict, p_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_Notify(_in_out_ EXTENDED_CONFLICT_INFO *p_conflict_info)
{
	XDEBUG_DEFINE_FUNC(CM_Notify)

	XSTATUS stat = X_OK;
	/* index for factories */
	int		i;
	/* variables for iterating open conflicts */
	CONFLICT			*p_conflict = XNULL;
	AL_ITERATOR			*p_itr = XNULL;
	ARRAY_LIST_HANDLE	current_handle = AL_ILLEGAL_HANDLE;

	XDEBUG_LOW_REPORT_0 (0u, "EXTER");

	/* update all opened conflicts */
	stat = AL_GetIterator(&conflicts, &p_itr);
	XERR_AB(stat == X_OK && p_itr);

	do{
		/* variables iteration init */
		p_conflict = XNULL;

		stat = AL_Iterator_GetNext(p_itr, &current_handle);
		XERR_OK_AB(stat);

		if(current_handle != AL_ILLEGAL_HANDLE)
		{
			/* get the conflict object */
			stat = ConflictHandleToPtr(current_handle, &p_conflict);
			XERR_OK_GO(stat);

			XDEBUG_ASSERT(p_conflict);

			/* update the conflict */
			stat = CONFLICT_Update(p_conflict, p_conflict_info);
			XERR_OK_AB(stat);
		}
	}while(current_handle != AL_ILLEGAL_HANDLE);

	for(i = 0 ; i < actual_factories ; ++i)
	{
		/* call factory to open new conflicts if required and close expired
		conflicts */
		stat = CF_Notify(p_factories[i], p_conflict_info);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	if(p_itr)
	{
		stat = AL_CloseIterator(p_itr);
		XDEBUG_ASSERT(stat == X_OK);

	}

	XDEBUG_LOW_REPORT_0 (0u, "EXIT");

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_ReleaseConflictHandle(
		_in_			XCLIENT_ID						client,
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle)
{
	XDEBUG_DEFINE_FUNC(CM_ReleaseConflictHandle)

	XSTATUS stat = X_OK;
	/* ptr to removed conflict */
	CONFLICT *p_conflict = XNULL;
	/* Denote whether conflict was actually destroyed */
	XBOOL				to_unregister = XFALSE;
	CONFLICT_FACTORY	*p_factory = XNULL;

	XDEBUG_LOW_REPORT_1(0u, "Releasing conflict %d", conflict_handle);

	/* Get conflict to be removed */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	/* if failes the conflict was already released and only considered
	an error (no reason to abort) */
	XERR_OK_GO(stat);

	stat = CONFLICT_Release(p_conflict, client, &to_unregister);
	XERR_OK_AB(stat);

	if ( to_unregister == XTRUE )
	{
		/* Remove conflict from container */
		stat = CM_UnRegisterConflict(conflict_handle);
		XERR_OK_AB(stat);

        /* notify the conflict's factory about the unregistration */
		stat = CONFLICT_GetFactory(p_conflict, &p_factory);
		XERR_OK_AB(stat);

		stat = CF_ConflictUnregistered(p_factory, p_conflict);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_IsResolved(
	_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
	_out_		XBOOL						*p_is_resolved )
{
	XDEBUG_DEFINE_FUNC(CM_IsResolved)

	XSTATUS		stat = X_OK;
	CONFLICT	*p_conflict = XNULL;

	XDEBUG_ASSERT(p_is_resolved);

	/* return value init */
	*p_is_resolved = XFALSE;

	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_IsResolved(p_conflict, p_is_resolved);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_BeginConflictSession (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XCLIENT_ID						client,
		_out_			XRCM_SESSION_HANDLE				*p_session_handle)
{
	XDEBUG_DEFINE_FUNC(CM_BeginConflictSession)
	XSTATUS stat = X_OK;

	CONFLICT *p_conflict = XNULL; /* ptr to removed conflict */

	XDEBUG_LOW_REPORT_1(0u, "conflict handle", conflict_handle);

	/* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	/* Create session */
	stat = CONFLICT_BeginConflictSession(p_conflict, client, p_session_handle);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_EndConflictSession (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XCLIENT_ID						client,
		_in_			XRCM_SESSION_HANDLE				session_handle)
{
	XDEBUG_DEFINE_FUNC(CM_EndConflictSession)
	XSTATUS stat = X_OK;

	CONFLICT *p_conflict = XNULL; /* ptr to removed conflict */

	XDEBUG_LOW_REPORT_2(0u, "conflict handle %d session handle %d",
		conflict_handle, session_handle);

	/* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_EndConflictSession (p_conflict, client, session_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_OpenQuery (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XRCM_SESSION_HANDLE				session_handle,
		_in_			XRCM_QUERY_TYPE					type,
		_in_			XBOOL							consider_resolution,
		_in_			XRCM_QUERY_PARAMETERS*		query_parameters,
		_out_			XRCM_QUERY_HANDLE				*p_query_handle)
{
    XDEBUG_DEFINE_FUNC(CM_OpenQuery)

    XSTATUS stat = X_OK;
    CONFLICT *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_4(0u, "conflict handle %d session handle %d type %d consider_resolution %d",
		conflict_handle, session_handle, type, consider_resolution);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_OpenQuery (p_conflict, session_handle, type, consider_resolution, query_parameters, p_query_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_CloseQuery (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XRCM_SESSION_HANDLE				session_handle,
		_in_			XRCM_QUERY_HANDLE				query_handle)
{
    XDEBUG_DEFINE_FUNC(CM_CloseQuery)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_3(0u, "conflict handle %d session handle %d query handle %d",
		conflict_handle, session_handle, query_handle);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_CloseQuery (p_conflict, session_handle, query_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetNextSets (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_		int									max_sets,
		_out_		XRCM_JOB_SET						jobs[],
		_out_		int									*p_num_sets)
{
    XDEBUG_DEFINE_FUNC(CM_QueryGetNextSets)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_4(0u, "conflict handle %d session handle %d query handle %d max sets %d",
		conflict_handle, session_handle, query_handle, max_sets);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_QueryGetNextSets (p_conflict, session_handle, query_handle,
		max_sets, jobs, p_num_sets);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetPrevSets (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_		int									max_sets,
		_out_		XRCM_JOB_SET						jobs[],
		_out_		int									*p_num_sets)
{
    XDEBUG_DEFINE_FUNC(CM_QueryGetPrevSets)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_4(0u, "conflict handle %d session handle %d query handle %d max sets %d",
		conflict_handle, session_handle, query_handle, max_sets);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_QueryGetPrevSets (p_conflict, session_handle, query_handle,
		max_sets, jobs, p_num_sets);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetNextJobs (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_out_	XRCM_JOB_SET						*p_jobs)
{
    XDEBUG_DEFINE_FUNC(CM_QueryGetNextJobs)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_4(0u, "conflict handle %d session handle %d query handle %d p_jobs size %d",
		conflict_handle, session_handle, query_handle, p_jobs->max_jobs);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_QueryGetNextJobs (p_conflict, session_handle, query_handle, p_jobs);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetPrevJobs (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_out_	XRCM_JOB_SET						*p_jobs)
{
    XDEBUG_DEFINE_FUNC(CM_QueryGetPrevJobs)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_4(0u, "conflict handle %d session handle %d query handle %d p_jobs size %d",
		conflict_handle, session_handle, query_handle, p_jobs->max_jobs);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_QueryGetPrevJobs (p_conflict, session_handle, query_handle, p_jobs);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC	XSTATUS CM_QueryGetNumSets (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_out_		int									*p_num_sets)
{
    XDEBUG_DEFINE_FUNC(CM_QueryGetNumSets)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_3(0u, "conflict handle %d session handle %d query handle %d num sets %d",
		conflict_handle, session_handle, query_handle);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_QueryGetNumSets (p_conflict, session_handle, query_handle, p_num_sets);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetNumJobs (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_		int									set_index,
		_out_		int									*p_num_jobs)
{
    XDEBUG_DEFINE_FUNC(CM_QueryGetNumJobs)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_4(0u, "conflict handle %d session handle %d query handle %d set index %d",
		conflict_handle, session_handle, query_handle, set_index);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_QueryGetNumJobs
		(p_conflict, session_handle, query_handle, set_index, p_num_jobs);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_UpdateResolution(
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_JOB_HANDLE						job,
		_in_		RESOLUTION_ACTION					action,
		_in_		CONFLICT_CANCEL_INFO					*p_info)
{
    XDEBUG_DEFINE_FUNC(CM_UpdateResolution)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_4(0u, "conflict handle %d session handle %d job %d action %d",
		conflict_handle, session_handle, job, action);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_UpdateResolution (p_conflict, session_handle, job, action, p_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_ResetResolution (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle)
{
    XDEBUG_DEFINE_FUNC(CM_CloseQuery)

    XSTATUS     stat = X_OK;
    CONFLICT    *p_conflict = XNULL; /* ptr to the conflict object */

	XDEBUG_LOW_REPORT_2(0u, "conflict handle %d session handle %d",
		conflict_handle, session_handle);

    /* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_ResetResolution (p_conflict, session_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_CommitResolution (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XBOOL								only_if_resolved,
		_out_		XBOOL								*p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(CM_CommitResolution)
	XSTATUS stat = X_OK;

	CONFLICT *p_conflict = XNULL; /* ptr to conflict that matches handle */

	XDEBUG_LOW_REPORT_3(0u, "conf handle %d, session_handle %d only if resolved %d",
		conflict_handle, session_handle, only_if_resolved);

	/* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_CommitResolution(p_conflict, session_handle,
		only_if_resolved, p_is_resolved);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1(0u, "is resolved %d", *p_is_resolved);

	XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_TestResolution (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_out_		XBOOL								*p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(CM_TestResolution)
	XSTATUS stat = X_OK;

	CONFLICT *p_conflict = XNULL; /* ptr to conflict that matches handle */

	/* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

	stat = CONFLICT_TestResolution(p_conflict, session_handle,
		p_is_resolved);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1(0u, "is resolved %d", *p_is_resolved);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_ResolutionIsJobCancelled (
                            _in_    XRCM_CONFLICT_HANDLE    conflict_handle,
                            _in_    XRCM_SESSION_HANDLE     session_handle,
                            _in_    XRCM_JOB_HANDLE         job,
                            _out_   XBOOL                   *p_is_cancelled)
{
    XDEBUG_DEFINE_FUNC(CM_ResolutionIsJobCancelled)
	XSTATUS stat = X_OK;

	CONFLICT *p_conflict = XNULL; /* ptr to conflict that matches handle */

	/* Get conflict from handle */
	stat = ConflictHandleToPtr(conflict_handle, &p_conflict);
	XERR_OK_GO(stat);

    stat = CONFLICT_IsJobInResolution(
		p_conflict, session_handle, job, p_is_cancelled);
	XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "is cancelled %d", *p_is_cancelled);

	XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


PUBFUNC XSTATUS CM_AddConcreteFactory (
		_in_		CONFLICT_FACTORY					*p_concrete_factory)
{
	XDEBUG_DEFINE_FUNC(CM_AddConcreteFactory)

	XSTATUS stat = X_OK;

	/* Make sure there's room for this factory */
	if (actual_factories == MAX_CONFLICT_FACTORIES)
	{
		XDEBUG_ASSERT_ZERO("There's no room for factory");
		XERR_RAISE(stat, X_ERROR);
	}

	p_factories[actual_factories] = p_concrete_factory;
	actual_factories++;

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_RegisterConflict(
	_in_	CONFLICT				*p_conflict,
	_out_	XRCM_CONFLICT_HANDLE	*p_conf_handle)
{
	XDEBUG_DEFINE_FUNC(CM_RegisterConflict)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict && p_conf_handle);

	/* return value init */
	*p_conf_handle = AL_ILLEGAL_HANDLE;

	stat = AL_AddElem(&conflicts, &p_conflict, p_conf_handle);
	XERR_AB(stat == X_OK && *p_conf_handle != AL_ILLEGAL_HANDLE);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_UnRegisterConflict(_in_ XRCM_CONFLICT_HANDLE	conf_handle)
{
	XDEBUG_DEFINE_FUNC(CM_UnRegisterConflict)

	XSTATUS				stat = X_OK;
	
	stat = AL_RemoveElem(&conflicts, conf_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CM_CloseAllOpenConflicts(_in_	XCLIENT_ID		client_id)
{
	XDEBUG_DEFINE_FUNC(CM_CloseAllOpenConflicts)

	XSTATUS stat = X_OK;
	XSTATUS	itr_stat = X_ERROR;

	/* variables for iterating open conflicts */
	AL_ITERATOR			*p_itr = XNULL;
	ARRAY_LIST_HANDLE	current_handle = AL_ILLEGAL_HANDLE;

	/* Release handle for client_id for all opened conflicts */
	itr_stat = AL_GetIterator(&conflicts, &p_itr);
	stat = itr_stat;
	XERR_AB(stat == X_OK && p_itr);

	do{
		stat = AL_Iterator_GetNext(p_itr, &current_handle);
		XERR_OK_AB(stat);

		if(current_handle != AL_ILLEGAL_HANDLE)
		{
			/* Release the conflict handle */
			stat = CM_ReleaseConflictHandle (client_id, current_handle);
			XERR_OK_AB(stat);
		}
	} while (current_handle != AL_ILLEGAL_HANDLE);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = AL_CloseIterator(p_itr);
		stat = (itr_stat == X_OK) ? stat : itr_stat; 
	}

	return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*===========================================================================*/
PUBFUNC XSTATUS CM_PrintAllOpenConflicts(void)
{
	XDEBUG_DEFINE_FUNC(CM_PrintAllOpenConflicts)

	XSTATUS		stat = X_OK;
	XSTATUS		itr_stat = X_ERROR;
	CONFLICT	*p_conflict = XNULL;
	static char	print_str[STRING_INFO_MAX_LEN];

	/* variables for iterating open conflicts */
	AL_ITERATOR			*p_itr = XNULL;
	ARRAY_LIST_HANDLE	current_handle = AL_ILLEGAL_HANDLE;

	/* iterator on all opened conflicts */
	itr_stat = AL_GetIterator(&conflicts, &p_itr);
	stat = itr_stat;
	XERR_AB(stat == X_OK && p_itr);

	do{
		stat = AL_Iterator_GetNext(p_itr, &current_handle);
		XERR_OK_AB(stat);

		if(current_handle != AL_ILLEGAL_HANDLE)
		{
			/* get the conflict object */
			stat = ConflictHandleToPtr(current_handle, &p_conflict);
			XERR_OK_GO(stat);

			XDEBUG_ASSERT(p_conflict);

			stat = CONFLICT_GetStringInfo(p_conflict, print_str);
			XERR_OK_GO(stat);

#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
			printf("0000 ^00000000 !LO	-%-4s <F:%s P:%s L:%d >%s\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, print_str);
#else
			XDEBUG_LOW_REPORT_0(0u, print_str);
#endif
			


		}
	} while (current_handle != AL_ILLEGAL_HANDLE);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = AL_CloseIterator(p_itr);
		stat = (itr_stat == X_OK) ? stat : itr_stat; 
	}

	return stat;
}
#endif


/*****************************************************************************/
/* Private functions implementation */

PRVFUNC XSTATUS ConflictHandleToPtr (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_out_			CONFLICT						**p_conflict)
{
	XDEBUG_DEFINE_FUNC(ConflictHandleToPtr)
	XSTATUS stat = X_OK;
	void	*p_AL_elem_addr;

	/* Safe init */
	*p_conflict = XNULL;

	/* Get conflict */
	stat = AL_GET_ELEM(&conflicts, conflict_handle, &p_AL_elem_addr);
	XERR_OK_GO(stat);

	*p_conflict = *((CONFLICT**)p_AL_elem_addr);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS WatcherCallback(
								_in_	XRCM_JOB_HANDLE		job_handle)
/*!<
  \Description:
  \Parameters:
      \- job_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WatcherCallback)
	XSTATUS stat = X_OK;

	EXTENDED_CONFLICT_INFO		info;
	
	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = job_handle;

	info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_WATCHER;
    info.coordinator_info.job_handle = job_handle;
	stat = CM_Notify(&info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}
