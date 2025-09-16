/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:


\*****************************************************************************/

#ifndef _ASSIGNMENT_POLICY_H_
#define _ASSIGNMENT_POLICY_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
/*for recognizing JOB_CONFIGURATION_ASSIGNMENT */
#include "rm_api.h"
/* for recognizing RM_CONFIGURATION_ASSIGNMENT */
#include "rm_common.h"
/*for recognizing JOB_CONFIGURATION_ASSIGNMENTS_TO_INSPECT */
#include "job_resources.h" 
#include "rcm_proj_defs.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*===========================================================================*/
typedef XSTATUS (*AP_PRE_ASSIGN_HOOK) (
	_in_    XRCM_JOB_HANDLE				new_job,
	_out_   XBOOL						*is_violated,
	_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);
/*!<
	\Description: Checks if new_job can run without violate a policy rule.

	\Parameters:
		\- new_job : The new job.
		\- is_violated : Indicates wether a policy rule will be violated if the
		new job will run.
		\- p_conf_info : Information about the policy rule that was violated, and
		about the jobs participating in the conflict.
	\Returns: void
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (*AP_POST_ASSIGN_HOOK) (
	_in_    XRCM_JOB_HANDLE				new_job,
	_in_	RM_CONFIGURATION_ASSIGNMENT	*p_assignment,
	_out_   XBOOL						*is_violated);
/*!<
	\Description: Checks if new_job violates a post assign rule.

	\Parameters:
		\- new_job : The new job.
		\- p_assignment : the RM configuration
		\- is_violated : Indicates wether a policy rule will be violated if the
		new job will run.
	\Returns: void
\*===========================================================================*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS AP_GetPreAssignHooks(
				_out_   AP_PRE_ASSIGN_HOOK		**p_pre_assign_hooks,
				_out_	int						*num_of_rules);
/*!<
  \Description: Returns pointers to functions which are implementation of
  pre assign hooks.

  \Parameters:
      \- p_pre_assign_hooks : Pointer to functions.
      \- num_of_rules : The number of pre assign hooks.
  \Returns: X_OK when no problems occurred
			X_ERROR	otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AP_GetPostAssignHooks(
				_out_   AP_POST_ASSIGN_HOOK		**p_post_assign_hooks,
				_out_	int						*num_of_rules);
/*!<
  \Description: Returns pointers to functions which are implementation of
  post assign hooks.

  \Parameters:
      \- p_post_assign_hooks : Pointer to functions.
      \- num_of_rules : The number of post assign hooks.
  \Returns: X_OK when no problems occurred
			X_ERROR	otherwise.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS AP_FindBestSolution(
     _in_    RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT  *p_to_inspect,
	 _out_	 JR_CONFIG_REQUIREMENT_ID                        *config_id,
     _out_   RM_CONFIGURATION_ASSIGNMENT              *p_config_assignment);
/*!<
  \Description: Find the best configuration-assignment among the configuration-assingment
  -to-inspect.
  \Parameters:
      \- p_to_inspect : Set of poosible configuration-assignments.
      \- p_config_assignment : The chosen configuration-assignment.
  \Returns: X_OK when no problems occurred
			X_ERROR	otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AP_FilterAndSortInstances(
	_in_		XRCM_JOB_HANDLE					job_handle,
		_in_		RCM_RESOURCE_USES_ASSIGNMENT	    *p_resource_request,
        _in_out_    RM_RESOURCE_ASSIGNMENT_SET			*p_possible_assignment);
/*!<
  \Description: Filters the given resources in possible_assignment.
  The filtering is done according to project policy. The functoin finds the best
  instance among the possible instances and return it.
  NOTE: The number of the filtered instances may be greater than 1.
  \Parameters:
	  \- p_resource_request : The job's request for resources
	  \- job_handle : The job that requires resources.
      \- p_possible_assignment : The instances to be filterd.
  \Returns: X_OK when no problems occurred
			X_ERROR	otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS AP_FindBestDiskImmResolution(
	_in_		DISK_IMM_CONFLICT			*p_conf_arr,
	_in_		int							num_of_conflicts,
	_out_		DISK_IMM_CONFLICT			**p_selectedConf);
/*!<
\Description: Finds the best resolution for disk immediate conflict, according to simulation's data
in each conflict in the array. returns pointer to the chosen conflict in the array.
\Parameters:
\- p_conf_arr		: array of conflicts (each conflict represents a possible solution on a different disk-instance).
\- num_of_conflicts : number of conflicts in the array (equivalents to the number of relevant disk-instances)
\- p_selectedConf	: pointer to a chosen conflict in the array.
\Returns: X_OK when no problems occurred
X_ERROR	otherwise.
\*===========================================================================*/

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)

PUBFUNC XSTATUS AP_SortJobs(_in_out_ XRCM_JOB_SET*  p_job_set);
/*!<
   \Description: Sorts given job set according to Tuner Conflict rules.
   Sort is in an descending order.
   \Parameters:
   \- p_job_set : Job set to sort.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
#endif
#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
typedef enum _RCM_CONTEXT_TYPE {
	E_RCM_CONTEXTID_UNDEF = -1,
	E_RCM_CONTEXTID_MAIN,
	E_RCM_CONTEXTID_PIP

}RCM_CONTEXT_TYPE;
#endif

#endif/*_ASSIGNMENT_POLICY_H_*/
