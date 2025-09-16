/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "array_list.h"
#include "conflict_private.h"
#include "conflict_session.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("conflict_private.c", RCM)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
	
/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS InitQuery (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE         type,
        _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
        _in_		XRCM_SESSION_HANDLE     session_handle,
        _in_		XRCM_QUERY_HANDLE       query_handle);

PRVFUNC XSTATUS TermQuery (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS CONF_COMMON_BeginConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_out_		XRCM_SESSION_HANDLE		*p_session_handle)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_BeginConflictSession)
	XSTATUS stat = X_OK;
	int i = 0; /* Loop variable */
	XBOOL found_free_slot = XFALSE;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(client != XCLIENT_ILLEGAL_ID);
	XDEBUG_ASSERT(p_session_handle != XNULL);

	/* Safe init */
	*p_session_handle = XRCM_SESSION_HANDLE_ILLEGAL;

	/* Check if session can be added to conflict */
	for (i = 0; i  < MAX_CONF_SESSIONS; ++i)
	{
		if (p_conflict->sessions[i] == AL_ILLEGAL_HANDLE)
		{
			/* Found a free slot */
			found_free_slot = XTRUE;

			/* Create session */
			stat = SESSION_Create(p_conflict, client, p_session_handle);
			XERR_AB(stat == X_OK);
			XDEBUG_HIGH_REPORT_1(0u, "Created session %d", *p_session_handle);

			/* Update the conflict with the new session handle */
			p_conflict->sessions[i] = *p_session_handle;

			break;
		}
	}

	/* Check that a session was successfully added to conflict */
	if (found_free_slot == XFALSE)
	{
		XDEBUG_ASSERT_ZERO("Cannot add session to conflict");
		XERR_RAISE(stat, X_ERROR); /* for non-debug versions */
	}

	XDEBUG_EXIT_POINT;
	return stat;

}

PUBFUNC XSTATUS CONF_COMMON_EndConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_in_		XRCM_SESSION_HANDLE		session_handle)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_EndConflictSession)
	XSTATUS stat = X_OK;

	int i = 0; /* Loop variable */
	XBOOL found_session = XFALSE;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(client != XCLIENT_ILLEGAL_ID);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);

	/* Remove session from this conflict's sessions */
	for (i = 0; i  < MAX_CONF_SESSIONS; ++i)
	{
		if (p_conflict->sessions[i] == session_handle)
		{
			/* Found the session */
			found_session = XTRUE;

			/* Remove session reference from conflict object */
			p_conflict->sessions[i] = AL_ILLEGAL_HANDLE;

			/* Remove actual session from session layer */
			stat = SESSION_Destroy(session_handle, client);
			XERR_AB(stat == X_OK);
		
			break;
		}
	}

	if (found_session == XFALSE)
	{
		XDEBUG_ASSERT_ZERO("Session was not found in conflict");
		XERR_RAISE(stat, X_ERROR); /* for non-debug versions */
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CONF_COMMON_OpenQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_TYPE			type,
		_in_		XBOOL					consider_resolution,
		_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
		_out_		XRCM_QUERY_HANDLE		*p_query_handle)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_OpenQuery)
	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT( (E_XRCM_QUERY_TYPE_UNDEF < type) && (type < E_XRCM_QUERY_TYPE_LAST) );
	XDEBUG_ASSERT(p_query_handle != XNULL);

	/* Safe init */
	*p_query_handle = XRCM_QUERY_HANDLE_ILLEGAL;

    /* create a new query associated with this session */
    stat = SESSION_AddQuery(session_handle, type, consider_resolution, p_query_handle);
	XERR_AB(stat == X_OK);

    /* initialize */
    stat = InitQuery (p_conflict, type, query_parameters,session_handle, *p_query_handle);
	XERR_AB(stat == X_OK);

	XDEBUG_LOW_REPORT_1(0u, "query handle %d", *p_query_handle);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CONF_COMMON_CloseQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_CloseQuery)
	XSTATUS stat;

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

    /* cleanup of the query specific data */
    stat = TermQuery (p_conflict, query_handle);
	XERR_AB(stat == X_OK);

    /* destroy the query */
    stat = SESSION_RemoveQuery(session_handle, query_handle);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CONF_COMMON_QueryGetNextJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_QueryGetNextJobs)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_jobs != XNULL);
	XDEBUG_ASSERT(p_jobs->max_jobs > 0);

	/* Safe init */
	p_jobs->actual_num_jobs = 0;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

	return SESSION_GetNextJobs (session_handle, query_handle, p_jobs);
}

PUBFUNC XSTATUS CONF_COMMON_QueryGetPrevJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_QueryGetPrevJobs)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_jobs != XNULL);
	XDEBUG_ASSERT(p_jobs->max_jobs > 0);

	/* Safe init */
	p_jobs->actual_num_jobs = 0;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

	return SESSION_GetPrevJobs (session_handle, query_handle, p_jobs);
}

PUBFUNC XSTATUS CONF_COMMON_QueryGetNumJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						set_index,
		_out_		int						*p_num_jobs)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_QueryGetNumJobs)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);
	XDEBUG_ASSERT( (0 <= set_index) && (set_index < MAX_CONF_SESSIONS) );
	XDEBUG_ASSERT(p_num_jobs != XNULL);

	/* Safe init */
	*p_num_jobs = 0;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

	return SESSION_GetNumJobs (session_handle, query_handle, set_index, p_num_jobs);
}

PUBFUNC XSTATUS CONF_COMMON_UpdateResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_JOB_HANDLE			job,
		_in_		RESOLUTION_ACTION		action,
		_in_		CONFLICT_CANCEL_INFO		*p_info)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_UpdateResolution)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(job != XRCM_JOB_HANDLE_ILLEGAL);
	XDEBUG_ASSERT( (E_RESOLUTION_ACTION_UNDEF < action) && (action < E_RESOLUTION_ACTION_LAST) );
	XDEBUG_ASSERT(p_info != XNULL);

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

	return SESSION_UpdateResolution (session_handle, job, action, p_info);
}

PUBFUNC XSTATUS CONF_COMMON_ResetResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle)
{
	XDEBUG_DEFINE_FUNC(CONF_COMMON_ResetResolution)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

	return SESSION_ResetResolution (session_handle);
}

PRVFUNC XSTATUS InitQuery (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE         type,
        _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
        _in_		XRCM_SESSION_HANDLE     session_handle,
        _in_		XRCM_QUERY_HANDLE       query_handle)
{
	XDEBUG_DEFINE_FUNC(InitQuery)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT( (E_XRCM_QUERY_TYPE_UNDEF < type) && 
				   (type < E_XRCM_QUERY_TYPE_LAST) );
	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

    return p_conflict->p_virtual_table->query_init(p_conflict, type, query_parameters,session_handle, query_handle);
}


PRVFUNC XSTATUS TermQuery (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle)
{
	XDEBUG_DEFINE_FUNC(TermQuery)

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

    return p_conflict->p_virtual_table->query_term(p_conflict, query_handle);
}


