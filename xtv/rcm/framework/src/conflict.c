/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: The file is a wrapper for calling Conflict
  callbacks.


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "cm_api.h"
#include "conflict.h"
#include "conflict_private.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("conflict.c", RCM)

#define CONFLICT_VALIDATE_VIRTUAL_FUNCTION(p_conf, func_name, stat) \
	if(!(p_conf->p_virtual_table->func_name)){ \
	XDEBUG_ASSERT_ZERO("function not defined"); \
	XERR_RAISE(stat, X_ERROR);}

#define CONFLICT_CALL_VIRTUAL_FUNCTION(p_conf, func, stat)	\
	CONFLICT_VALIDATE_VIRTUAL_FUNCTION(p_conf, func, stat)\
	stat = p_conf->p_virtual_table->func

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Construct(
	_in_	CONFLICT					*p_conflict,
	_in_	CONFLICT_CONSTRUCTION_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_Construct)

	XSTATUS stat = X_OK;
	int		i;

	XDEBUG_ASSERT(p_conflict && p_info);

	/* init of conflict's fields */
	p_conflict->external_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    p_conflict->sessions_num = 0;
	p_conflict->num_of_cycles = 0;
	for(i = 0 ; i < MAX_CONF_SESSIONS ; ++i)
	{
		p_conflict->sessions[i] = AL_ILLEGAL_HANDLE;
	}

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, construct, stat)(p_conflict, p_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Destruct(_in_ CONFLICT *p_conflict)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_Destruct)

	XSTATUS stat = X_OK;
	int i = 0; /* Loop variable */
	XCLIENT_ID session_resolver = XCLIENT_ILLEGAL_ID;

	XDEBUG_ASSERT(p_conflict);

	if(p_conflict->external_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		XDEBUG_ASSERT_ZERO("conflict still registered in CM");
		XERR_RAISE(stat, X_ERROR);
	}

	/* Cleanup any opened sessions */
	for (i = 0; i < MAX_CONF_SESSIONS; ++i)
	{
		if (p_conflict->sessions[i] != AL_ILLEGAL_HANDLE)
		{
            stat = SESSION_GetSessionResolver(
                    p_conflict->sessions[i], &session_resolver);
			XERR_OK_AB(stat);

			/* Remove session */
			stat = SESSION_Destroy(p_conflict->sessions[i], session_resolver);
			XERR_OK_AB(stat);
			
			--(p_conflict->sessions_num);
			XDEBUG_WARNING_2(0u, "destroying an existing session 0x%x upon conflict 0x%x destruction", 
				p_conflict->sessions[i], p_conflict->external_handle);
		}
	} /* for loop over conflict sessions */

	p_conflict->num_of_cycles = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, destruct, stat)(p_conflict);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Update(
	_in_		CONFLICT				*p_conflict,
	_in_out_	EXTENDED_CONFLICT_INFO	*p_update_info)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_Update)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict && p_update_info);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, update, stat)(p_conflict, p_update_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_IsResolved (
	_in_	CONFLICT	*p_conflict,
	_out_	XBOOL		*p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_IsResolved)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict && p_is_resolved);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, is_resolved, stat)(p_conflict, p_is_resolved);

	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetInfo (
	_in_	CONFLICT			*p_conflict,
	_out_	CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_GetInfo)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict && p_info);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, get_info, stat)(p_conflict, p_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetStringInfo (
										_in_	CONFLICT		*p_conflict,
										_out_	char			*string_info)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_GetStringInfo)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict && string_info);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, get_string_info, stat)(p_conflict, string_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_IsOpen(
	_in_	CONFLICT				*p_conflict,
	_out_	XBOOL					*p_is_open)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_IsOpen)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict && p_is_open);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, is_open, stat)(p_conflict, p_is_open);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_InitQuery (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE         type,
        _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
        _in_		XRCM_SESSION_HANDLE     session_handle,
        _in_		XRCM_QUERY_HANDLE       query_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_InitQuery)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT( (E_XRCM_QUERY_TYPE_UNDEF < type) &&
				   (type < E_XRCM_QUERY_TYPE_LAST) );
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_init, stat)(p_conflict, type, query_parameters,session_handle, query_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_TermQuery (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_TermQuery)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_term, stat)(p_conflict, query_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_CommitResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XBOOL					only_if_resolved,
		_out_		XBOOL					*p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_CommitResolution)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_is_resolved != XNULL);

	/* Safe init */
	*p_is_resolved = XFALSE;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, commit_resolution, stat)(p_conflict,
		session_handle, only_if_resolved, p_is_resolved);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_TestResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_out_		XBOOL					*p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_TestResolution)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_is_resolved != XNULL);

	/* Safe init */
	*p_is_resolved = XFALSE;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, test_resolution, stat)(p_conflict, session_handle,
		p_is_resolved);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_IsJobInResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
        _in_        XRCM_JOB_HANDLE         job,
        _out_       XBOOL                   *p_is_cancelled)
{
    XDEBUG_DEFINE_FUNC(CONFLICT_IsInResolution)
	XSTATUS stat = X_OK;
	int		i;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
    XDEBUG_ASSERT(p_is_cancelled != XNULL);

	/* Safe init */
    *p_is_cancelled = XFALSE;

	for(i = 0 ; i < MAX_CONF_SESSIONS ; ++i)
	{
		if(p_conflict->sessions[i] == session_handle)
		{
			SESSION_IsJobInResolution(session_handle, job, p_is_cancelled);
			XERR_OK_AB(stat);
			break;
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_is_cancelled = XFALSE;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_GetResolutionBuffer)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(p_resolution != XNULL);

	/* Safe init */
	p_resolution->num_items = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, get_resolution_buffer, stat)(p_conflict,
		p_resolution);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ReleaseResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_in_		RESOLUTION				*p_resolution)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_ReleaseResolutionBuffer)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(p_resolution != XNULL);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, release_resolution_buffer, stat)(p_conflict,
		p_resolution);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_BeginConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_out_		XRCM_SESSION_HANDLE		*p_session_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_BeginConflictSession)
	XSTATUS stat = X_ERROR;
	/* Loop variable for free spot detection */
	int		i;
	XBOOL	can_open = XTRUE;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(client != XCLIENT_ILLEGAL_ID);
	XDEBUG_ASSERT(p_session_handle != XNULL);

	/* Safe init */
	*p_session_handle = XRCM_SESSION_HANDLE_ILLEGAL;

	if(p_conflict->p_virtual_table->can_open_session)
	{
		stat = p_conflict->p_virtual_table->can_open_session(
			p_conflict, client, &can_open);
	}

	if(can_open)
	{
		if(p_conflict->sessions_num == MAX_CONF_SESSIONS)
		{
			XDEBUG_ASSERT_ZERO("not a free spot for new session");
			XERR_RAISE(stat, X_ERROR);
		}

		/* find a free spot in the conflict's sessions collection */
		for (i = 0; i  < MAX_CONF_SESSIONS; ++i)
		{
			if (p_conflict->sessions[i] == AL_ILLEGAL_HANDLE)
			{
				/* Create session */
				stat = SESSION_Create(p_conflict, client, p_session_handle);
				XERR_AB(stat == X_OK);
				XDEBUG_HIGH_REPORT_1(0u, "Created session %d", *p_session_handle);

				/* Update the conflict with the new session handle */
				p_conflict->sessions[i] = *p_session_handle;

				++(p_conflict->sessions_num);

				break;
			}
		}

		if(i == MAX_CONF_SESSIONS)
		{
			XDEBUG_ASSERT_ZERO("not found an empty slot");
			XERR_RAISE(stat, X_ERROR);
		}
	}
	else
	{
		/* it is cosidered an error */
		XDEBUG_ASSERT_ZERO("session opening not permitted");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_session_handle = XRCM_SESSION_HANDLE_ILLEGAL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_EndConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_in_		XRCM_SESSION_HANDLE		session_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_EndConflictSession)

	XSTATUS stat = X_ERROR;
	int		i;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(client != XCLIENT_ILLEGAL_ID);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);

	/* Remove session from this conflict's sessions */
	for (i = 0; i < MAX_CONF_SESSIONS; ++i)
	{
		if (p_conflict->sessions[i] == session_handle)
		{
			/* first try to destroy the session, if fails, it must not be
			removed from conflict's list */
			stat = SESSION_Destroy(session_handle, client);
			XERR_AB(stat == X_OK);

			/* Remove session reference from conflict object */
			p_conflict->sessions[i] = AL_ILLEGAL_HANDLE;

			--(p_conflict->sessions_num);

			break;
		}
	}

	if (i == MAX_CONF_SESSIONS)
	{
		XDEBUG_ASSERT_ZERO("Session was not found in conflict");
		XERR_RAISE(stat, X_ERROR); /* for non-debug versions */
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_OpenQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_TYPE			type,
		_in_		XBOOL					consider_resolution,
		_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
		_out_		XRCM_QUERY_HANDLE		*p_query_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_OpenQuery)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_LOW_REPORT_1(0u, "query type = %d", type);
	XDEBUG_ASSERT( (E_XRCM_QUERY_TYPE_UNDEF < type) && (type < E_XRCM_QUERY_TYPE_LAST) );
	XDEBUG_ASSERT(p_query_handle != XNULL);

	/* Safe init */
	*p_query_handle = XRCM_QUERY_HANDLE_ILLEGAL;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, open_query, stat)(p_conflict,
		session_handle, type, consider_resolution, query_parameters,p_query_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_CloseQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_CloseQuery)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, close_query, stat)(p_conflict, 
		session_handle, query_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetNextSets (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						max_sets,
		_out_		XRCM_JOB_SET			jobs[],
		_out_		int						*p_num_sets)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_QueryGetNextSets)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(max_sets >= 0);
	XDEBUG_ASSERT(jobs != XNULL);
	XDEBUG_ASSERT(p_num_sets != XNULL);

	/* Safe init */
	jobs->actual_num_jobs = 0;
	*p_num_sets = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_get_next_sets, stat)(p_conflict, 
		session_handle, query_handle, max_sets, jobs, p_num_sets);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetPrevSets (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						max_sets,
		_out_		XRCM_JOB_SET			jobs[],
		_out_		int						*p_num_sets)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_QueryGetPrevSets)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(max_sets >= 0);
	XDEBUG_ASSERT(jobs != XNULL);
	XDEBUG_ASSERT(p_num_sets != XNULL);

	/* Safe init */
	jobs->actual_num_jobs = 0;
	*p_num_sets = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_get_prev_sets, stat)(p_conflict, 
		session_handle, query_handle, max_sets, jobs, p_num_sets);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetNextJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_QueryGetNextJobs)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_jobs != XNULL);
	XDEBUG_ASSERT(p_jobs->max_jobs > 0);

	/* Safe init */
	p_jobs->actual_num_jobs = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_get_next_jobs, stat)(p_conflict,
		session_handle, query_handle, p_jobs);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetPrevJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_QueryGetPrevJobs)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_jobs != XNULL);
	XDEBUG_ASSERT(p_jobs->max_jobs > 0);

	/* Safe init */
	p_jobs->actual_num_jobs = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_get_prev_jobs, stat)(p_conflict, 
		session_handle, query_handle, p_jobs);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC	XSTATUS CONFLICT_QueryGetNumSets (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_out_		int						*p_num_sets)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_QueryGetNumSets)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_num_sets != XNULL);

	/* Safe init */
	*p_num_sets = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_get_num_sets, stat)(p_conflict,
		session_handle, query_handle, p_num_sets);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetNumJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						set_index,
		_out_		int						*p_num_jobs)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_QueryGetNumJobs)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(set_index >= 0);
	XDEBUG_ASSERT(p_num_jobs != XNULL);

	/* Safe init */
	*p_num_jobs = 0;

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, query_get_num_jobs, stat)(p_conflict, 
		session_handle, query_handle, set_index, p_num_jobs);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_UpdateResolution(
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_JOB_HANDLE			job,
		_in_		RESOLUTION_ACTION		action,
		_in_		CONFLICT_CANCEL_INFO		*p_info)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_UpdateResolution)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(job != XRCM_JOB_HANDLE_ILLEGAL);
	XDEBUG_ASSERT( (E_RESOLUTION_ACTION_UNDEF < action) && (action < E_RESOLUTION_ACTION_LAST) );
	XDEBUG_ASSERT(p_info != XNULL);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, update_resolution, stat)(p_conflict, 
		session_handle, job, action, p_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ResetResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_ResetResolution)
	XSTATUS stat = X_ERROR;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, reset_resolution, stat)(p_conflict, session_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_RegisterInCM(_in_ CONFLICT *p_conflict)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_RegisterInCM)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict != XNULL);

	if(p_conflict->external_handle == XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		stat = CM_RegisterConflict(p_conflict, &p_conflict->external_handle);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_conflict->external_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_UnRegisterFromCM(_in_ CONFLICT *p_conflict)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_UnRegisterFromCM)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict != XNULL);

	if(p_conflict->external_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
	{
		stat = CM_UnRegisterConflict(p_conflict->external_handle);
		XERR_OK_AB(stat);
		p_conflict->external_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetExternalHandle(
		_in_		CONFLICT				*p_conflict,
		_out_		XRCM_CONFLICT_HANDLE	*p_handle)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_GetHandle)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(p_handle != XNULL);

	*p_handle = p_conflict->external_handle;

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetFactory (
		_in_		CONFLICT				*p_conflict,
		_out_		CONFLICT_FACTORY		**p_conflict_factory_addr)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_GetFactory)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(p_conflict_factory_addr != XNULL);

	*p_conflict_factory_addr = p_conflict->p_factory;

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Release (
	_in_	CONFLICT	*p_conflict,
	_in_	XCLIENT_ID	client,
	_out_	XBOOL		*p_unregister)
{
	XDEBUG_DEFINE_FUNC(CONFLICT_Release)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict && p_unregister);

	CONFLICT_CALL_VIRTUAL_FUNCTION(p_conflict, release_handle, stat)(p_conflict, client, p_unregister);
	XERR_OK_AB(stat);

	/* if the conflict answered to be unregistered, it means it discards its
	external handle, since the CM will release it immediatley */
	if( *p_unregister == XTRUE)
	{
		p_conflict->external_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}
