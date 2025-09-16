/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: This file includes definitions and functions of
   the JOBS API.

  \IMPLEMENTATION DETAILS:

\*****************************************************************************/

#ifndef _JOBS_API_H_
#define _JOBS_API_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "rcm.h"
#include "rcm_common.h"
#include "observed_container.h"
#include "contexts_manager.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _RCM_JOB_FACTORY RCM_JOB_FACTORY;

/* An enumeration which defines the status of current requirement of a job.
This is used in assign process to deicde whether to process the assign request */
typedef enum _JOB_REQUIREMENT_STATUS{
	/* Dummy */
	E_JOB_REQUIREMENT_STATUS_UNDEF = 0,
	/* Requirement is valid */
	E_JOB_REQUIREMENT_STATUS_VALID,
	/* Job is in releasing period (which is reflected in its requirement */
	E_JOB_REQUIREMENT_STATUS_RELEASING,
	/* Job has empty requirement */
	E_JOB_REQUIREMENT_STATUS_EMPTY,
	/* Job requires its current assignment */
	E_JOB_REQUIREMENT_STATUS_CURRENT,
	/* Dummy */
	E_JOB_REQUIREMENT_STATUS_LAST
}JOB_REQUIREMENT_STATUS;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define ILLEGAL_QUERY_HANDLE                (0xFFFF)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS	JOBS_Init(void);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS JOBS_ResetFlags(void);
#endif
/*!<
  \Description: Initialization of Jobs data.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS	JOBS_AddJobFactory(_in_	RCM_JOB_FACTORY	*p_jobFactory);
/*!<
  \Description: Used at configuration to add a new type job factory.
  \Parameters:
    p_jobFactory - The new job factory
 \*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_AddJobsClient(
	_in_  RCM_CLIENT_EX		*p_client,
	_out_ RCM_CLIENT_HANDLE	*p_handle);
/*!<
  \Description: Add a new JOBS client.
  \Parameters:
	\- p_client - The client data (such as callback functions)
    \- p_handle - The returned client handle
 \*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetClientByHandle(
	_in_  RCM_CLIENT_HANDLE  clientHandle,
                                       _out_ RCM_CLIENT_EX         *p_client);
/*!<
  \Description: Gets client handle and returns the client data.
  \Parameters:
    client_handle - The client handle
    p_client      - The requested client data (such as callback functions).
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_CreateJob(
	_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
							   _in_	 RCM_CLIENT_HANDLE	clientHandle,
                               _out_ XRCM_JOB_HANDLE     *p_jobHandle);
/*!<
  \Description: Creates a new job object.
  \Parameters:
    param_bag - The handle to the paramaeter bag, which contains relvant 
	parameters to create a new job.
    clientHandle - handle to the client associated with this job.
    p_jobHandle - handle to the new created job.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_CloneJob(
	_in_	XRCM_JOB_HANDLE		job_handle,
	_in_	RCM_CLIENT_HANDLE	client_handle,
	_out_	XRCM_JOB_HANDLE     *p_clone_job_handle);
/*!<
	\Description: Clones the job with given handle and add it to current OBC.
	\Parameters:
		\- job_handle:
		\- client_handle: The client handle of the new job.
		\- p_clone_job_handle:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_SetJobToReferencePoint(
	_in_	XRCM_JOB_HANDLE		job_handle,
	_in_	CONTEXT_REF_POINT	ref_point);
/*!<
	\Description: Calls to set this job to reflect the condition of the job in
	the given reference point.
	\Parameters: 
		\- job_handle: A job in a child context (not default).
		\- ref_point: See contexts manager for definition.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_DestroyJob(_in_ XRCM_JOB_HANDLE jobHandle);
/*!<
  \Description: Destroys job object.
  \Parameters:
    jobHandle - handle of the job to be destroyed.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetJobByHandle( 
	_in_  XRCM_JOB_HANDLE   jobHandle,
								     _out_ RCM_JOB			**p_job);
/*!<
  \Description: Returns the object of requested job.
  \Parameters:
    jobHandle - handle of the job to be found.
    p_job -     the returned job object
 \*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetJobInfo(
	_in_   XRCM_JOB_HANDLE   jobHandle,
								_out_  RCM_JOB_INFO	   *p_info);
/*!<
  \Description: Returns the information of the requested job.
  \Parameters:
    jobHandle - handle of the job
    p_info -     the returned job info
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_SetJobPriority(
									_in_  XRCM_JOB_HANDLE  jobHandle,
									_in_  E_JOB_PRIORITY	priority);
/*!<
  \Description: Set the job priority.
  \Parameters:
    jobHandle - handle of the job
    priority - priority to set 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_IsSameService(
	_in_   XRCM_JOB_HANDLE   jobHandle1,
                                   _in_   XRCM_JOB_HANDLE   jobHandle2,
                                   _out_  XBOOL             *p_isSame);
/*!<
  \Description: Checks whether two jobs are associated with the same service.
  \Parameters:
      \- jobHandle1 : the first job handle to be compared.
      \- jobHandle2 : the second job handle to be compared.
      \- p_isSame : true if the service is same, otherwise false.
  \Returns: X_OK if the two jobs are associated with a service
           X_ERROR if one of the jobs has no associated service.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_IsSameEvent(
	_in_   XRCM_JOB_HANDLE   jobHandle1,
                                 _in_   XRCM_JOB_HANDLE   jobHandle2,
                                 _out_  XBOOL             *p_isSame);
/*!<
  \Description: Checks whether two jobs are of the same event.
  \Parameters:
      \- jobHandle1 : the first job handle to be compared.
      \- jobHandle2 : the second job handle to be compared.
      \- p_isSame : true if the service is same, otherwise false.
  \Returns: X_OK if the two jobs are associated with an event
           X_ERROR if one of the jobs has no associated event.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_IsSameAssociatedDisplay(
	_in_   XRCM_JOB_HANDLE   jobHandle1,
                                             _in_   XRCM_JOB_HANDLE   jobHandle2,
                                             _out_  XBOOL             *p_isSame);
/*!<
  \Description: Checks whether two jobs are of the same associated display.
              (In 2SR and dual decode the associated display is the decoder
              id the job is associated with)
  \Parameters:
      \- jobHandle1 : the first job
      \- jobHandle2 : the second job
      \- p_isSame : TRUE if the jobs are associated with the same display,
                    FALSE if not.
  \Returns: X_OK if the two jobs are associated with a display,
           X_ERROR if associated display is not relevant for one of the jobs.
\===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetContextId(
    _in_   XRCM_JOB_HANDLE  jobHandle,
    _out_  XULONG           *p_ContextId);
/*!<
  \Description: Provides the context id associated with a job.
  \Parameters:
      \- jobHandle   : the job for which context id is requested
      \- p_ContextId : the context id associated with a job
  \Returns: X_OK if context id can be provided for a job,
           X_ERROR if context id is not available for a job.
\===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_UpdateJob( 
	_in_	XRCM_JOB_HANDLE     jobHandle,
 	_in_	JOB_UPDATE_INFO		*p_update_info,
								_out_  JOB_PRIORITY_CHANGE	*p_effect);
/*!<
  \Description: Calls the job with given handle to update. Update can be on 
  specific property or a triggering event. Must be called within an update 
  session (see JOBS_BeginUpdateSession and JOBS_EndUpdateSession)
  \Parameters:
     \- jobHandle : The job to be updated
     \- p_update_info :
     \- p_effect : Returns whether the update effects the job priority.
	 Ignored if XNULL.
  \Returns: X_OK or X_ERROR
 \*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_SetJobClonedChild (_in_ XRCM_JOB_HANDLE job,
									    _in_ XRCM_JOB_HANDLE childJob);
/*!<
  \Description: Set the second job as the cloned job of the first.
  \Parameters:
     \- parentJob: The original job
     \- childJob : The cloned job.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetJobClonedChild (_in_  XRCM_JOB_HANDLE job,
									    _out_ XRCM_JOB_HANDLE *p_childJob);
/*!<
  \Description: Receives job handle and returns the equivalent job in its 
				child context. 
  \Parameters:
     \- parentJob: The original job
     \- childJob : The cloned job.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_SetClonedJobParent (_in_ XRCM_JOB_HANDLE job,
	 									 _in_ XRCM_JOB_HANDLE parentJob);
/*!<
  \Description: Sets the second job as the parent of the first.
  \Parameters:
     \- childJob : The cloned job.
     \- parentJob: The original job
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetClonedJobParent (_in_  XRCM_JOB_HANDLE job,
	 									 _out_ XRCM_JOB_HANDLE *p_parentJob);
/*!<
  \Description: Receives job handle and returns the equivalent job in its 
				parent context. 
	
  \Parameters:
     \- job : The cloned job.
     \- parentJob: The original job
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_PrintJob (_in_   XRCM_JOB_HANDLE jobHandle);
/*!<
  \Description: Implemented in Debug version only.
				Prints all attributes of a a job
  \Parameters:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetPropItemHandle(
								_in_		RCM_JOB_TYPE    type,
								_in_out_	JOB_PROP_INFO	*p_propInfo);
/*!<
  \Description: Returns a handle to a property use instance.
				New handle is set inside p_propInfo.
				It is considered an error to call this for properties that have 
				a single use.
				If there are no instances available then an error is returned.
  \Parameters: 
      \- type : The job type for which the property is queried.
      \- p_propInfo : Property info
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_ReleasePropItemHandle(
								_in_		RCM_JOB_TYPE    type,
								_in_		JOB_PROP_INFO	*p_propInfo);
/*!<
  \Description: Releases previously acquired handles to property use instances.
				It is considered an error to call this for properties that have 
				a single use.
				If all property instances are already free then an error is 
				returned.
  \Parameters: 
      \- this : The job from which the property was queried.
      \- p_propInfo : Property info
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetAssignmentResult(
	_in_	XRCM_JOB_HANDLE					job_handle,
	_out_	RCM_ASSIGNMENT_REQUEST_STATUS	*p_result);
/*!<
	\Description: 
	\Parameters: 
		\- job : 
		\- p_result :
	\Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetRequirementStatus(
	_in_	XRCM_JOB_HANDLE			job_handle,
	_out_	JOB_REQUIREMENT_STATUS	*p_status);
/*!<
	\Description: 
	\Parameters: 
		\- job_handle : 
		\- p_status : The job's requirement status, see enum definition.
	\Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_UpdateDB(_in_	RCM_JOB	*p_job);
/*!<
	\Description: Calls JOBS to update its DB due to a change in given job.
	This function replaces former function registration in the jobs 
	themselves. This function may be called inside JOBS_UpdateJob context.
	\Parameters: 
		\- p_job : 
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	JOBS_ReplaceJob (
				  _in_		XRCM_JOB_HANDLE		orig_job_handle,
				  _in_		RCM_JOB_PARAMS_HANDLE	pbag_handle,
				  _in_		RCM_CLIENT_HANDLE	client_handle,
				  _out_ 	XRCM_JOB_HANDLE		*p_new_job_handle);
/*!<
	\Description: Replace the original job with a new job. The resources of
	the original job are assigned to the new job and the original job is destroyed.
	\Parameters: 
		\- orig_job_handle : Handle of the original job.
		\- pbag_handle : Handle for parameters bag relevant for creating the new job.
		\- client_handle : The client of the new job.
		\- p_new_job_handle : Handle of the newjob.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	JOBS_UpdateJobStrategy (
				  _in_		XRCM_JOB_HANDLE			job_handle,
				  _in_		XULONG					strategy);
/*!<
	\Description: Update the stratgy of the job. 
	\Parameters: 
		\- job_handle : Handle of the  job.
		\- strategy : New strategy for teh job.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif

