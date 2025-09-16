/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of the Conflict Sessions.
  Relays relevant calls to the Conflict Query object and manages 
  external resolutions.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "conflict_session.h"
#include "array_list.h"
#include "jobs_api.h"
#include "job.h"
#include "conflict.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Sessions container */
static ARRAY_LIST sessions;
AL_PRE_INIT_MACRO(SESSION, MAX_SESSIONS, sessions_buffer)

XDEBUG_DEFINE_FILE("conflict_session.c", RCM)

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
PRVFUNC void CutJobFromResolution (
		_in_		RESOLUTION					*p_resolution,
		_in_		int							index_in_resolution);
PRVFUNC XSTATUS SESSION_UpdateResolutionRestore(
		_in_		SESSION							*p_session,
		_in_		XRCM_JOB_HANDLE					job);
PRVFUNC XSTATUS SESSION_UpdateResolutionCancel(
		_in_		SESSION							*p_session,
		_in_		XRCM_JOB_HANDLE					job,
		_in_		CONFLICT_CANCEL_INFO				*p_info);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void SESSION_Init(void)
{
	AL_INIT_MACRO(sessions, SESSION, MAX_SESSIONS, sessions_buffer);
	QUERY_Init();
}

PUBFUNC	XSTATUS SESSION_Create (
		_in_		CONFLICT					*p_conflict,
		_in_		XCLIENT_ID					client,
		_out_		XRCM_SESSION_HANDLE			*p_session_handle)
{
	XDEBUG_DEFINE_FUNC(SESSION_Create)
	XSTATUS stat = X_OK;
	int i = 0; /* Used to iterate over this sessions queries */
	SESSION session; /* Session built */

	XDEBUG_ASSERT(p_conflict != XNULL);
	XDEBUG_ASSERT(client != XCLIENT_ILLEGAL_ID);
	XDEBUG_ASSERT(p_session_handle != XNULL);

	/* Safe init */
	*p_session_handle = XRCM_SESSION_HANDLE_ILLEGAL;

	/* Point back to your conflict */
	session.p_conflict = p_conflict;

	/* Get your resolution buffer from the specific parent conflict */
	stat = CONFLICT_GetResolutionBuffer(p_conflict, &session.resolution);
	XERR_AB(stat == X_OK);

	/* Denote this session's queries as unoccupied */
	for (i = 0; i < MAX_SESSION_QUERIES; ++i)
	{
		session.queries[i] = AL_ILLEGAL_HANDLE;
	}

	/* Set session's resolver */
	session.resolver = client;

	/* Add session to sessions container */
	stat = AL_AddElem(&sessions, &session, p_session_handle);
	XDEBUG_HIGH_REPORT_1(0u, "session handle %d", (*p_session_handle));
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


PUBFUNC XSTATUS SESSION_Destroy (
		_in_		XRCM_SESSION_HANDLE			session_handle,
		_in_		XCLIENT_ID					client)
{
	XDEBUG_DEFINE_FUNC(SESSION_Destroy)
	XSTATUS stat = X_OK;

	SESSION *p_session; /* Pointer to the removed session */

	int i = 0; /* loop variable */

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(client != XCLIENT_ILLEGAL_ID);

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)client;

	XDEBUG_HIGH_REPORT_1(0u, "session handle %d", session_handle);

	/* Retrieve session */
	stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB(stat == X_OK);

	/* Sanity check */
	XDEBUG_ASSERT(client == p_session->resolver);

	/* Release it's resolution buffer */
	stat = CONFLICT_ReleaseResolutionBuffer
		(p_session->p_conflict, &p_session->resolution);
	XERR_AB(stat == X_OK);

	/* Cleanup any open queries */
	for (i = 0; i < MAX_SESSION_QUERIES; ++i)
	{
		if (p_session->queries[i] != AL_ILLEGAL_HANDLE)
		{
			XDEBUG_WARNING_1(0u, "Cleaning up open query %d", p_session->queries[i]);
			stat = CONFLICT_CloseQuery (p_session->p_conflict, session_handle,
				p_session->queries[i]);
			XERR_AB(stat == X_OK);
		}
	} /* for */


	/* Remove element from container */
	stat = AL_RemoveElem(&sessions, session_handle);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


PUBFUNC XSTATUS SESSION_GetSessionResolver(
		_in_		XRCM_SESSION_HANDLE			session_handle,
        _out_       XCLIENT_ID                  *p_resolver)
{
    XDEBUG_DEFINE_FUNC(SESSION_GetSessionResolver)
	XSTATUS stat = X_OK;

	SESSION *p_session = XNULL; /* Session matching the handle */

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_resolver != XNULL);

	/* Safe init */
	*p_resolver = XCLIENT_ILLEGAL_ID;

	XDEBUG_HIGH_REPORT_1(0u, "session handle %d", session_handle);

	/* Retrieve session */
	stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB(stat == X_OK);

    /* Get session's resolver */
    *p_resolver= p_session->resolver;

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

PUBFUNC XSTATUS SESSION_AddQuery (
		_in_		XRCM_SESSION_HANDLE			session_handle,
		_in_		XRCM_QUERY_TYPE				type,
		_in_		XBOOL						consider_resolution,
		_out_		XRCM_QUERY_HANDLE			*p_query_handle)
{
	XDEBUG_DEFINE_FUNC(SESSION_AddQuery)
	XSTATUS stat = X_OK;
	XSTATUS query_stat = X_ERROR;
	int i = 0; /* Used to iterate over session's queries */
	SESSION *p_session = XNULL; /* Session matching the handle */

	/* Denote whether Query object was added to Session */
	XBOOL query_added = XFALSE; 

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT( (E_XRCM_QUERY_TYPE_UNDEF <  type) && 
				   (type < E_XRCM_QUERY_TYPE_LAST) );
	XDEBUG_ASSERT(consider_resolution == XFALSE); /* Not implemented */
	XDEBUG_ASSERT(p_query_handle != XNULL);

	/* Safe init */
	*p_query_handle = XRCM_QUERY_HANDLE_ILLEGAL;

	/* Retrieve session */
	stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB(stat == X_OK);
	XDEBUG_HIGH_REPORT_1(0u, "session handle %d", session_handle);

	/* Create query */
	query_stat = QUERY_Create(p_session, type, consider_resolution, p_query_handle);
	stat = query_stat;
	XERR_AB(stat == X_OK);

	/* Associate between new query and it's session */
	for (i = 0; i < MAX_SESSION_QUERIES; ++i)
	{
		if (p_session->queries[i] == AL_ILLEGAL_HANDLE)
		{
			XDEBUG_HIGH_REPORT_2(0u, "query handle %d is in slot %d in the session\n", *p_query_handle, i);

			/* Found a slot for the new query */
			p_session->queries[i] = *p_query_handle;
			query_added = XTRUE;
			break;
		}
	}
	/* Check that query was successfully added */
	if (query_added == XFALSE)
	{
		XDEBUG_ASSERT_ZERO("Session contains maximal number of queries");
		XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
	}

	XDEBUG_EXIT_POINT;
	/* Cleanup if necessary and return error */
	if ( (stat == X_ERROR) && (query_stat == X_OK) )
	{
		/* There's no room for the new query and it was already created */
		QUERY_Destroy(*p_query_handle);
	}
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

PUBFUNC XSTATUS SESSION_RemoveQuery (
		_in_		XRCM_SESSION_HANDLE			session_handle,
		_in_		XRCM_QUERY_HANDLE			query_handle)
{
	XDEBUG_DEFINE_FUNC(SESSION_RemoveQuery)
	XSTATUS stat = X_OK;
	int i = 0; /* Used to iterate over session's queries */
	SESSION *p_session = XNULL; /* Session matching the handle */

	/* Denote whether Query object was removed from Session */
	XBOOL query_found = XFALSE; 

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(query_handle != XRCM_QUERY_HANDLE_ILLEGAL);

	XDEBUG_HIGH_REPORT_2(0u, "session handle %d query handle %d", 
		session_handle, query_handle);

	/* Retrieve session */
	stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB(stat == X_OK);

	/* Remove query from queries container */
	stat = QUERY_Destroy(query_handle);
	XERR_AB(stat == X_OK);

	/* Remove query from session */
	for (i = 0; i < MAX_SESSION_QUERIES; ++i)
	{
		if (p_session->queries[i] == query_handle)
		{
			/* Found query to remove. Denote slot as free */
			p_session->queries[i] = AL_ILLEGAL_HANDLE;
			XDEBUG_HIGH_REPORT_1(0u, "Released slot %d for future queries", i);
			query_found = XTRUE;
			break;
		}
	}

	/* Check if query was found in session */
	if (query_found == XFALSE)
	{
		XDEBUG_ASSERT_ZERO("Query handle was not found");
		XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


PUBFUNC XSTATUS SESSION_GetNextJobs (
		_in_		XRCM_SESSION_HANDLE			session_handle,
		_in_		XRCM_QUERY_HANDLE			query_handle,
		_in_out_	XRCM_JOB_SET				*p_jobs)
{
	/* Next line is only for warning removal */
	rcm_un_used_var = (XULONG)session_handle;

	return QUERY_GetNextJobs(query_handle, p_jobs);
}


PUBFUNC XSTATUS SESSION_GetPrevJobs (
		_in_		XRCM_SESSION_HANDLE			session_handle,
		_in_		XRCM_QUERY_HANDLE			query_handle,
		_in_out_	XRCM_JOB_SET				*p_jobs)
{
	/* Next line is only for warning removal */
	rcm_un_used_var = (XULONG)session_handle;

	return QUERY_GetPrevJobs(query_handle, p_jobs);
}

PUBFUNC XSTATUS SESSION_GetNumJobs (
		_in_		XRCM_SESSION_HANDLE			session_handle,
		_in_		XRCM_QUERY_HANDLE			query_handle,
		_in_		int							set_index,
		_out_		int							*p_num_jobs)
{
	/* Next line is only for warning removal */
	rcm_un_used_var = (XULONG)session_handle;

	return QUERY_GetNumJobs(query_handle, set_index, p_num_jobs);
}


PUBFUNC XSTATUS SESSION_ResetResolution (
		_in_		XRCM_SESSION_HANDLE			session_handle)
{
	XDEBUG_DEFINE_FUNC(SESSION_ResetResolution)
	XSTATUS stat;

	SESSION *p_session; /* The session matching given handle */

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);

	XDEBUG_HIGH_REPORT_1(0u, "session handle %d", session_handle);

	/* Retrieve session */
	stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB(stat == X_OK);

	p_session->resolution.num_items = 0;

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;

}


PUBFUNC XSTATUS SESSION_UpdateResolution(
		_in_		XRCM_SESSION_HANDLE				session_handle,
		_in_		XRCM_JOB_HANDLE					job,
		_in_		RESOLUTION_ACTION				action,
		_in_		CONFLICT_CANCEL_INFO				*p_info)
{
	XDEBUG_DEFINE_FUNC(SESSION_UpdateResolution)
	XSTATUS stat = X_OK;

	SESSION *p_session; /* The session object that matches given handle */

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(job != XRCM_JOB_HANDLE_ILLEGAL);
	XDEBUG_ASSERT( (E_RESOLUTION_ACTION_UNDEF <  action) && 
				   (action < E_RESOLUTION_ACTION_LAST) );
	XDEBUG_ASSERT(p_info != XNULL);

	XDEBUG_LOW_REPORT_3(0u, "session handle %d job handle %d action %d",
		session_handle, job, action);

	/* Retrieve session */
	stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB(stat == X_OK);

	if (action == E_RESOLUTION_ACTION_CANCEL)
	{
		XDEBUG_HIGH_REPORT_0(0u, "Cancelling job");
		stat = SESSION_UpdateResolutionCancel
			(p_session, job, p_info);
		XERR_AB(stat == X_OK);
	}
	else if (action == E_RESOLUTION_ACTION_RESTORE)
	{
		XDEBUG_HIGH_REPORT_0(0u, "Restoring job");
		stat = SESSION_UpdateResolutionRestore(p_session, job);
		XERR_AB(stat == X_OK);
	}
	else
	{
		XDEBUG_ASSERT_ZERO("Unknown action");
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

PUBFUNC XSTATUS SESSION_GetResolution (
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_out_		RESOLUTION				**p_resolution)
{
	XDEBUG_DEFINE_FUNC(SESSION_GetResolution)
	XSTATUS stat = X_OK;

	SESSION *p_session; /* The session matching given handle */

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(p_resolution != XNULL);

	/* Safe init */
	*p_resolution = XNULL;

	XDEBUG_HIGH_REPORT_1(0u, "session handle %d", session_handle);

	/* Retrieve session */
	stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB (stat == X_OK);

	*p_resolution = &p_session->resolution;

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SESSION_IsJobInResolution(
                            _in_    XRCM_SESSION_HANDLE     session_handle,
                            _in_    XRCM_JOB_HANDLE         job,
                            _out_   XBOOL                   *p_is_in_resolution)
{
    XDEBUG_DEFINE_FUNC(SESSION_IsJobInResolution)

    XSTATUS     stat = X_OK;
    SESSION     *p_session; /* The session matching given handle */
    int         i;

	XDEBUG_ASSERT(session_handle != XRCM_SESSION_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(job != XRCM_JOB_HANDLE_ILLEGAL);

    XDEBUG_LOW_REPORT_2(0u, "session handle %d job handle %d ", session_handle, job);

	/* Retrieve session */
    stat = AL_GET_ELEM(&sessions, session_handle, &p_session);
	XERR_AB(stat == X_OK);

    *p_is_in_resolution = XFALSE;

    for (i = 0; i< p_session->resolution.num_items; i++) {
        if ( p_session->resolution.jobs_info_arr[i].job == job){
            *p_is_in_resolution = XTRUE;
            XDEBUG_LOW_REPORT_2(0u, "job %d found in resolution pos %d", job, i);
		break;
        }
    }

	XDEBUG_EXIT_POINT;
	return stat;
}

/*****************************************************************************/
/* Private functions implementation */
/*---------------------------------------------------------------------------*/
PRVFUNC void CutJobFromResolution (
		_in_		RESOLUTION					*p_resolution,
		_in_		int							index_in_resolution)
/*!<
  \Description: Remove job at given index from resolution object 
  \Parameters: 
      \- p_resolution : Resolution object 
      \- index_in_resolution : Index of job to remove
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	int i = index_in_resolution; /* Used for iteration over jobs in resolution */

	while (i < p_resolution->num_items -1)
	{
		p_resolution->jobs_info_arr[i] = p_resolution->jobs_info_arr[i+1];
		i++;
	}
	/* Denote that number of items in resolution has decreased by 1 */
	p_resolution->num_items--;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SESSION_UpdateResolutionRestore(
		_in_		SESSION							*p_session,
		_in_		XRCM_JOB_HANDLE					job)
/*!<
  \Description: Restores a job from the resolution, i.e. remove it from 
				resolution.
  See SESSION_UpdateResolution.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SESSION_UpdateResolutionRestore)
	XSTATUS stat = X_OK;
	XBOOL	job_found = XFALSE;
	
	int i = 0; /* index for iterating through the jobs in the resolution */

	/* Check if given job already appears in resolution,
	otherwise it is considered an error */
	for (i = 0; i < p_session->resolution.num_items; ++i)
	{
		if (p_session->resolution.jobs_info_arr[i].job == job)
		{
			/* Found job to restore. Cut it from resolution */
			CutJobFromResolution(&p_session->resolution, i);
			job_found = XTRUE;
			break;
		}
	}
	/* Check if found job to restore */
	if (XFALSE == job_found)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SESSION_UpdateResolutionCancel(
		_in_		SESSION							*p_session,
		_in_		XRCM_JOB_HANDLE					job,
		_in_		CONFLICT_CANCEL_INFO				*p_info)
/*!<
  \Description: Adds a job to cancel to Resolution object managed by p_session.
  See SESSION_UpdateResolution.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SESSION_UpdateResolutionCancel)
	XSTATUS stat = X_OK;

	int i = 0; /* index for iterating through the jobs in the resolution */

	int pos = 0; /* shorthand */

	/* Check if given job already appears in resolution */
	for (i = 0; i < p_session->resolution.num_items; ++i)
	{
		if (p_session->resolution.jobs_info_arr[i].job == job)
		{
			/* Found job in resolution. update it's info */
			p_session->resolution.jobs_info_arr[i].info = *p_info;
			break;
		}
	}

	/* If job doesn't already exist in resolution - add it  */
	if (i == p_session->resolution.num_items)
	{
		/* Make sure there is enough room in resolution to add this instruction */
		if (p_session->resolution.num_items == p_session->resolution.size)
		{
			XDEBUG_ASSERT_ZERO("There is not enough room in resolution for new instruction");
			XERR_RAISE(stat, X_ERROR);
		}

		/* Add the job to the resolution */
		pos = p_session->resolution.num_items;
		p_session->resolution.jobs_info_arr[pos].job = job;
		p_session->resolution.jobs_info_arr[pos].info = *p_info;

		/* Denote number of instructions in resolution has increased by one */
		p_session->resolution.num_items++;
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

