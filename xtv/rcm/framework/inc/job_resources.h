/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 
  The goals of this module can be defined in two aspects:
	1. What are this job's demands?
	2. What resources are currently allocated to this job?
  The relation between these two questions is clear, a job should hold 
  resources it needs and release others. Defining the current requirement of
  a job is a task of the job itself and the list of allocated resources is
  a kind of service the job resources provides for the RM to know which 
  resources were allocated to this job.
  A job's requirement (JOB_REQUIREMENT) consists of several configurations
  (JOB_CONFIGURATION_REQUIREMENT). Each of these configurations consists of
  a set of resource requirement (JOB_RESOURCES_REQUIREMENT). A single resource
  requirement represents the need of a single instance of resource with the 
  appropriate parameters. The policy of serving a job is to provide a single
  configuration as is (whole or nothing). It is also defined that any job 
  should have at most one provided configuration.

  DEFINITION:
  An ASSIGNMENT UPDATE SESSION is a session defined by openeing and closing 
  calls. Any change in the assignment of a job can be done only within such
  a session. Typically such a session will be created at three scenarios:
  (1) When assigning resources to a job. An active config (see below) will be
  declared and a set of SetResourceAssignmnet calls will be executed after 
  each assigned resource.
  (2) When expropriating/releasing resources of a job, where in the session
  only SetResourceAssignmnet calls will be executed for each released resource.
  (3) After GetUnneccesaryResoures a session will be opened to release all the
  unneeded resources.

  DEFINITION:
  The ACTIVE CONFIGURATION of a job is the configuration the current 
  assignment is ment to satisfy. This configuration can be defined from the
  outside by the RM, who tells JR what configuration it planned to serve or
  by the JR itself. Due to the whole or nothing policy in the allocation of
  a configuration, the active configuration is checked at the end of 
  assignment update session. If the assignment meets the requirement, nothing
  happens, else a new active configuration is calculated by the JR itself.

  A steady state of a job is when the active configuration is fully provided.
  A job must be in steady state unless it is within update session, after the
  end session call the job is back in a steady state. Therefore, all
  calls meant to gain information about the job's requirement and active 
  cofiguration should be called outside changing session, or right in the 
  beginning of such a session.
  It is also forbidden to set resource assignment outside a session, unless 
  the changed resource is in unnecessary state.
  ASSUMPTION: In a single JOB_CONFIGURATION_REQUIREMENT it is forbidden to 
  include two or more resources, which have the same  RCM_RESOURCE_TYPE. 
  This projects on the assignment of a job, which also comply to this rule.

  Releasing Session
  When a job releases a resource use (status is RELEASING) it enters a special
  mode. Until the releasing process is accomplished the job will require only
  dedicated resources. Enter and exit releasing mode is decided in 
  EndAssignmentUpdate.

  ===========================================================================*/
#ifndef _JOB_RESOURCESS_H_
#define _JOB_RESOURCESS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm_common.h"		/* for JOB_RESOURCES_ASSIGNMENT_STATUS */
#include "jobs_api.h"
#include "rcm.h"

/*****************************************************************************\
  \Definitions
\*******************************************************1**********************/

/* Definition of JOB_RESOURCESS object */

typedef struct _JOB_RESOURCES{
	/* See definition at preface */
	JR_CONFIG_REQUIREMENT_ID	active_config;
	
	/* handle of assignment stored in assignment repository, defined in
	"job_resources_private.h" */
	XULONG						assgn_handle;

	/* the id of the current requirement of the job */
	JR_REQUIREMENT_ID			requirement_id;

	/* flag indicates that the job is in release session */
	XUCHAR						flags;
} JOB_RESOURCES;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Init(_out_ JOB_RESOURCES *jr);
/*!<
  \Description: Initializes fields in the jr object.
  \Parameters: 
      \- jr			: this job resource object.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Clone(
	_in_	JOB_RESOURCES *p_jr_source,
	_out_	JOB_RESOURCES *p_jr_dest);
/*!<
  \Description: Clones p_jr_dest by copying the content of p_jr_source to 
  p_jr_dest, and storing it, therefore creating a new assignment handle now 
  being owned by p_jr_dest.

  It is the responsibility of the caller to release assignment handle previously
  owned by the destination job resources object.

  \Parameters: 
	  \- p_jr_source	: original job resources object
      \- p_jr_dest		: cloned job resources object
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_Destruct(_in_ JOB_RESOURCES *jr);
/*!<
  \Description: terminates this JR, this is called when job is terminated,
  \Parameters: 
      \- jr			: this job resource object.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_CleanAssignment(_in_ RCM_JOB *p_job);
/*!<
	\Description: Instructs the JR to clean the assignment of given job such
	that no resources will be assigned/pending/releasing for this job. 
	Required instances are kept.
	Typically called in contexts with clean reference point.
	\Parameters:
		\- p_job :
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetJobRequirement(
	_in_	RCM_JOB			*p_job,
    _out_	JOB_REQUIREMENT *p_requirement);
/*!<
  \Description: Returns the current resource-requirement for job.
  \Parameters: 
      \- p_job		:
      \- requirement : The job resources-requirement.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_SetJobRequirementId(
	_in_	RCM_JOB				*p_job,
    _in_	JR_REQUIREMENT_ID	requirement_id);
/*!<
  \Description: Set the requirement ID of this job, which directly affects 
				The resources required by the job
  \Parameters: 
      \- p_job : The job for which requirement id is set
      \- requirement_id : Requirement id to set.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_SetInstanceRequirement(
	_in_	RCM_JOB							*p_job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_requirement,
	_in_	XBOOL							bOverride);
/*!<
	\Description: sets instance requirement for this job. The job must not be
	in assignment update session and there must not be a resource with same
	type already in the current assignment to this job. The result will be that
	the job will require the uses given in p_requirement. The status of the uses 
	is meaningless.
	\Parameters:
		\- p_job : the job object.
		\- p_requirement : The job resource-instance details.
	\Return: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_BeginAssignmentUpdate(_in_ RCM_JOB *p_job);
/*!<
  \Description: Opens assignment changing session.
  A session consists calls for the current request, changing the active 
  configuration, setting the current assignmnet of resources.
  RESTRICTION: At most one update session allowed in the system at 
  any given time.
  \Parameters: 
      \- p_job :
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_EndAssignmentUpdate(_in_ RCM_JOB *p_job);
/*!<
  \Description: Closes assignment changing session, this call cause the JR to
  reevaluate the job's requirement and the active configuration.
  \Parameters: 
      \- jr : this job resource object.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_SetResourceAssignment(
	_in_	RCM_JOB							*p_job,
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_res_assn);
/*!<
  \Description: Sets a configuration assignment for job.
  \Parameters: 
      \- p_job :
      \- p_res_assn : Details of the changed resource. If the resource
      type does not exist in the current assignment, it is added as is.
      Else, uses that are not currently exist are added, existing uses are changed.
      If the status of a use is 'none' the use is removed. If a resource
      does not have any uses it is removed.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetCurrentAssignment(
	_in_	RCM_JOB								*p_job,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment);
/*!<
  \Description: Returns the currently held resources in a 
  JOB_ASSIGNMENT form.
  \Parameters: 
      \- jr : this job resource object.
      \- p_assignment	: the current assignment.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetUnnecessaryResources(
	_in_	RCM_JOB								*p_job,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses);
/*!<
  \Description: Returns the currently held resources that are not needed by 
  the active configuration. If there isn't any active configuration all held 
  resources are redundant. All returned uses are unneeded and their status is meaningless.
  \Parameters: 
      \- p_job :
      \- p_resource_uses : The configuration to be set.
  \Returns: 
\*===========================================================================*/
                    
/*===========================================================================*/
PUBFUNC XSTATUS JR_SetActiveConfigurationId(
	_in_	RCM_JOB						*p_job,
					_in_	JR_CONFIG_REQUIREMENT_ID	config_id);
/*!<
  \Description: sets the active configuration of the job.
   See definition of active configuration in the purpose section in the head of 
   this file.
  \Parameters: 
      \- p_job
      \- config_id : Id of the active configuration.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetActiveConfigurationId(
	_in_	RCM_JOB						*p_job,
					_in_	JR_CONFIG_REQUIREMENT_ID	*p_config_id);
/*!<
  \Description: Retrieves the active configuration of the job.
   See definition of active configuration in the purpose section in the head of 
   this file.
  \Parameters: 
      \- p_job :
      \- config_id : Id of the job's active configuration.
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_BeginAssignmentProcess(_in_ RCM_JOB *p_job);
/*!<
	\Description: Notifies the JR that assignment process has started to this
	job and its current requirement should be cached.
	\Parameters: 
		\- p_job :
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_EndAssignmentProcess(
	_in_	RCM_JOB							*p_job,
	_out_	RCM_ASSIGNMENT_REQUEST_STATUS	*p_result);
/*!<
	\Description: assuming this call is made at the end of an assignment call,
	the JR returns the result of the assignment process by comparing the 
	requirement in the beginnig of the process to the current assignment in
	the end of the assignment process.
	\Parameters: 
		\- p_result :
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_RequirementChangeTakeEffect(_in_ RCM_JOB *p_job);
/*!<
	\Description: Instructs JR to end the requirement update session of given
	job. Original requirement will take	effect from now on.
	Since there can be a few such events it is legal to call this function for
	a job not in req update session.
	\Parameters: 
		\- p_job :
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JR_GetRequirementStatus(
	_in_	RCM_JOB					*p_job,
	_out_	JOB_REQUIREMENT_STATUS	*p_status);
/*!<
	\Description: See jobs_api.
	\Parameters: 
		\- p_job : 
		\- p_status :
	\Returns: 
\*===========================================================================*/


#endif

