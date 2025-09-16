/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Common implementations of conflict callbacks.


\*****************************************************************************/

#ifndef _CONFLICT_PRIVATE_H_
#define _CONFLICT_PRIVATE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "conflict.h"
#include "array_list.h"
#include "conflict_session.h"
#include "rcm_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* The conflict's constructor */
typedef XSTATUS (*CONSTRUCT) (
	_in_out_	CONFLICT					*p_conflict,
	_in_		CONFLICT_CONSTRUCTION_INFO	*p_info);

/* The conflict's destructor */
typedef XSTATUS (*DESTRUCT) (_in_out_ CONFLICT *p_conflict);

/* Notifies the conflict about an update */
typedef XSTATUS (*UPDATE_CONF)(
	_in_	CONFLICT				*p_conflict,
	_in_	EXTENDED_CONFLICT_INFO	*p_info);

/* Asks the conflict whether it is open. Negative answer means that conflict
can be destroyed */
typedef XSTATUS (*IS_OPEN)(
	_in_	CONFLICT	*p_conflict,
	_out_	XBOOL		*p_is_open);

/* implements 37 GetConflictInfo */
typedef XSTATUS (*GET_INFO)(
	_in_	CONFLICT			*p_conflict,
	_out_	CONFLICT_INFO	*p_info);

typedef XSTATUS (*GET_STRING_INFO)(
	_in_	CONFLICT		*p_conflict,
	_out_	char			*p_string_info);

/* Initialize data relevant for this query type (such as query iterator, filter function etc.) */
typedef XSTATUS (*QUERY_INIT) (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE         type,
        _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
        _in_		XRCM_SESSION_HANDLE     session_handle,
        _in_       XRCM_QUERY_HANDLE        query_handle);

/* Terminates a query (cleanup such as closing the query iterator) */
typedef XSTATUS (*QUERY_TERM) (
		_in_		CONFLICT				*p_conflict,
        _in_       XRCM_QUERY_HANDLE        query_handle);

/* See description of XRCM_CommitResolution in xtv1_037.h */
typedef XSTATUS (*COMMIT_RESOLUTION) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XBOOL					only_if_resolved,
		_out_		XBOOL					*p_is_resolved);

/* See description of XRCM_TestResolution in xtv1_037.h */
typedef XSTATUS (*TEST_RESOLUTION) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_out_		XBOOL					*p_is_resolved);

/* Since resolution buffer size is conflict specific, the conflict provides
its sessions with their buffers, so the sessions can remain generic.
This is called by the conflict's session object and returns the session's
resolution buffer */
typedef XSTATUS (*GET_RESOLUTION_BUFFER) (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution);

/* Release a session's resolution buffer. Called by the session when it is
done with the buffer */
typedef XSTATUS (*RELEASE_RESOLUTION_BUFFER) (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution);

/* Indicates whether conflict really represent a conflict situation or not
Returns X_OK or X_ERROR if some error occured */
typedef XSTATUS (*IS_RESOLVED) (
		_in_		CONFLICT				*p_conflict,
		_out_		XBOOL					*p_is_resolved);

/* This is a hook for a conflict to check that a valid open session
request is to be granted. This is not a mandatory method and if the VT holds
XNULL in this method's place it is skipped */
typedef XSTATUS (*CAN_OPEN_SESSION) (
		_in_		CONFLICT	*p_conflict,
		_in_		XCLIENT_ID	client,
		_out_		XBOOL		*p_can_open);

/* See CONFLICT_OpenQuery */
typedef XSTATUS (*OPEN_QUERY) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_TYPE			type,
		_in_		XBOOL					consider_resolution,
		_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
		_out_		XRCM_QUERY_HANDLE		*p_query_handle);
/* See CONFLICT_CloseQuery */
typedef XSTATUS (*CLOSE_QUERY) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle);
/* See CONFLICT_QueryGetNextSets */
typedef XSTATUS (*QUERY_GET_NEXT_SETS) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						max_sets,
		_out_		XRCM_JOB_SET			jobs[],
		_out_		int						*p_num_sets);
/* See CONFLICT_QueryGetPrevSets  */
typedef XSTATUS (*QUERY_GET_PREV_SETS) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						max_sets,
		_out_		XRCM_JOB_SET			jobs[],
		_out_		int						*p_num_sets);
/* See CONFLICT_QueryGetNextJobs  */
typedef XSTATUS (*QUERY_GET_NEXT_JOBS) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs);
/* See CONFLICT_QueryGetPrevJobs  */
typedef XSTATUS (*QUERY_GET_PREV_JOBS) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs);
/* See CONFLICT_QueryGetNumSets  */
typedef	XSTATUS (*QUERY_GET_NUM_SETS) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_out_		int						*p_num_sets);
/* See CONFLICT_QueryGetNumJobs  */
typedef XSTATUS (*QUERY_GET_NUM_JOBS) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						set_index,
		_out_		int						*p_num_jobs);
/* See CONFLICT_UpdateResolution */
typedef XSTATUS (*UPDATE_RESOLUTION) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_JOB_HANDLE			job,
		_in_		RESOLUTION_ACTION		action,
		_in_		CONFLICT_CANCEL_INFO		*p_info);
/* See CONFLICT_ResetResolution  */
typedef XSTATUS (*RESET_RESOLUTION) (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle);
/* Notifies the conflict that a handle of this conflict was released. The 
conflict needs to tell whether it can be unregistered from the CM as result 
of this releasing */
typedef XSTATUS (*RELEASE_HANDLE)(
	_in_	CONFLICT	*p_conflict,
	_in_	XCLIENT_ID	client,
	_out_	XBOOL		*p_unregister);

typedef struct _CONFLICT_VIRTUAL_TABLE
{
	/* constructor */
	CONSTRUCT						construct;
	DESTRUCT						destruct;
	/* update notification */
	UPDATE_CONF						update;
	/* 37 implementation */ 
	IS_RESOLVED						is_resolved;
	GET_INFO						get_info;
	/* for debug print */
	GET_STRING_INFO					get_string_info;
	/* release conflict handle */
	RELEASE_HANDLE					release_handle;

	/* query related methods */
	QUERY_INIT                      query_init;
    QUERY_TERM                      query_term;
	OPEN_QUERY						open_query;
	CLOSE_QUERY						close_query;
	QUERY_GET_NEXT_SETS				query_get_next_sets;
	QUERY_GET_PREV_SETS				query_get_prev_sets;
	QUERY_GET_NEXT_JOBS				query_get_next_jobs;
	QUERY_GET_PREV_JOBS				query_get_prev_jobs;
	QUERY_GET_NUM_SETS				query_get_num_sets;
	QUERY_GET_NUM_JOBS				query_get_num_jobs;

	/* session and resolution methods */
	CAN_OPEN_SESSION				can_open_session;
	UPDATE_RESOLUTION				update_resolution;
	RESET_RESOLUTION				reset_resolution;
	TEST_RESOLUTION					test_resolution;
	COMMIT_RESOLUTION				commit_resolution;

	/* auxilliary methods for conflict-related modules */
	GET_RESOLUTION_BUFFER			get_resolution_buffer;
	RELEASE_RESOLUTION_BUFFER		release_resolution_buffer;
	IS_OPEN							is_open;

} CONFLICT_VIRTUAL_TABLE;

struct _CONFLICT
{
	/* Virtual interface */
	CONFLICT_VIRTUAL_TABLE			*p_virtual_table;

	/* The conflict's external handle. Sent to external resolver in case of
	async resolution */
	XRCM_CONFLICT_HANDLE			external_handle;

	/* internal handle in the conflict factory's container  */
	ARRAY_LIST_HANDLE				internal_handle;

	/* The factory that created the conflict */
	CONFLICT_FACTORY				*p_factory;

	/* This conflict's sessions */
	XRCM_SESSION_HANDLE				sessions[MAX_CONF_SESSIONS];
    int                             sessions_num;

	/* the number of cycles that the conflict lives */
	int								num_of_cycles;

};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_BeginConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_out_		XRCM_SESSION_HANDLE		*p_session_handle);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_EndConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_in_		XRCM_SESSION_HANDLE		session_handle);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_OpenQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_TYPE			type,
		_in_		XBOOL					consider_resolution,
		_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
		_out_		XRCM_QUERY_HANDLE		*p_query_handle);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_CloseQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_QueryGetNextJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_QueryGetPrevJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_QueryGetNumJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						set_index,
		_out_		int						*p_num_jobs);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_UpdateResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_JOB_HANDLE			job,
		_in_		RESOLUTION_ACTION		action,
		_in_		CONFLICT_CANCEL_INFO		*p_info);

/* See conflict.h for description */
PUBFUNC XSTATUS CONF_COMMON_ResetResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle);


/*===========================================================================*/
PUBFUNC XSTATUS CONF_COMMON_InitQuery (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE         type,
        _in_		XRCM_QUERY_HANDLE       query_handle);
/*!<
  \Description: Initialize data relevant for this query type.
                For Iterator query: Sets the query iterator and filter function if required.
  \Parameters:
      \- p_conflict : The conflict that is asked to resolve itself.
      \- type : The type of the query
      \- query_handle : The handle of the query to be initialized
  \Returns: X_OK or ERROR
\*---------------------------------------------------------------------------*/


/*===========================================================================*/
PUBFUNC XSTATUS CONF_COMMON_TermQuery (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle);
/*!<
  \Description: Cleanup of query data.
                For Iterator type query, close the iteartor.
  \Parameters:
      \- p_conflict : The conflict that is asked to resolve itself.
      \- query_handle : The handle of the query to be closed.
  \Returns: X_OK or ERROR
\*---------------------------------------------------------------------------*/

#endif /* _CONFLICT_PRIVATE_H_ */

