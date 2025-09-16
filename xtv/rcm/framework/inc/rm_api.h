/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Facade of the RM (resource manager) component. The RM component
  has the following responsibilities:
	  1. Assignment of resources for job (through their clients), according to
	  project policy. See definition of assignment in rcm.h.
	  2. Receiving notifications from job clients when the resources are 
	  released.
	  3. Receiving notifications from job clients when a job was updated.
	  4. Detecting conflicts when processing 1-3 and gather conflict information
	  for the use of other components of RCM.
	  5. Implementing conflicts resolutions by instructing clients to release
	  resources or to retry requesting assignment.
	  6. Notifying clients to retry upon receiving a released notification
	  that does not create a conflict.
	  7. Hide asynchronous aspects of assignment and release instructions from
	  the client of the RM. Therefore, implementing a conflict resolution
	  allows the implementer (CM) to ignore the 'real' state. 
	Example:
	In prior resolution it was determined that job A deserves a resource (but
	the job did not yet receive it and was not yet notified, because another
	job had to release its resources first).
	In a second conflict resolution, the CM decides that job A should not
	receive resources. The CM does not have to be aware of the actual state of
	job A (whether retry was sent, etc.). It should simply instruct RM to take
	care of the releasing of job A.

\*****************************************************************************/
#ifndef _RM_API_H_
#define _RM_API_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm.h"
#include "rcm_common.h"
#include "rm_common.h"
#include "jobs_api.h" /*this is for JOB_PRIORITY_CHANGE so mabye it should 
move to rcm_common.h" */
#include "job_resources.h"
#include "x37_psched.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum _RM_ASSIGN_RESULT
{
	E_RM_ASSIGN_RESULT_UNDEF = 0,
	/*request can not be achieved */
	E_RM_ASSIGN_RESULT_CONFLICT,
	/*request can be achieved.*/	
	E_RM_ASSIGN_RESULT_NO_CONFLICT,

	E_RM_ASSIGN_RESULT_LAST
}RM_ASSIGN_RESULT;

/* Flags for RM use when committing a conflict resolution */
typedef enum _F_RM_COMMIT_RESOLUTION_FLAGS
{
	F_RM_COMMIT_RESOLUTION_FLAGS_NONE = 0x0,
	/* If set then insturction is internal to RM, i.e. RM does not call
	external API such as retry for the job's client or calling job's
	client to perform the instruction */
	F_RM_COMMIT_RESOLUTION_FLAGS_ASSIGN_CONTEXT = 0x1,
	/* If set then RM calls job's client to retry assigning
	resources for the job */
	F_RM_COMMIT_RESOLUTION_FLAGS_CONFLICT_WINNER = 0x2
} F_RM_COMMIT_RESOLUTION_FLAGS;
typedef XULONG RM_COMMIT_RESOLUTION_FLAGS;


/* A per-job insturction passed from the CM to the RM when committing a
conflict resolution. */
typedef struct _RM_COMMIT_RESOLUTION_JOB_INFO
{
	/* Job's new assignment */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	new_assignment;

	/* For RM use. See RM_COMMIT_RESOLUTION_FLAGS definition */
	RM_COMMIT_RESOLUTION_FLAGS			commit_options;

	/* the instruction to pass to job's client if needed */
	RCM_CLIENT_INSTRUCTION				instruction;

	union
	{
		/* Should be used only when CONFLICT_WINNER flag is set
		to notify RM of new configuration id for the job */
		JR_CONFIG_REQUIREMENT_ID			winning_job_active_config_id;
	} specific;

	/* Flag to handle new assignment*/
	XBOOL dont_handle_new_assignement;

} RM_COMMIT_RESOLUTION_JOB_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RM_Init(void);
/*!<
	\Description: init of RM.
	\Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_AssignJobResources(
	_in_		XRCM_JOB_HANDLE			job_handle,
	_in_out_	EXTENDED_CONFLICT_INFO	*p_conf_info);
/*!<
  \Description: Assigns resources to a specific job.
  \Parameters:
      \- job : Handle of the job that needs resources.
      \- p_result : Indicates whether assigned can be made or not.
	  see definition of RM_ASSIGN_RESULT
      \- p_conf_info : Information about a conflict that occurred when the
	  requested resources can be assigned to job.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_ResourcesReleased(
	_in_		XRCM_JOB_HANDLE						job_handle,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_released_resources,
	_in_out_	EXTENDED_CONFLICT_INFO				*p_conf_info);
/*!<
  \Description: Notifies the RM that job has released resources.
  After releasing RM checks if a conflict arised as a result of the releasing.
   \Parameters:
      \- job : Handle to job that released the resources.
      \- p_released_resources : Resources that were released
      \- p_conf_info : See definition of RM_RESOURCE_RELEASED_CONFLICT_INFO.
  \Returns: X_OK	when no problems occurred.
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_BeginReleasing(
	_in_	XRCM_JOB_HANDLE						job_handle,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_released_resources);
/*!<
  \Description: Notifies the RM that job started to release resource, thus 
  causing the RM to update holding statuses accordingly.
   \Parameters:
      \- job : Handle to job that released the resources.
      \- p_released_resources : Resources that are released
  \Returns: X_OK	when no problems occurred.
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_UpdateResource(
	_in_		RCM_RESOURCE_UPDATE_INFO	*p_info,
	_in_out_	EXTENDED_CONFLICT_INFO	*p_conf_info);
/*!<
  \Description: Notifies RM about changes in a reource.
  RM checks if there a conflict as a result of the update.
  \Parameters: 
      \- p_info : See definition of RCM_RESOURCE_UPDATE_INFO
      \- p_is_conflict : Indicates whether a conflict occurred after the update.
      \- p_conf_info : See definition of RM_CONFLICT_INFO.
  \Returns: X_OK	The update was executed successfully.
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_CommitResolution(
		_in_		RM_COMMIT_RESOLUTION_JOB_INFO				*p_resolution);
/*!<
  \Description: Commits a conflct resolution. Resulotions are either generated 
  by CM automatically or by viewer asynchronouslt. 
  RM examines given resolution. For jobs that lost in the conflict. Subsequent 
  calls form a resolution batch which is termainated by the completeResolution 
  call.
  \Parameters: 
      \- p_resolution : The resolution to commit. see defintion of 
	  RESOLUTION.
  \Returns: X_OK when executed successfully, X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_CompleteResolution(void);
/*!<
	\Description: instructs the RM to complete the last set of commit 
	resolution calls. As result the RM will send all notifications to clients
	buffered from last CompleteResolution call.
	\Returns: X_OK when executed successfully, X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_GetNextInstruction (
	_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator,
	_out_		RCM_CLIENT_INSTRUCTION			*p_instruction,
	_out_		XBOOL							*p_is_valid);
/*!<
	\Description: Returns the next instruction 
	\Parameters: 
		\- instruction_iterator : Iterator over the instructions
		\- p_instruction :		returned instruction
		\- p_is_valid	:		indicates whether an instruction was returned 
		(or else there are no more instructions)
	\Returns:
		- XSTATUS_OK             Upon successful completion.
		- Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_ReleaseInstructionIterator (
	_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator);
/*!<
	\Description: Release a previously acquired instruction_iterator handle.
	\Parameters: 
		\- instruction_iterator : The released iterator handle
	\Returns:
		- XSTATUS_OK             Upon successful completion.
		- Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_GetResourceInstanceInfo(
		_in_		RCM_RESOURCE_TYPE			resource_type,
		_in_		RCM_RESOURCE_INSTANCE_ID	resource_instance_id,
		_in_		RCM_HOST_ID					host_id,
		_in_out_	RM_RESOURCE_QUERY			*p_resource_query);
/*!<
  \Description: Returns information about a resource instance. 
  \Parameters: 
      \- resource_type : The type of resource.
      \- resource_instance_id : The id of the resource.
      \- host_id : The id of the host.
      \- p_resource_query : See definition of RM_RESOURCE_QUERY in rcm_common.h
	  This paramater is _in_out_ because the 'query_type' and 'query_info' 
	  fields are _in_ information and RM should set the values for the 'result'
	  union.
  \Returns: X_OK when no problems occured
			X_ERROR	otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_AddResourceFactory(
			_in_	RESOURCE_FACTORY	*p_factory);
/*!<
  \Description: Adds a resource factory. Each type of resource has a factory.
  The factory is use to create and manage the resource instances.
  \Parameters: 
	  \- p_factory : Pointer to the factory to be added.
  \Returns: X_OK when adding executed without problems.
			X_ERROR	otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RM_AddResourceInstance(
		_in_ RCM_RESOURCE_USES_ASSIGNMENT *p_resource);
/*!<
  \Description: Adds a resource instance. Adds an instance to the appropriate
  Resource Factory. Finding the appropriate factroy is done using the
  identifier of the resource.
  \Parameters: 
      \- p_resource : resource to create;
  \Returns: X_OK when adding executed without problems.
			X_ERROR	otherwise.
\*===========================================================================*/
						
/*===========================================================================*/
PUBFUNC XSTATUS RM_GetDiskQuotaPartId(
									   _in_		RCM_RESOURCE_INSTANCE_ID		diskInstanceId,
									   _out_	XQUOTA_PART_HANDLE				*p_xquotaPartId);
/*!<
\Description: queries the XQUOTA_PART_HANDLE that is mapped to the diskInstanceId.
\Parameters: 
	\-	diskInstanceId : The disk's instance-id for which query is performed.
	\-	p_xquotaPartId : The XQUOTA_PART_HANDLE that is associated with the disk instance.

\Returns:	XSTATUS_OK  when valid XQUOTA_PART_HANDLE returned
			X_ERROR	otherwise.
\*===========================================================================*/


#endif /*_RM_API_H_*/
