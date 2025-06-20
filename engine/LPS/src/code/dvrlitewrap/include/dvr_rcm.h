/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file dvr_rcm.h
 *  \brief DVR Resource conflict manager.
 *
 *  Interfaces resource conflict manager for DVR lite.
 *
 *  \author pranayj
 *  $Revision:   1.0  $$Date:   Aug 14 2009 16:01:58  $
 *
 */

#ifndef _DVR_RCM_H_
#define _DVR_RCM_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/
 /* system include files */


/* project include files */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_priorities.h"


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */


XSTATUS DVR_RCM_RegisterResolver(
					XCLIENT_ID					client,
					XRCM_RESOLVER_PARAMS_HANDLE	params);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Allows EPG to check to which channels (or possibly other sources)
  		it can tune without conflicts.
    @param[in] p_dest Destination where the source will be displayed
	@param[out] p_tune_options Request result, listing available options and
	  stating if there are any restrictions
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_RCM_GetTuneOptions(
					XLOCATOR 				*p_dest                        /* \XRPC IN */ ,
                    XRCM_TUNE_OPTIONS		*p_tune_options                /* \XRPC OUT */  );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the program ID of a job that represents a catalog
  				entry .
    @param[in] job_handle  The job on which query is performed.
    @param[out] p_prog_id  The program ID corresponding to the specified job.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_RCM_GetCatalogItemProgId(
					XRCM_JOB_HANDLE			job_handle,
					XPROGRAM_ID				*p_prog_id                     /* \XRPC OUT  */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the recording job identified by a give program ID.
@param[in]	prog_id			program id related to the job
@param[out] p_job_handle	Job handle of a recording job that is related to the program id
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_RCM_GetRecordJobByProgId(
					XPROGRAM_ID				prog_id,
					XRCM_JOB_HANDLE			*p_job_handle	/* \XRPC OUT  */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Creates a parameter bag to be used by the caller for setting parameters
for conflict check.

@param[out] p_param_bag Handle to the newly created parameter bag
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_CANT_ALLOCATE	In case that XRCM_MAX_CONFLICT_PARAMS objects have already been
								created and not released.

A parameter bag is an opaque handle that allows its recipient to associate values
to a set of predefined properties related to that parameter bag type.
Later on, the parameter bag can be passed to a function, and the function can check the
parameters set by the caller.

The advantage of using this method rather than passing the parameters through direct parameters,
is that it allows for adding parameters in the future and still keep backwards compatibility by
using default values to parameters that did not exist in previous versions.

This specific parameter bag is passed into the DVR_RCM_GetConflictHandle() function

The caller of this function must release the parameter bag when it is no more required.

*/
XSTATUS DVR_RCM_CreateConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE		*p_param_bag	/* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Releases a previously created parameter bag

@param[in] param_bag Handle of parameter bag to be released
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle

@see DVR_RCM_CreateConflictParams()
*/
XSTATUS DVR_RCM_ReleaseConflictParams(
					XRCM_CONFLICT_PARAMS_HANDLE			param_bag);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the conflict type parameter of the parameter bag to the
conflict type passed as argument.

@param[in] param_bag Handle of parameter bag to be set
@param[in] conflict_type Conflict type to be set
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that there is not such conflict type, or
the conflict type is not supported by DVR_RCM_GetConflictHandle()
*/
XSTATUS DVR_RCM_SetConflictType(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XRCM_CONFLICT_TYPE			conflict_type);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Sets a strategy to apply for the conflict being checked.

@param[in] param_bag	Handle of parameter bag to be set
@param[in] strategy		Strategy to be set
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the strategy cannot be applied
to this conflict type, or that another strategy that excludes the new strategy
was already set.
*/
XSTATUS DVR_RCM_SetConflictStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
                    XRCM_STRATEGY_VAL			strategy);

/*===========================================================================*/
/** @brief Sets the program_id parameter of the parameter bag to the
program id passed as argument.

This function should be used for conflicts that take a program_id as parameter
(see precondition).

@param[in] param_bag Handle of parameter bag to be set
@param[in] program_id program_id to be set
@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set to one of the following:
E_XRCM_TYPE_TUNER_BOOKING
E_XRCM_TYPE_DISK_BOOKING
E_XRCM_TYPE_DISK_SAVE
E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING

@post the program_id value is set

*/
XSTATUS DVR_RCM_SetProgramId(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XPROGRAM_ID					program_id);
/*=========================================================================*/



/*===========================================================================*/
/** @brief Sets the source locator parameter of the parameter bag to the
locator passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] p_source		Locator to be set
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post the locator is set

*/
XSTATUS DVR_RCM_SetLiveSource(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_source		/* \XRPC IN */);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Sets the destination locator parameter of the parameter bag to the
locator passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] p_dest		Locator to be set
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post the locator is set

*/
XSTATUS DVR_RCM_SetLiveDestination(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XLOCATOR					*p_dest		/* \XRPC IN*/);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Sets the strategy parameter of the parameter bag to the strategy
passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] strategy		A bit mask of #XPVR_LIVE_STRATEGY values
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post The strategy value is set

*/
XSTATUS DVR_RCM_SetLiveStrategy(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XULONG          			strategy);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Sets the priority parameter of the parameter bag to the priority
passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag	Handle of parameter bag to be set
@param[in] priority		priority assigned to the live job
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE

@post The priority value is set

*/
XSTATUS DVR_RCM_SetLivePriority(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
	/* TBD!!!!! E_JOB_PRIORITY */ XULONG 		priority);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the physical tuner parameter of the parameter bag to the value
passed as argument.

This function should be used for conflicts over live viewing job
(see precondition).

@param[in] param_bag				Handle of parameter bag to be set
@param[in] specific_physical_tuner	Specific tuner requested in the live request
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre Conflict type was set E_XRCM_TYPE_TUNER_IMMEDIATE
@pre Strategy was set such that F_XPVR_LIVE_STRATEGY_USE_TUNER flag is on.

@post The specific tuner value is set

*/
XSTATUS DVR_RCM_SetSpecificTuner(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						int       					specific_physical_tuner);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets the quota id that the user wants to save a recording to.

This function should be used for conflicts of type E_XRCM_TYPE_DISK_SAVE

@param[in] param_bag				Handle of parameter bag to be set
@param[in] quota_id					id of the quota that the user wants to save a recording to
@return #XSTATUS_OK     Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case the parameter bag is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre Conflict type was set E_XRCM_TYPE_DISK_SAVE
@pre quota_id identifies a valid quota

@post quota id is set to the given quota

*/
XSTATUS DVR_RCM_SetTargetQuota(
						XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
						XQUOTA_ID					quota_id);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Acquires a handle to a conflict, and determines if a conflict exits.
	@param[in] param_bag  parameter bag initialized to contain the information relevant
					for this conflict check.
    @param[in] client  Client who requests the handle. Other clients may receive the
	  				same handle
    @param[out] p_conflict_handle  The handle to the conflict. If conflict does not exist
	  				then #XRCM_CONFLICT_HANDLE_ILLEGAL is returned.
    @param[out] p_exists  Boolean indicating whether a conflict exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_ReleaseConflictHandle()

 	In case a handle was allocated,
  	it is the responsibility of the caller to release the handle by calling
  	DVR_RCM_ReleaseConflictHandle().

	@pre client was registered by calling DVR_RCM_RegisterResolver().
*/
XSTATUS DVR_RCM_GetConflictHandle(
					XRCM_CONFLICT_PARAMS_HANDLE	param_bag,
					XCLIENT_ID					client,
					XRCM_CONFLICT_HANDLE		*p_conflict_handle  /* \XRPC OUT */ ,
					XBOOL						*p_exists			/* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the type of a conflict.

@param[in]	conflict_handle		Handle to the conflict.
@param[out] p_conflict_type		conflict type.

@return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case conflict handle is not a valid handle

*/
XSTATUS DVR_RCM_GetConflictType(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_CONFLICT_TYPE		*p_conflict_type		/* \XRPC OUT */);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Returns disk conflict mode (see definition of E_XRCM_DISK_CONF_MODE)

This function may be used only for conflict of type E_XRCM_TYPE_DISK_IMMEDIATE

    @param[in] conflict_handle  Handle to the conflict.
@param[in]	client				Client that requests this information (answer
								may vary for different clients)
@param[out] p_disk_conf_mode	disk conflict mode (see definition of E_XRCM_DISK_CONF_MODE)

    @return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case conflict handle is not a valid handle
@return #XRCM_ERR_INVALID_PARAMS In case that the precondition is violated

@pre conflict is of type E_XRCM_TYPE_DISK_IMMEDIATE

*/
XSTATUS DVR_RCM_GetDiskConflictMode(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XCLIENT_ID				client,
					E_XRCM_DISK_CONF_MODE	*p_disk_conf_mode		/* \XRPC OUT */);
/*=========================================================================*/

/*===========================================================================*/
/** @brief Releases the conflict handle when it is no longer needed.
    @param[in] conflict_handle  The handle to be released
    @param[in] client  Client who releases the handle. The client must have acquired
	  				the handle beforehand either through DVR_RCM_GetConflictHandle() or by receiving
	  				a notification about that conflict.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_GetConflictHandle()

	All sessions must be closed before making this call.
*/
XSTATUS DVR_RCM_ReleaseConflictHandle(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Checks whether a conflict still exists.
    @param[in] conflict_handle 	The handle to the conflict to be checked.
    @param[out] p_is_resolved		TRUE if the conflict is resolved, FALSE if it still exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

  	The check is not done in the 'session level', but rather on the conflict itself.
  	If a conflict does not exist in the first place, and therefore a handle
  	cannot be acquired, the check is satisfied by failing to acquire a handle.
*/
XSTATUS DVR_RCM_IsResolved(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XBOOL						*p_is_resolved                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Begins a conflict session with RCM.
    @param[in] conflict_handle  The handle of the conflict to which the session belongs.
    @param[in] client  The client (resolver) to whom the session belongs. The client
	  				must have acquired the conflict handle beforehand either by calling
	  				DVR_RCM_GetConflictHandle() or by receiving a message about that conflict.
    @param[out] p_session  The handle to the session.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_EndConflictSession()

 	Multiple sessions may exist
  	simultaneously. Each session has only one resolution, which is accessed using
  	the session handle.
*/
XSTATUS DVR_RCM_BeginConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			*p_session                               /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Ends a conflict session with the RCM.
  	@param[in] conflict_handle  The handle of the conflict to which the session belongs.
	@param[in] client  The client (resolver) to whom the session belongs.
    @param[in] session The handle of the session to end. The client
	  				must have acquired the session handle beforehand by calling
	  				DVR_RCM_BeginConflictSession()
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_BeginConflictSession()

 	All of the conflict
    queries opened by this session should be closed before calling this function.
*/
XSTATUS DVR_RCM_EndConflictSession(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XCLIENT_ID					client,
					XRCM_SESSION_HANDLE			session);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Opens a conflict-related query. The query is created and managed internally.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The handle of the session.
    @param[in] query_type  A project-specific query type.
	@param[in] consider_resolution  Boolean denoting whether to take the current resolution into consideration.
    @param[out] p_query_handle  The handle to the query results. This handle is used as an
	  					iterator over the sets and jobs within the sets.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_CloseQuery()

	The result of
  	the query is a set of sets of jobs (i.e. a 2-dimensional matrix).
  	Naturally, the number of sets may be, and in most simple cases will be, 1. @n@n

	This function allows bi-directional iteration over these sets, as well as
 	bi-directional iteration over jobs within the active set.
  	The fact that it is managed internally allows (according to policy)
  	the result of the query to change dynamically.
  	The reason for separating the query from the conflict (or session), is that although one
  	conflict may have different views, it needs to be resolved as a single conflict. @n@n
	For example, a booking conflict may be resolved by suggesting a single set
  	to the viewer, or by showing all of the events that create the conflict, or by
  	suggesting multiple sets. Yet it is a single conflict.
*/
XSTATUS DVR_RCM_OpenQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_TYPE				query_type,
					XBOOL						consider_resolution,
					XRCM_QUERY_HANDLE			*p_query_handle                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a conflict-related query. The query is created and managed internally.
    @param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The handle of the session.
    @param[in] query_type  A project-specific query type.
    @param[in] consider_resolution  Boolean denoting whether to take the current resolution into consideration.
    @param[out] p_query_handle  The handle to the query results. This handle is used as an
                                    iterator over the sets and jobs within the sets.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_CloseQuery()

    The result of
    the query is a set of sets of jobs (i.e. a 2-dimensional matrix).
    Naturally, the number of sets may be, and in most simple cases will be, 1. @n@n

    This function allows bi-directional iteration over these sets, as well as
    bi-directional iteration over jobs within the active set.
    The fact that it is managed internally allows (according to policy)
    the result of the query to change dynamically.
    The reason for separating the query from the conflict (or session), is that although one
    conflict may have different views, it needs to be resolved as a single conflict. @n@n
    For example, a booking conflict may be resolved by suggesting a single set
    to the viewer, or by showing all of the events that create the conflict, or by
    suggesting multiple sets. Yet it is a single conflict.
*/
XSTATUS DVR_RCM_OpenQueryWithParams(
                                    XRCM_CONFLICT_HANDLE        conflict_handle,
                                    XRCM_SESSION_HANDLE     session_handle,
                                    XRCM_QUERY_TYPE         query_type,
                                    XBOOL                           consider_resolution,
                                    XRCM_QUERY_PARAMETERS*  query_parameters,
                                    XRCM_QUERY_HANDLE       *p_query_handle                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Frees the handle and resources related to this query.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which this query relates.
    @param[in] query_handle  The query to close.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_OpenQuery()
*/
XSTATUS DVR_RCM_CloseQuery(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieve the next n jobs (as defined in #XRCM_JOB_SET) from the
  	current set pointed by 'query_handle'.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle of a specific query.
    @param[in, out] p_jobs  see definition of #XRCM_JOB_SET
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_QueryGetNextSets(), DVR_RCM_QueryGetPrevJobs()
*/
XSTATUS DVR_RCM_QueryGetNextJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs                                /* \XRPC IN OUT */);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Gets the next n sets (and a defined maximum number of jobs for each of them).
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] max_sets  The maximum number of sets to return.
    @param[in,out] p_jobs  The buffers for returning the sets.
    @param[out] p_num_sets  The actual number of sets returned.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_QueryGetNextJobs(), DVR_RCM_QueryGetPrevSets()

	It is possible to advance to the next set by setting
  	max_sets to 1, and then setting the value of max_jobs to 0 inside the set.
*/
XSTATUS DVR_RCM_QueryGetNextSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs                           /* \XRPC IN OUT */ ,
					int							*p_num_sets                       /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the previous n jobs (as defined in #XRCM_JOB_SET) from the
  	current set pointed by 'query_handle'.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle of a specific query.
    @param[in, out] p_jobs  see definition of #XRCM_JOB_SET
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_QueryGetNextJobs(), DVR_RCM_QueryGetPrevSets()
*/
XSTATUS DVR_RCM_QueryGetPrevJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					XRCM_JOB_SET				*p_jobs                                 /* \XRPC IN OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Gets the previous n sets (and a defined maximum number of jobs for each of them).
   	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] max_sets  The maximum number of sets to return.
    @param[in,out] p_jobs  The buffers for returning the sets.
    @param[out] p_num_sets  The actual number of sets returned.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see DVR_RCM_QueryGetPrevJobs(), DVR_RCM_QueryGetNextSets()

 	It is possible to advance to the previous set by setting
  	max_sets to 1, and then setting the value of max_jobs to 0 inside the set.
*/
XSTATUS DVR_RCM_QueryGetPrevSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							max_sets,
					XRCM_JOB_SET				*p_jobs                                     /* \XRPC IN OUT */ ,
					int							*p_num_sets                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns the number of sets in the query.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[out] p_num_sets  The number of sets in the query.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS	DVR_RCM_QueryGetNumSets(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							*p_num_sets                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns the number of jobs in a set.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] set_index  0-based index of the set.
    @param[out] p_num_jobs  The returned value. Only valid if #XSTATUS_OK is returned
    @return #XSTATUS_OK             Upon successful completion (i.e. handle is valid and index exists).
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS	DVR_RCM_QueryGetNumJobs(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_QUERY_HANDLE			query_handle,
					int							set_index,
					int							*p_num_jobs                                  /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Updates the dynamic resolution of the session by adding a job to be cancelled.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to update the resolution.
@param[in] job  The job to be added to the resolution
@param[in] cancel_params See definition of XRCM_CANCEL_PARAMS_HANDLE (for future use).
XRCM_CANCEL_PARAMS_HANDLE_ILLEGAL may be passed.
    @return #XSTATUS_OK             Upon successful completion.
@return #XRCM_ERR_INVALID_HANDLE In case conflict, session or job are not
valid handles. Cancel_params does not have to be valid.
*/
XSTATUS DVR_RCM_AddJobToResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XRCM_CANCEL_PARAMS_HANDLE	cancel_params);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Updates the dynamic resolution of the session by removing a job that was previously added to the resolution.
	@param[in] conflict_handle The conflict to which the session belongs.
	@param[in] session_handle The session for which to update the resolution.
	@param[in] job The job to be removed from the resolution
	@return #XSTATUS_OK Upon successful completion.
	@return #XRCM_ERR_INVALID_HANDLE In case conflict, session or job are not
		valid handles, or in case job handle was not previously included in the resolution.
*/
XSTATUS DVR_RCM_RemoveJobFromResolution(
					XRCM_CONFLICT_HANDLE conflict_handle,
					XRCM_SESSION_HANDLE session_handle,
					XRCM_JOB_HANDLE job);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Empties the resolution set by canceling all the operations done on the resolution until this time.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to reset the resolution.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_RCM_ResetResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Commits the resolution. All the cancelled jobs are cancelled
  				with the appropriate action type.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to commit the resolution.
    @param[in] only_if_resolved  The commit will be executed only if the resolution
	  						resolves the conflict.
    @param[out] is_resolved  TRUE if the resolution resolved the conflict, FALSE
	  					otherwise.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_RCM_CommitResolution(
					XRCM_CONFLICT_HANDLE	conflict_handle,
					XRCM_SESSION_HANDLE		session_handle,
					XBOOL					only_if_resolved,
					XBOOL					*is_resolved                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns whether the resolution - if committed - would resolve the conflict.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to test the resolution.
    @param[out] is_resolved  Indicates whether the resolution resolves the conflict.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS DVR_RCM_TestResolution(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XBOOL						*is_resolved                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Check whether a job was cancelled in a conflict resolution.
    @param[in] conflict_handle  The conflict to which the session belongs
    @param[in] session_handle  The session in which resolution was created
    @param[in] job  Job to check whether it was cancelled in resolution
    @param[out] p_is_cancelled  See description.
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	p_is_cancelled is XTRUE if given job handle was cancelled in resolution,
	i.e. 'job' was previously cancelled by calling DVR_RCM_UpdateResolution() and was not restored since.
	Otherwise p_is_cancelled is XFALSE.
*/
XSTATUS DVR_RCM_ResolutionIsJobCancelled(
					XRCM_CONFLICT_HANDLE		conflict_handle,
					XRCM_SESSION_HANDLE			session_handle,
					XRCM_JOB_HANDLE				job,
					XBOOL						*p_is_cancelled                                /* \XRPC OUT */ );
/*============================================================================*/

/*===========================================================================*/
/** @brief Get the properties of the job.
    @param[in] job  The job to get the property
    @param[in] prop  The property to get
    @param[out] prop  the return property value
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    EPG can use this function to tell RCM how much tuners should be enbaled
*/
XSTATUS DVR_RCM_GetJobPropValue(_in_ XRCM_JOB_HANDLE  job_handle,
                             _in_ XRCM_JOB_PROP prop, _in_out_ XDATA *xdata);
/*============================================================================*/

#endif /* _DVR_RCM_H_ */

