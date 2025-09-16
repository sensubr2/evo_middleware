/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Lists the complete conflict API, i.e. the actions that can
  be performed on a conflict object. 

  
\*****************************************************************************/


#ifndef _CONFLICT_H_
#define _CONFLICT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "rcm_common.h"
#include "xtv1_037.h" /* for CONFLICT_INFO */
#include "conflict_session.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _CONFLICT_CONSTRUCTION_INFO_TYPE
{
	/* dummy */
	E_CONFLICT_CONSTRUCTION_INFO_TYPE_UNDEF = 0,

	/* Conflict construction as result of GetConflict */
	E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL,

	/* Conflict construction as result of RCM triggering */
	E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL,

	/* dummy */
	E_CONFLICT_CONSTRUCTION_INFO_TYPE_LAST
}CONFLICT_CONSTRUCTION_INFO_TYPE;

typedef struct _CONFLICT_EXTERNAL_CONSTRUCTION_INFO{
	/* the info provided in XRCM_GetConflict call */
	CONFLICT_INFO	*p_info;

	/* the client asked for conflict */
	XCLIENT_ID			client;
}CONFLICT_EXTERNAL_CONSTRUCTION_INFO;

typedef struct _CONFLICT_CONSTRUCTION_INFO {
	CONFLICT_CONSTRUCTION_INFO_TYPE	construction_type;

	union{
		/* in case type == external */
		CONFLICT_EXTERNAL_CONSTRUCTION_INFO	external_info;

		/* in case type == internal */
		EXTENDED_CONFLICT_INFO				*p_internal_info;
	}construction_info;
}CONFLICT_CONSTRUCTION_INFO;

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Construct(
	_in_	CONFLICT					*p_conflict,
	_in_	CONFLICT_CONSTRUCTION_INFO	*p_info);
/*!<
  \Description: A conflict object constructor. Called by factory.
  \Parameters: 
      \- p_conflict : 
      \- p_info : 
  \Returns: X_OK or ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Destruct(_in_ CONFLICT *p_conflict);
/*!<
	\Description: A conflict object destructor. Called by factory. Fails if 
	conflict still registered in CM.
	\Parameters: 
		\- p_conflict : 
	\Returns: X_OK or ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Update(
	_in_		CONFLICT				*p_conflict,
	_in_out_	EXTENDED_CONFLICT_INFO	*p_update_info);
/*!<
	\Description: Calls to update the conflict with given information.
	\Parameters: 
		\- p_conflict : 
		\- p_update_info : 
	\Returns: X_OK or ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_IsOpen(
	_in_	CONFLICT				*p_conflict,
	_out_	XBOOL					*p_is_open);
/*!<
	\Description: Tells whether this conflict is open or it can be destroyed.
	called by the conflict's factory.
	\Parameters: 
		\- p_conflict : 
		\- p_is_open : Indicates whether the constructed conflict is active. If 
	XFALSE is returned the conflict can be destroyed.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_InitQuery (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE         type,
        _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
        _in_		XRCM_SESSION_HANDLE     session_handle,
        _in_		XRCM_QUERY_HANDLE       query_handle);
/*!<
	\Description: Starts the query
	\Parameters:
		\- p_conflict : Conflict to which the session belongs.
		\- type :
		\- query_parameters :
		\- session_handle :
		\- query_handle :
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_TermQuery (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle);

/*!<
	\Description: Destroys the query
	\Parameters:
		\- p_conflict : Conflict to which the session belongs.
		\- query_handle :
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_CommitResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XBOOL					only_if_resolved,
		_out_		XBOOL					*p_is_resolved);
/*!<
  \Description: Commit an existing viewer generated resolution. 
  \Parameters: 
      \- p_conflict : Conflict to which the session belongs.
      \- session_handle : The session in which the resolution was created.
      \- only_if_resolved : The commit will be executed only if the resolution
							solves the conflict
      \- p_is_resolved : XTRUE if the resolution resolved the conflict, XFALSE
	  					 otherwise.
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_TestResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_out_		XBOOL					*p_is_resolved);
/*!<
  \Description: Returns whether the resolution would solve the conflict, if it
  				were commited.
  \Parameters: 
      \- p_conflict : Conflict to which the session belongs.
      \- session_handle : The session in which the resolution was created.
      \- p_is_resolved : XTRUE if the resolution would resolve the conflict, 
						 XFALSE otherwise.
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_IsJobInResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
        _in_        XRCM_JOB_HANDLE         job,
        _out_       XBOOL                   *p_is_cancelled);
/*!<
  \Description: Returns whether the job is part of current resolution
  \Parameters:
      \- p_conflict : Conflict to which the session belongs.
      \- session_handle : The session in which the resolution was created.
      \- job : the job to check
      \- p_is_cancelled : whether the job is part of current resolution
  \Returns: X_OK or ERROR
\*---------------------------------------------------------------------------*/



/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_out_		RESOLUTION				*p_resolution);
/*!<
  \Description: Since resolution buffer size is conflict specific, the conflict 
  provides its sessions with their buffers, so the sessions can remain generic.
  This is called by the conflict's session object and returns the session's 
  resolution buffer
  \Parameters: 
      \- p_conflict : The conflict requested to supply a resolution buffer.
      \- p_resolution : Pointer to the returned resolution buffer.
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ReleaseResolutionBuffer (
		_in_		CONFLICT				*p_conflict,
		_in_		RESOLUTION				*p_resolution);
/*!<
  \Description: Release a resolution buffer previously acquired from a conflict.
  \Parameters: 
      \- p_conflict : The conflict that supplied the resolution buffer
      \- p_resolution : The resolution buffer to release.
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_IsResolved (
		_in_		CONFLICT				*p_conflict,
		_out_		XBOOL					*p_is_resolved);
/*!<
  \Description: Tells if the conflict object represents a conflict situation as 
  specified in 37.
  \Parameters: 
      \- p_conflict : 
      \- p_is_resolved : 
  \Returns: Returns X_OK or X_ERROR if some error occured 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetInfo (
	_in_	CONFLICT			*p_conflict,
	_out_	CONFLICT_INFO	*p_info);
/*!<
	\Description: returns the conflict info as specified in 37.
	\Parameters: 
		\- p_conflict : 
		\- p_info : 
	\Returns: Returns X_OK or X_ERROR if some error occured 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetStringInfo (
										_in_	CONFLICT		*p_conflict,
										_out_	char			*string_info);
/*!<
\Description: returns the conflict string info.
\Parameters: 
\- p_conflict : 
\- string_info : 
\- string_info should not be filled more than STRING_INFO_MAX_LEN characters
\Returns: Returns X_OK or X_ERROR if some error occured 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_BeginConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_out_		XRCM_SESSION_HANDLE		*p_session_handle);
/*!<
  \Description: Called by the external resolver to begin an interactive session with the conflict
  \Parameters: 
      \- p_conflict : The conflict for which to open a session
	  \- client : The client that opened the conflict.
      \- p_session_handle : Session started
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/

 
/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_EndConflictSession (
		_in_		CONFLICT				*p_conflict,
		_in_		XCLIENT_ID				client,
		_in_		XRCM_SESSION_HANDLE		session_handle);
/*!<
  \Description: Closes a resolution session.
  \Parameters: 
	  \- p_conflict : The conflict in which the session was opened.
	  \- client : The client that opened the conflict.
      \- session_handle : Handle to the session to close
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_OpenQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_TYPE			type,
		_in_		XBOOL					consider_resolution,
		_in_		XRCM_QUERY_PARAMETERS*		query_parameters,
		_out_		XRCM_QUERY_HANDLE		*p_query_handle);
/*!<
  \Description: Called by the external resolver to open a query related to an open session
  \Parameters: 
	  \- p_conflict : The conflict in which the session was opened.
      \- session_handle : Handle to the session owning the query
      \- type : type of the query. Should match the conflict type. 
      \- consider_resolution : If true, instructs the CM to consider the 
	  current state of the resolution managed by the session. E.g., if  a 
	  query for basic booking resolution would suggest to delete A and B, and 
	  A was already cancelled by the resolution, then only B will be in the query. 
      \- query_parameters : returned query_parameters.
      \- p_query_handle : returned query handle.
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_CloseQuery (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle);
/*!<
  \Description: Called by the external resolver to close a query
  \Parameters: 
      \- p_query : Query to close
  \Returns: X_OK if request was successfully processed, other XSTATUS return
  values if some error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetNextSets (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						max_sets,
		_out_		XRCM_JOB_SET			jobs[],
		_out_		int						*p_num_sets);
/*!<
  \Description: Called by the external resolver to get the next sets in the query
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
	  \- session_handle : Session that owns the query.
      \- p_query : Query for which to get the sets
      \- max_sets : maximum number of sets to return
      \- jobs[] : the sets to be returned (for each one the behavior is as
	  in QueryGetNextJobs).
      \- p_num_sets : actual number of sets returned
  \Returns: X_OK or ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetPrevSets (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						max_sets,
		_out_		XRCM_JOB_SET			jobs[],
		_out_		int						*p_num_sets);
/*!<
  \Description: Called by the external resolver to get the previous sets 
				in the query.
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
	  \- session_handle : Session that owns the query.
      \- p_query : Query for which to get the sets
      \- max_sets : maximum number of sets to return
      \- jobs[] : the sets to be returned (for each one the behavior is as
	  in QueryGetNextJobs).
      \- p_num_sets : actual number of sets returned
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetNextJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs);
/*!<
  \Description: Called by the external resolver to iterate over the next N jobs in the 
  currently pointed set. (set currently pointed is 0 at beginning, and may be 
  changed as result of calls to CM_GetNextSets). 
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
	  \- session_handle : Session that owns the query.
      \- p_query : Query for which to get the jobs
      \- p_jobs : Inside this struct there is an indication for the number of 
	  jobs requested. 
	  Upon return, this struct will include the Nth next jobs in the set
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetPrevJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_out_	XRCM_JOB_SET			*p_jobs);
/*!<	
  \Description: Called by the external resolver to iterate over the previous N jobs in the 
  currently pointed set. (set currently pointed is 0 at beginning, and may be 
  changed as result of calls to CM_GetNextSets). 
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
	  \- session_handle : Session that owns the query.
      \- p_query : Query for which to get the jobs
      \- p_jobs : Inside this struct there is an indication for the number of 
	  jobs requested. 
	  Upon return, this struct will include the Nth previous jobs in the set
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC	XSTATUS CONFLICT_QueryGetNumSets (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_out_		int						*p_num_sets);
/*!<
  \Description: Return the number of sets in the query
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
	  \- session_handle : Session that owns the query.
      \- p_query : Query for which to get the number of sets
      \- p_num_sets : number of sets in the query
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_QueryGetNumJobs (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_QUERY_HANDLE		query_handle,
		_in_		int						set_index,
		_out_		int						*p_num_jobs);
/*!<
  \Description: 
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
	  \- session_handle : Session that owns the query.
      \- p_query : Query for which to get the number of jobs
      \- set_index : index of the set for which to get the number of jobs
      \- p_num_jobs : number of jobs in the index
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_UpdateResolution(
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle,
		_in_		XRCM_JOB_HANDLE			job,
		_in_		RESOLUTION_ACTION		action,
		_in_		CONFLICT_CANCEL_INFO		*p_info);
/*!<
  \Description: Used by the external resolver to update a session resolution 
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
      \- session_handle : Session for which to update the resolution
      \- job : Job for which to perform the action
      \- action : Cancel or restore
      \- action_type : Directive for the RCM what to do with cancelled job 
	  (e.g., if a booking is canceled in order to settle a booking conflict, 
	  it may be removed, or its priority may be lowered). 
  \Returns: X_OK or ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_ResetResolution (
		_in_		CONFLICT				*p_conflict,
		_in_		XRCM_SESSION_HANDLE		session_handle);
/*!<
  \Description: Used by the external resolver to reset a resolution belonging 
  to a session (i.e. cancel all previous updates)
  \Parameters: 
	  \- p_conflict : The conflict that owns the session.
      \- session_handle : Session for which to reset the resolution
  \Returns: X_OK or ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_RegisterInCM(_in_ CONFLICT *p_conflict);
/*!<
	\Description: Instructs the conflict to register with the CM API open 
	conflicts list.
	\Parameters: 
		\- p_conflict : 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_UnRegisterFromCM(_in_ CONFLICT *p_conflict);
/*!<
	\Description: Instructs the conflict to un-register from the CM API open 
	conflicts list. If the conflict is not registered nothing occurs 
	(not an error).
	\Parameters: 
		\- p_conflict : 
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetExternalHandle (
		_in_		CONFLICT				*p_conflict,
		_out_		XRCM_CONFLICT_HANDLE	*p_handle);
/*!<
  \Description: A conflict has two handles; internal one for the use of the 
  conflict's factory and an exteranl handle which identifies the conflict
  from the outside by the CM API.
  \Parameters: 
      \- p_conflict : Conflict whose handle is sought.
      \- p_handle : Conflict's handle.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_GetFactory (
		_in_		CONFLICT				*p_conflict,
		_out_		CONFLICT_FACTORY		**p_conflict_factory_addr);
/*!<
  \Description: Returns a pointer to the factory that created the conflict
  \Parameters: 
      \- p_conflict : Conflict which factory is sought.
      \- p_conflict_factory_addr : Pointer to the conflict's factory.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CONFLICT_Release (
	_in_	CONFLICT	*p_conflict,
	_in_	XCLIENT_ID	client,
	_out_	XBOOL		*p_unregister);
/*!<
	\Description: releases the reference of given client. This function is 
	called by CM_API after release handle is called.
	\Parameters: 
		\- p_conflict : Conflict which factory is sought.
		\- client : Pointer to the conflict's factory.
		\- p_unregister : The conflict tells the CM_API whether it can 
		unregister the conflict from the CM_API list.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif /* _CONFLICT_H_ */
