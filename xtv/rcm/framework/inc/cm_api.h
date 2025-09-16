/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
	This Conflict Manager (CM) manages conflict objects.
	Conflicts are built by conflict factories which are supplied to the CM.
	Conflict factories are singletons and are created and added to CM elsewhere,
	by a project specific initialization.

    Conflict objects management calls are propagated from the coordinator.
	Handles are translated to conflict objects in this level.
	Conflict object callbacks are invoked from here.

	Conflicts Registration
	Conflicts are opened and managed by the conflict factories. However, a
	conflict may need to interact with external components. In such cases it
	needs to send a conflict ID so the external component could refer to the
	opened conflict. The CM provides a service to register conflicts, provide
	handles and dispatching 37 calls to handle these conflicts.
	Registration is always done CM_RegisterConflict which is called by the
	conflict itself.
	Unregisration can be done explicitly (when?) or as result of relese
	conflict operation. When external component releases a conflict handle
	(in 37) the CM_API notifies the conflict about the release and recieves a
	return value indicating whether to unregister the conflict or not.

\*****************************************************************************/

#ifndef _CM_API_H_
#define _CM_API_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm.h"
#include "rcm_common.h"
#include "conflict_factory.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS CM_Init (void);
/*!<
  \Description: Initializes the CM sub-component. Should be called only once,
				during initialization.
  \Parameters:
      \-  void :
  \Returns: void
\*===========================================================================*/


#ifdef XTVSER_FEATURE_SAFE_REMOVAL
/*===========================================================================*/

PUBFUNC XSTATUS CM_Register (void);
/*!<
  \Description: Called when RCM moves to PVR mode 
  \Parameters:
      \-  void :
  \Returns: void

\*===========================================================================*/
#endif 

/*===========================================================================*/
PUBFUNC XSTATUS CM_Term (void);
/*!<
  \Description: Called on RCM termination upon shutdown
  \Parameters:
      \-  void :
  \Returns: void
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_GetConflict (
	_in_	CONFLICT_INFO		*p_conflict_info,
		_in_			XCLIENT_ID						client,
		_out_			XRCM_CONFLICT_HANDLE			*p_conflict_handle);
/*!<
  \Description: Get an existing or newly created conflict object. It is the
			    responsibility of the caller to release each conflict handle
				acquired by calling CM_ReleaseConflict().
  \Parameters:
      \- p_conflict_info : information that describes the conflict. This
	  information is transfered from outside by the call to 37.
	  \- client : The client that is acquiring a handle to the conflict.
      \- p_conflict_handle : handle to the the created object.
							 If conflict situation doesn't exist this handle is
							 RCM_CONFLICT_HANDLE_ILLEGAL.
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_Notify(_in_out_ EXTENDED_CONFLICT_INFO *p_conflict_info);
/*!<
	\Description: Applies the CM with all information gathered to update
	existing conflicts and detect new ones.
	\Parameters:
		\- p_conflict_info :
	\Returns: X_OK if request was successfully processed, other XSTATUS return
	values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_GetConflictInfo(
	_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
	_out_	CONFLICT_INFO			*p_info);
/*!<
	\Description: As stated in 37.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_ReleaseConflictHandle (
	_in_	XCLIENT_ID					client,
	_in_	XRCM_CONFLICT_HANDLE		conflict_handle);
/*!<
  \Description: Releases given conflict handle.
				If this is the last handle the conflict issued,
				the conflict object is destroyed, and the function implicitly
				closes the conflict's open resources, e.g. its sessions and
				queries.
				Called in 37.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_IsResolved(
	_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
	_out_		XBOOL						*p_is_resolved );
/*!<
	\Description: As stated in 37.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_BeginConflictSession (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XCLIENT_ID						client,
		_out_			XRCM_SESSION_HANDLE				*p_session_handle);
/*!<
  \Description: Called by the external resolver to begin an interactive
				session with the conflict. Supported only by conflicts that
				may be resolved asynchronously. Returns an error if a conflict
				handle of the wrong type is passed.
				Should always be called in the beginning of the asynchronous
				resolution.
  \Parameters:
      \- conflict_handle : The conflict for which to open a session
	  \- client : The client that opened the Conflict.
      \- p_session_handle : Handle to the session started.
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_EndConflictSession (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XCLIENT_ID						client,
		_in_			XRCM_SESSION_HANDLE				session_handle);
/*!<
  \Description: Closes a resolution session.
				The function implicitly closes open session resources,
				e.g. its queries.
				Should always be called in the end of the asynchronous
				resolution.
  \Parameters:
	  \- conflict_handle : The conflict in which the session was opened.
	  \- client : The client that opened the Conflict.
	  \- session_handle : Handle to the session to close
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_OpenQuery (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XRCM_SESSION_HANDLE				session_handle,
		_in_			XRCM_QUERY_TYPE					type,
		_in_			XBOOL							consider_resolution,
		_in_			XRCM_QUERY_PARAMETERS* 		 query_parameters,
		_out_			XRCM_QUERY_HANDLE				*p_query_handle);
/*!<
  \Description: Called by an external resolver to open a query related to an
				open session
  \Parameters:
	  \- conflict_handle : The conflict in which the session was opened.
      \- session_handle : Handle to the session owning the query
      \- type : type of the query. Should match the conflict type.
      \- consider_resolution : If true, instructs the CM to consider the
	  current state of the resolution managed by the session. E.g., if  a
	  query for basic booking resolution would suggest to delete A and B, and
	  A was already cancelled by the resolution, then only B will be in the query. 
      \-  query_parameters: returned query params.	  
      \- p_query_handle : returned query handle.
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_CloseQuery (
		_in_			XRCM_CONFLICT_HANDLE			conflict_handle,
		_in_			XRCM_SESSION_HANDLE				session_handle,
		_in_			XRCM_QUERY_HANDLE				query_handle);
/*!<
  \Description: Called by an external resolver to close a query
  \Parameters: 
      \- p_query : Query to close
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetNextSets (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_		int									max_sets,
		_out_		XRCM_JOB_SET						jobs[],
		_out_		int									*p_num_sets);
/*!<
  \Description: Called by the UI to get the next sets in the query
  \Parameters: 
      \- p_query : Query for which to get the sets
      \- max_sets : maximum number of sets to return
      \- jobs[] : the sets to be returned (for each one the behavior is as
	  in QueryGetNextJobs).
      \- p_num_sets : actual number of sets returned
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetPrevSets (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_		int									max_sets,
		_out_		XRCM_JOB_SET						jobs[],
		_out_		int									*p_num_sets);
/*!<
  \Description: Called by the UI to get the previous sets in the query
  \Parameters: 
      \- p_query : Query for which to get the sets
      \- max_sets : maximum number of sets to return
      \- jobs[] : the sets to be returned (for each one the behavior is as
	  in QueryGetNextJobs).
      \- p_num_sets : actual number of sets returned
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetNextJobs (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_out_	XRCM_JOB_SET						*p_jobs);
/*!<
  \Description: Called by the UI to iterate over the next N jobs in the 
  currently pointed set. (set currently pointed is 0 at beginning, and may be 
  changed as result of calls to CM_GetNextSets). 
  \Parameters: 
      \- p_query : Query for which to get the jobs
      \- p_jobs : Inside this struct there is an indication for the number of 
	  jobs requested. 
	  Upon return, this struct will include the Nth next jobs in the set
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetPrevJobs (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_out_	XRCM_JOB_SET						*p_jobs);
/*!<	
  \Description: Called by the UI to iterate over the previous N jobs in the 
  currently pointed set. (set currently pointed is 0 at beginning, and may be 
  changed as result of calls to CM_GetNextSets). 
  \Parameters: 
      \- p_query : Query for which to get the jobs
      \- p_jobs : Inside this struct there is an indication for the number of 
	  jobs requested. 
	  Upon return, this struct will include the Nth previous jobs in the set
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC	XSTATUS CM_QueryGetNumSets (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_out_		int									*p_num_sets);
/*!<
  \Description: Return the number of sets in the query
  \Parameters: 
      \- p_query : Query for which to get the number of sets
      \- p_num_sets : number of sets in the query
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_QueryGetNumJobs (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_QUERY_HANDLE					query_handle,
		_in_		int									set_index,
		_out_		int									*p_num_jobs);
/*!<
  \Description: 
  \Parameters: 
      \- p_query : Query for which to get the number of jobs
      \- set_index : index of the set for which to get the number of jobs
      \- p_num_jobs : number of jobs in the index
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_UpdateResolution(
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XRCM_JOB_HANDLE						job,
		_in_		RESOLUTION_ACTION					action,
		_in_		CONFLICT_CANCEL_INFO					*p_info);
/*!<
  \Description: Used by the UI to update a session resolution 
  \Parameters: 
	  \- conflict_handle : Conflict in which session was created.
      \- session_handle : Session for which to update the resolution
      \- job : Job for which to perform the action
      \- action : Cancel or restore
      \- action_type : Directive for the RCM what to do with cancelled job 
	  (e.g., if a booking is canceled in order to settle a booking conflict, 
	  it may be removed, or its priority may be lowered). 
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_ResetResolution (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle);
/*!<
  \Description: Used by the UI to reset a resolution belonging to a session 
  (i.e. cancel all previous updates)
  \Parameters: 
      \- session_handle : Session for which to reset the resolution
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_CommitResolution (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_in_		XBOOL								only_if_resolved,
		_out_		XBOOL								*p_is_resolved);
/*!<
  \Description: Used by the UI to commit a session resolution
  \Parameters: 
      \- session_handle : Session for which to commit the resolution
      \- only_if_resolved : resolution will be committed only if it resolves the conflict
      \- p_is_resolved : indicate whether this action resolved the conflict. 
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_TestResolution (
		_in_		XRCM_CONFLICT_HANDLE				conflict_handle,
		_in_		XRCM_SESSION_HANDLE					session_handle,
		_out_		XBOOL								*p_is_resolved);
/*!<
  \Description: Used by the UI to test if the current resolution resolves the 
  conflict
  \Parameters: 
      \- session_handle : Session for which to test the resolution
      \- p_is_resolved : indicate whether the resolution would resolve the 
	  conflict if it was committed. 
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CM_ResolutionIsJobCancelled (
                            _in_    XRCM_CONFLICT_HANDLE    conflict_handle,
                            _in_    XRCM_SESSION_HANDLE     session_handle,
                            _in_    XRCM_JOB_HANDLE         job,
                            _out_   XBOOL                   *p_is_cancelled);
/*!<
  \Description: Used by the UI to check if a job appears in the resolution list.
  conflict
  \Parameters:
      \- session_handle : Session for which to test the resolution
      \- job : the job to check
      \- p_is_cancelled : whether the job is part of current resolution
  \Returns:
\*===========================================================================*/

/* CM_GetInitiatingJob is obsolete */

/*===========================================================================*/
PUBFUNC XSTATUS CM_AddConcreteFactory(
		_in_		CONFLICT_FACTORY					*p_concrete_factory);
/*!<
  \Description: Add a concrete factory (relating to a new conflict type).
  Assumes factory doesn't already exist.
  \Parameters: 
      \- p_concrete_factory : The factory added.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CM_RegisterConflict(
	_in_	CONFLICT				*p_conflict,
	_out_	XRCM_CONFLICT_HANDLE	*p_conf_handle);
/*!<
	\Description: Asks the CM to register the given conflict as a conflict 
	that needs a conflict handle and can be referenced by 37.
	\Parameters: 
		\- p_conflict : The conflict object to register.
		\- p_conf_handle : the handle of the conflict. 
		XRCM_CONFLICT_HANDLE_ILLEGAL if error.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CM_UnRegisterConflict(_in_ XRCM_CONFLICT_HANDLE	conf_handle);
/*!<
	\Description: Asks the CM to un-register the given conflict handle.
	\Parameters: 
		\- conf_handle : the handle of the conflict. 
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CM_CloseAllOpenConflicts(_in_	XCLIENT_ID		client_id);
/*!<
  \Description: Close all open conflicts for given client_id
  \Parameters: 
      \- client_id : Client id for which all open conflicts are closed
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*===========================================================================*/
PUBFUNC XSTATUS CM_PrintAllOpenConflicts(void);
/*!<
\Description: Prints all open conflicts
\Parameters: 
\Returns: X_OK or X_ERROR
\*===========================================================================*/
#endif


#endif /* _CM_API_H_ */
