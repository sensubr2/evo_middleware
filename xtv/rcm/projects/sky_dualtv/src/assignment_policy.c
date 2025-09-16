/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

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
#include "rcm_proj_defs.h"
#include "rcm_common.h"
#include "assignment_policy.h"
#include "jobs_api.h"
#include "job.h"
#include "recording_job.h"
#include "observed_container.h"
#include "views_manager.h"
#include "contexts_manager.h"
#include "live_job.h"
#include "disk_resource_factory.h"
#include "disk_imm_conf.h"
#include "conflict_policy.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("assignment_policy.c", RCM);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define MAX_AP_CONFLICTING_BG				(2)
#define MAX_AP_CONFLICTING_FG				(1)


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* data for tuner holders view, static to save stack */
static RCM_RESOURCE_USES_ASSIGNMENT static_TunerData;

/* see also Variables after the functions prototypes section. */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS Is3Bg(
					_in_    XRCM_JOB_HANDLE				new_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS Is2FgOnSameDisplay(
					_in_    XRCM_JOB_HANDLE				new_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS IsChannelChangeClash (
					_in_	XRCM_JOB_HANDLE				new_job,
					_out_	XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS IsFgPlusMenu(
					_in_    XRCM_JOB_HANDLE				new_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS GetActiveRecordings(
					_in_	int							max_active_recordings,
					_out_	XRCM_JOB_HANDLE				active_recordings[],
					_out_   int							*num_of_recordings);

PRVFUNC XSTATUS GetActiveBG(
					_in_	int							max_active_recordings,
					_out_	XRCM_JOB_HANDLE				active_recordings[],
					_out_	int							*num_of_recordings);

PRVFUNC XSTATUS GetRecDestId(
					_in_	RCM_JOB						*p_job,
					_out_	XULONG						*dest_id);


PRVFUNC XSTATUS IsFG(
				_in_			RCM_JOB				*p_job,
				_out_			XBOOL				*is_fg);

PRVFUNC XSTATUS IsBgRecordingAllowed(
					_in_	XRCM_JOB_HANDLE				new_job,
					_out_	XRCM_JOB_HANDLE				arr_conf_jobs[],
					_out_	int							*num_of_conf_jobs,
					_out_	XBOOL						*bg_allowed);

PRVFUNC XSTATUS IsFgRecordingAllowed(
					_in_	XRCM_JOB_HANDLE				new_job,
					_in_	XULONG						dest_id,
					_out_	XRCM_JOB_HANDLE				arr_conf_jobs[],
					_out_	int							*num_of_conf_jobs,
					_out_	XBOOL						*fg_allowed);

PRVFUNC int FindHandleInList(
					 _in_	XRCM_JOB_HANDLE				job_handle,
					 _in_	XRCM_JOB_HANDLE				list[],
					 _in_	int							list_size);

PRVFUNC XSTATUS ExtractsRecordingsFromView(
					_in_	RCM_VIEW_ID					view_id,
					_in_	int							max_items,
					_out_	OBC_OBJECT_HANDLE			handles[],
					_out_	int							*p_actual_size);

PRVFUNC XSTATUS CheckFgPlusMenuForLive(
					_in_	XRCM_JOB_HANDLE				live_job_handle,
					_in_	RCM_JOB						*p_live_job,
					_out_	XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS CheckFgPlusMenuForRec(
					_in_	XRCM_JOB_HANDLE				rec_job_handle,
					_in_    RCM_JOB						*p_rec_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS FindOtherLiveSameDestLogicallyHoldingTuner(
					_in_	XRCM_JOB_HANDLE				live_job,
					_out_	XRCM_JOB_HANDLE				*p_other);

PRVFUNC XBOOL AP_JobTypeFilter(
					_in_	RCM_JOB						*p_job,
					_in_	void						*p_view_data,
					_in_	RCM_JOB_TYPE				*p_type);
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* The definition is after the functions prototypes because the array of
function must know the function's names.*/

/* Holds pointer to functions that implement the pre assign hooks. */
static	AP_PRE_ASSIGN_HOOK	AP_PreAssignHooks[] = 
	{Is3Bg, Is2FgOnSameDisplay, IsFgPlusMenu, IsChannelChangeClash};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS AP_FindBestSolution(
    _in_    RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT   *p_to_inspect,
	_out_	JR_CONFIG_REQUIREMENT_ID						  *config_id,
    _out_   RM_CONFIGURATION_ASSIGNMENT               *p_config_assignment)
{
	XDEBUG_DEFINE_FUNC(AP_FindBestSolution)
	XSTATUS stat = X_OK;

	if ( p_to_inspect->num_of_configs > 0 )
	{
		/*NOTE: if there are muliple configuration it choose the first. */
		*p_config_assignment = p_to_inspect->configuration[0];
		p_config_assignment->num_resources =
			p_to_inspect->configuration[0].num_resources;
		*config_id = p_to_inspect->configuration[0].config_id;
	}
	else
	{
		p_config_assignment->num_resources = 0;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS AP_FilterAndSortInstances(
	_in_		XRCM_JOB_HANDLE					job_handle,
	_in_		RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_request,
	_in_out_    RM_RESOURCE_ASSIGNMENT_SET     *p_possible_assignment)
{
	XDEBUG_DEFINE_FUNC(AP_FilterAndSortInstances)

	XSTATUS						stat = X_OK;
	int							i;
	int							filtered_indedx = F_ASSIGN_METHOD_UNDEF;
	ASSIGN_METHOD				best_result = 0;
	RM_RESOURCE_ASSIGNMENT		*p_current_resource;
	XQUOTA_PART_HANDLE			xquotaPartId;
	XULONG						freeSize;
	XULONG						maxFreeSize = 0;
	int							temp_best_resource_pos = 0;
	XBOOL						bDiskFound = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_TYPE	device_type;

	XDEBUG_ASSERT( p_possible_assignment->num_resources <= MAX_RESOURCE_INSTANCES_ALL );
	/*for convenience */
	p_current_resource = p_possible_assignment->resource_assignment;
	if (p_current_resource->resource.resource_identifier.resource_type != F_RCM_RESOURCE_TYPE_DISK) {
		/* finds the best assign_result among the possible instances */
		for ( i = 0; i < p_possible_assignment->num_resources; ++i )
		{
			if ( best_result < p_current_resource[i].assign_result )
			{
				best_result = p_current_resource[i].assign_result;
			}
		}

		/*find all the instances that have best assign-result*/
		for ( i = 0; i < p_possible_assignment->num_resources; ++i )
		{
			if ( (p_current_resource[i].assign_result & best_result) == best_result )
			{
				p_current_resource[filtered_indedx] = p_current_resource[i];
				++filtered_indedx;
			}
		}
		/*update num of resources in the filtered assignment*/
		p_possible_assignment->num_resources = filtered_indedx;
	}
	else {
		/* for disk resource, first - check if the request is for a specific instance */
		if (p_resource_request->resource_identifier.instance_id !=
			RCM_RESOURCE_INSTANCE_ID_ILLEGAL) 
		{
			for ( i = 0; i < p_possible_assignment->num_resources; ++i )
			{
				if (p_current_resource[i].resource.resource_identifier.instance_id == p_resource_request->resource_identifier.instance_id) {
					bDiskFound = XTRUE;
					temp_best_resource_pos = i;
					XDEBUG_LOW_REPORT_1(0u, "The disk instance 0x%x is the required instance by the job and will be assigned", p_resource_request->resource_identifier.instance_id); 
					break;
				}
			}

			if (!bDiskFound) {
				/* choose the internal-disk instead of the required instance which is not available */
				for ( i = 0; i < p_possible_assignment->num_resources; ++i )
				{
					stat = DF_GetInstanceDeviceType(p_current_resource[i].resource.resource_identifier.instance_id, &device_type);
					XERR_OK_AB(stat);

					if (device_type == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) {
						bDiskFound = XTRUE;
						temp_best_resource_pos = i;
						XDEBUG_LOW_REPORT_2(0u, "The required disk instance (0x%x) is currently not available. Choosing the internal-disk (id 0x%x) instead.", p_resource_request->resource_identifier.instance_id, 
							p_current_resource[i].resource.resource_identifier.instance_id); 
						break;
					}
				}			
				/* if the internal-disk is also not available (i.e. full) - choose other available disk according to free space */
				XDEBUG_LOW_REPORT_1(0u, "The required disk instance (0x%x) is currently not available and also no internal-disk. Other instance will be assigned according to free space", p_resource_request->resource_identifier.instance_id); 
			}			
		}

		if (!bDiskFound) {
			/* sort the instances according to free space */
			for ( i = 0; i < p_possible_assignment->num_resources; ++i )
			{
				stat = RM_GetDiskQuotaPartId(p_current_resource[i].resource.resource_identifier.instance_id, &xquotaPartId);
				XERR_OK_AB(stat);

				stat = XQUOTA_GetFreeSizeInKB(xquotaPartId, &freeSize);
				XERR_OK_AB(stat);

				/* Find the max free size among the quota-parts */
				if ( maxFreeSize < freeSize )
				{
					maxFreeSize = freeSize;
					temp_best_resource_pos = i;
				}			
			}
		}

		/*set the one instance with the maximum free size - as the chosen instance */
		p_current_resource[0] = p_current_resource[temp_best_resource_pos];
		p_possible_assignment->num_resources = 1;
		XDEBUG_LOW_REPORT_1(0u, "The chosen disk-instance is 0x%x", p_current_resource[0].resource.resource_identifier.instance_id);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS AP_GetPreAssignHooks(
	_out_   AP_PRE_ASSIGN_HOOK	**p_hooks,
				_out_	int						*num_of_hooks)
{
	XDEBUG_DEFINE_FUNC(AP_GetPolicyRules)

	*p_hooks = AP_PreAssignHooks;
	*num_of_hooks = sizeof(AP_PreAssignHooks) / sizeof(AP_PreAssignHooks[0]);
	XDEBUG_ASSERT(*num_of_hooks <= MAX_PRE_ASSIGN_HOOKS);
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS AP_GetPostAssignHooks(
	_out_   AP_POST_ASSIGN_HOOK	**p_hooks,
	_out_	int					*num_of_hooks)
{
	XDEBUG_DEFINE_FUNC(AP_GetPostAssignHooks)

	*p_hooks = XNULL;
	*num_of_hooks = 0;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS AP_FindBestDiskImmResolution(
	_in_		DISK_IMM_CONFLICT			*p_conf_arr,
	_in_		int							num_of_conflicts,
	_out_		DISK_IMM_CONFLICT			**p_selectedConf)
{
	XDEBUG_DEFINE_FUNC(AP_FindBestDiskImmResolution)

	XSTATUS			stat = X_OK;
	int i;
	XRCM_JOB_HANDLE lp_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL			is_lp_for_delete = XFALSE;
	RCM_JOB			*lp_job;
	RCM_JOB			*curr_job;
	int				comp_result;

	XDEBUG_ASSERT(num_of_conflicts > 0);

	*p_selectedConf = XNULL;

	/* default filtering: only according to first canceled job in each conflict */ 
	for (i=0; i<num_of_conflicts; i++) {
		if (p_conf_arr[i].simulation.canceled_jobs_num != 0) {
			stat = JOBS_GetJobByHandle(p_conf_arr[i].simulation.canceled_jobs_arr[0],&curr_job);
			XERR_OK_AB(stat);

			if (lp_job_handle != XRCM_JOB_HANDLE_ILLEGAL) {				
				/* compare 2 jobs according to cancellation type (stop/delete) */
				if (p_conf_arr->simulation.for_delete_arr[0] && is_lp_for_delete) {
					/* both job are stored events to be deleted */
					stat = CP_CompareJobs(lp_job, curr_job, E_CP_COMPARISON_TYPE_DISK_IMM_STORED, &comp_result);
					XERR_OK_AB(stat);
				}
				else {
					/* at least one of the compared jobs is active */
					stat = CP_CompareJobs(lp_job, curr_job, E_CP_COMPARISON_TYPE_DISK_IMM_ACTIVE, &comp_result);
					XERR_OK_AB(stat);
				}

				/* check comparison result */
				if (comp_result > 0) {
					/* curr_job is with lower priority. set it as lp_job. */
					lp_job_handle = p_conf_arr[i].simulation.canceled_jobs_arr[0];
					lp_job = curr_job;
					is_lp_for_delete = p_conf_arr[i].simulation.for_delete_arr[0];
					*p_selectedConf = &(p_conf_arr[i]);
				}
			}
			else {
				/* initial lp_job */
				lp_job_handle = p_conf_arr[i].simulation.canceled_jobs_arr[0];
				lp_job = curr_job;
				is_lp_for_delete = p_conf_arr[i].simulation.for_delete_arr[0];
				*p_selectedConf = &(p_conf_arr[i]);
			}
		}
	}

	if (*p_selectedConf == XNULL) {
		/* should not happen: all conflicts have no canceled-job. select first conflict arbitrarily */
		*p_selectedConf = &(p_conf_arr[0]);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Is3Bg(
						_in_	XRCM_JOB_HANDLE			new_job,
						_out_	XBOOL					*is_violated,
						_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
/*!<
  \Description: Checks if the job can be assigned without violation of the 3-BG
  policy rule which says : "no more than 2 BG recording are allowed in the 
  system."
 
 \Parameters: 
      \- p_job : Pointer to the job.
      \- is_violated : Indicates whether execution of the job will violate 3-BG
      rule or not.
	  \- p_conf_info : Information about the conflict. 
	  see definition of RM_ASSIGN_RESOURCES_CONFLICT_INFO
  \Returns: X_OK when no problems occurred
			X_ERROR	otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Is3Bg)
	
	XSTATUS				stat = X_OK;
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
	XBOOL				bg_allowed = XFALSE;
	int					num_of_conf_jobs = 0;
	RCM_JOB				*p_job = XNULL;
	REC_JOB_STRATEGY	recording_strategy = E_REC_JOB_STRATEGY_UNDEF;
	
	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job, &p_job);
	XERR_AB(stat==X_OK);
	stat = JOB_GetType(p_job, &job_type);
	XERR_AB( (job_type > E_RCM_JOB_TYPE_UNDEF) && (job_type < E_RCM_JOB_TYPE_LAST) );
	XERR_AB(stat==X_OK);

	if ( job_type == E_RCM_JOB_TYPE_RECORDING )
	{
		/* Check if the job is BG */
		stat = RECORDING_JOB_GetStrategy(p_job, &recording_strategy);
		XERR_OK_AB(stat);

		if (recording_strategy == E_REC_JOB_STRATEGY_RECORD &&
			XFALSE == REC_IsFg(p_job))
		{
			/*Check if this BG can run in the system. */
			stat = IsBgRecordingAllowed(new_job, p_conf_info->jobs,
				&num_of_conf_jobs, &bg_allowed);
			XERR_AB(stat==X_OK);
			if ( bg_allowed == XFALSE )
			{
				p_conf_info->rule_id =
					E_AP_CONFLICT_SPECIAL_RULE_THREE_BG;
				p_conf_info->num_of_jobs = num_of_conf_jobs;
				*is_violated = XTRUE;
			}
		}
	}/*if job_type == recording. */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Is2FgOnSameDisplay(
					_in_    XRCM_JOB_HANDLE				new_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
/*!<
  \Description: Checks if the job can be assigned without violation of the 
  2-FG-on-same-display policy rule which says : "Only 1 FG recording can be
  associate with each display.

  \Parameters:
      \- p_job : Pointer to the job.
      \- is_violated : Indicates whether execution of the job will violate s-FG
      rule or not.
	  \- p_conf_info : Information about the conflict. 
	  see definition of RM_ASSIGN_RESOURCES_CONFLICT_INFO
  \Returns: X_OK when no problems occurred
			X_ERROR	otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Is2FgOnSameDisplay)

	XSTATUS				stat = X_OK;
	RCM_JOB_TYPE		job_type;
	XBOOL				fg_allowed;
	XBOOL				is_fg;
	XULONG				dest_id;
	RCM_JOB				*p_job;

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;
	
	stat = JOBS_GetJobByHandle(new_job, &p_job);
	XERR_AB(stat==X_OK);

	stat = JOB_GetType(p_job, &job_type);
	XERR_AB(stat==X_OK);

	/* Only if the new job is FG recording. */
	if ( job_type == E_RCM_JOB_TYPE_RECORDING )
	{
	    /* Check if the recording job is FG. */
        	stat = IsFG(p_job, &is_fg);
	        XERR_AB(stat == X_OK);
		/* If the job isn't a FG. */
		if ( is_fg == XFALSE )
		{
		    return X_OK;
		}
	
		stat = GetRecDestId(p_job, &dest_id);
	XERR_AB(stat==X_OK);
	
		stat = IsFgRecordingAllowed(new_job, dest_id, p_conf_info->jobs,
			&p_conf_info->num_of_jobs, &fg_allowed);
		if ( fg_allowed == XFALSE )
	{
			p_conf_info->rule_id =	
				E_AP_CONFLICT_SPECIAL_RULE_TWO_FG_SAME_DISPLAY;
			*is_violated = XTRUE;
		}
	}
	
	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsChannelChangeClash (
						_in_	XRCM_JOB_HANDLE					new_job,
						_out_	XBOOL							*is_violated,
						_out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info)
/*!<
  \Description: Checks if the system is in 'channel change'. Meaning that live
  job requests for resources while another live job exists in the system.
  \Parameters:
      \- new_job : Handle of the new job.
      \- is_violated : True if the system is in channel change.
      \- p_conf_info : Contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
						_out_	PRE_ASSIGN_RULE_VIOLATION			*p_conf_info)
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsChannelChangeClash)

	XSTATUS					stat = X_OK;
	XRCM_JOB_HANDLE		other_live;
	RCM_JOB					*p_job = XNULL;
	RCM_JOB_TYPE			job_type = E_RCM_JOB_TYPE_UNDEF;

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job, &p_job);
	XERR_AB(stat==X_OK);

	stat = JOB_GetType(p_job, &job_type);
	XERR_AB(stat==X_OK);

	/* If the new job is not live the this is not a channel change situation. */
	if ( job_type == E_RCM_JOB_TYPE_LIVE )
	{
		stat = FindOtherLiveSameDestLogicallyHoldingTuner(new_job, &other_live);
		XERR_OK_AB(stat);

		if(other_live != XRCM_JOB_HANDLE_ILLEGAL)
	{
		p_conf_info->rule_id = E_AP_CONFLICT_CHANNEL_CHANGE;
		p_conf_info->num_of_jobs = 1;
			p_conf_info->jobs[0] = other_live;
		*is_violated = XTRUE;
	}
		}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsFgPlusMenu(
					_in_    XRCM_JOB_HANDLE				new_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
/*!<
  \Description: Checks if the job can be assigned without violation the rule
  that says: "Jobs on different services can't be associated with the same 
  display." (Even if there is another free tuner). 
  E.g. There are 2 BG Live viewing + 1 FG in the system. The viewer presses the 
  TV-Guide button.In such a case we returned a conflict.
  
  \Parameters:
      \- new_job : Pointer to the job.
      \- is_violated : Indicates whether execution of the job will violate a
	  specific rule (as described in 'description').
	  \- p_conf_info : Information about the conflict. 
	  see definition of RM_ASSIGN_RESOURCES_CONFLICT_INFO
  \Returns: X_OK when no problems occurred
			X_ERROR	otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsFgPlusMenu)

	XSTATUS				stat = X_OK;
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB				*p_job = XNULL;
	
	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job, &p_job);
	XERR_AB(stat==X_OK);

	stat = JOB_GetType(p_job, &job_type);
	XERR_AB(stat==X_OK);

	if ( job_type == E_RCM_JOB_TYPE_LIVE )
	{
		stat = CheckFgPlusMenuForLive(new_job, p_job, is_violated, p_conf_info);
		XERR_OK_AB(stat);
	}
	else if ( job_type == E_RCM_JOB_TYPE_RECORDING )
		{
		stat = CheckFgPlusMenuForRec(new_job, p_job, is_violated, p_conf_info);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsBgRecordingAllowed(
				_in_			XRCM_JOB_HANDLE		new_job,
				_out_			XRCM_JOB_HANDLE		arr_conf_jobs[],
				_out_           int					*num_of_conf_jobs,
				_out_			XBOOL				*bg_allowed)
/*!<
  \Description: Checks if a new BG is allowed to run. No more than 2 BG can 
	run in DualTv project.
  \Parameters: 
	  \- arr_conf_jobs : Array of job-handles, contains the conflicting jobs.
	  \- num_of_conf_jobs : Actual number of conflicting jobs.
      \- bg_allowed : Indicates whether new BG allow to run.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsBgRecordingAllowed)

	XSTATUS				stat;
	XBOOL				is_new_active = XFALSE;
	int					i = 0;
	XRCM_JOB_HANDLE		active_recordings[MAX_JOBS_ACTIVE_BG];
	int					num_of_recordings = 0;
	
	/* Safe init */
	*bg_allowed = XFALSE;
	*num_of_conf_jobs = 0;

	stat = GetActiveBG(MAX_JOBS_ACTIVE_BG, active_recordings,
		&num_of_recordings);
	XERR_AB(stat == X_OK);

	for ( i = 0; i < num_of_recordings; ++i)
	{
		if(new_job == active_recordings[i])
		{
			is_new_active = XTRUE;
		}
		else
		{
			/* ensuring there's enough place to hold the conflicting jobs */
			XERR_AB(*num_of_conf_jobs < MAX_AP_CONFLICTING_JOBS);

			arr_conf_jobs[*num_of_conf_jobs] = active_recordings[i];
			(*num_of_conf_jobs)++;
		}
	}
			
	/* if the new job is not already in the list, it means it also wants to 
	become BG, there fore the num of BGs would increase in one */
	if(!is_new_active)
	{
		num_of_recordings++;
	}

	/* if the number of bgs is under or equal to the allowed maximum, it means 
	that it is allowed to add another BG */
	if(num_of_recordings <= MAX_AP_CONFLICTING_BG)
	{
		*bg_allowed = XTRUE;
		*num_of_conf_jobs = 0;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsFgRecordingAllowed(
				_in_			XRCM_JOB_HANDLE		new_job,
				_in_			XULONG				dest_id,
				_out_			XRCM_JOB_HANDLE		arr_conf_jobs[],
				_out_           int					*num_of_conf_jobs,
				_out_			XBOOL				*fg_allowed)
/*!<
  \Description: Checks if a new FG recording can run on dest_id. 
	The assignment policy rule says: No more than one FG recording on each 
	display can run in DualTv project.
  \Parameters: 
	  \- dest_id : destination id, on which the FG recording want to run.
	  \- max_conflicting_jobs : Maximum jobs that may be conflicted.
	  \- arr_conf_jobs : Array of job-handles, contains the conflicting jobs.
	  \- num_of_conf_jobs : Actual number of conflicting jobs.
      \- fg_allowed : Indicates whether new BG allow to run.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsFgRecordingAllowed)
	
	XSTATUS				stat;
	RCM_JOB				*p_temp_job;
#ifdef DEBUG
	RCM_JOB_TYPE		temp_job_type;
#endif
	XRCM_JOB_HANDLE		active_recordings[MAX_ACTIVE_RECORDINGS];
	int					num_of_recordings;
	int					i;
	XBOOL				is_fg;
	XULONG				temp_dest_id;
	
	/* Safe init if there is no conflict these are the returned values*/
	*num_of_conf_jobs = 0;
	*fg_allowed = XTRUE;
	
	stat = GetActiveRecordings(MAX_ACTIVE_RECORDINGS, active_recordings,
		&num_of_recordings);
	XERR_AB(stat == X_OK);
	
	/* If the new_job is not in the active_recording list, OR
	The amount of active recording reached its upper limit.*/
	if ( (FindHandleInList(new_job, active_recordings, num_of_recordings) < 0)
		&& ( num_of_recordings >= MAX_AP_CONFLICTING_FG ))

	{
		for ( i = 0; i < num_of_recordings; ++i)
		{
			stat = JOBS_GetJobByHandle(active_recordings[i], &p_temp_job);
			XERR_AB(stat == X_OK);
	
#ifdef DEBUG
			stat = JOB_GetType (p_temp_job, &temp_job_type);
			XERR_AB(stat == X_OK);
			XDEBUG_ASSERT(temp_job_type == E_RCM_JOB_TYPE_RECORDING);
#endif

			/* Get recording job display */
			stat = GetRecDestId(p_temp_job, &temp_dest_id);
			XERR_AB(stat == X_OK);

			/* Make sure this is the FG recording on same display */
			stat = IsFG(p_temp_job, &is_fg);
			XERR_AB(stat == X_OK);

			if ( (is_fg == XTRUE) && (temp_dest_id == dest_id) )
			{	
				XERR_AB( *num_of_conf_jobs < MAX_AP_CONFLICTING_FG );
				/* found second FG on same display */
				/* Set the out parameters. */
				arr_conf_jobs[*num_of_conf_jobs] =  active_recordings[i];
				++(*num_of_conf_jobs);
				*fg_allowed = XFALSE;
				break;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetActiveRecordings(
				_in_			int					max_active_recordings,
				_out_			XRCM_JOB_HANDLE		active_recordings[],
				_out_           int					*num_of_recordings)
/*!<
  \Description: Returns array of handles fro the active recordings in the
  system.
  \Parameters: 
	  \- max_active_recordings : Maximum jobs that may be active recordings.
	  \- active_recordings : Array of active recording's handles.
	  \- num_of_recordings : Actual number of active recordings.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetActiveRecordings)
	
	XSTATUS stat = X_OK;

	stat = ExtractsRecordingsFromView(E_RCM_VIEW_ACTIVE_RECORDINGS_ID, 
		max_active_recordings, active_recordings, num_of_recordings);
	XERR_AB(stat == X_OK);
	
	XDEBUG_EXIT_POINT;
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetActiveBG(
				_in_			int					max_active_recordings,
				_out_			XRCM_JOB_HANDLE		active_recordings[],
				_out_           int					*num_of_recordings)
/*!<
  \Description: Returns array of handles of the active BG.
  system.
  \Parameters: 
	  \- max_active_recordings : array size.
	  \- active_recordings : Array of active recording's handles.
	  \- num_of_recordings : Actual number of active recordings.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetActiveBG)
	
	XSTATUS stat = X_OK;

	stat = ExtractsRecordingsFromView(E_RCM_VIEW_ACTIVE_BG_ID, 
		max_active_recordings, active_recordings, num_of_recordings);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsFG(
				_in_			RCM_JOB				*p_job,
				_out_			XBOOL				*is_fg)
/*!<
  \Description: Checks if the given job is a FG recording.
  \Parameters: 
	  \- p_job : Pointer to job to be checked.
	  \- is_fg : When XTRUE => the job is FG else it is XFALSE.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsFG)
	
	XSTATUS				stat = X_OK;
	REC_JOB_STRATEGY	rec_job_strategy = E_REC_JOB_STRATEGY_UNDEF;
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;

	/* Safe init */
	*is_fg = XFALSE;

	/* Make sure this a recording job */
	stat = JOB_GetType (p_job, &job_type);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT (job_type == E_RCM_JOB_TYPE_RECORDING);

	stat = RECORDING_JOB_GetStrategy(p_job, &rec_job_strategy);
	XERR_AB(stat == X_OK);
	
	if (rec_job_strategy == E_REC_JOB_STRATEGY_RECORD && REC_IsFg(p_job))
	{
		*is_fg = XTRUE;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int FindHandleInList(
							 _in_ XRCM_JOB_HANDLE	job_handle,
							 _in_ XRCM_JOB_HANDLE	list[],
							 _in_ int				list_size)
/*!<
  \Description: Finds the given handle in the list. negative value if not
  found.
  \Parameters: 
	  \- handle		: handle to find
	  \- list		: array of handles.
	  \- list_size	: actual size of list
  \Returns: index of the handle >= 0 if found, negative value otherwise.
\*---------------------------------------------------------------------------*/
{
	for(--list_size ; list_size >=0 ; --list_size)
	{
		if(list[list_size] == job_handle)
		{
			break;
		}
	}

	return list_size;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetRecDestId(
				_in_			RCM_JOB				*p_job,
				_out_			XULONG				*dest_id)
/*!<
  \Description: Returns the destination id of the given recording job.
  \Parameters: 
	  \- p_job : Pointer to job to be checked.
	  \- dest_id : The destination id of the job.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetRecDestId)
	
	XSTATUS				stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;

#ifdef DEBUG
	RCM_JOB_TYPE job_type;

	stat = JOB_GetType (p_job, &job_type);
	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);
#endif
	
	/* Get destination id */
	stat = JOB_GetProp (p_job, E_REC_PROP_FG_DEST_ID, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);

	*dest_id = job_prop_val.value.ulongVal;

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ExtractsRecordingsFromView(
	_in_	RCM_VIEW_ID			view_id,
	_in_	int					max_items,
	_out_	OBC_OBJECT_HANDLE	handles[],
	_out_   int					*p_actual_size)
/*!<
	\Description: function meant to extract the contents of shared view and 
	fill the given list with the recordings in it.
	\Parameters: 
		\- view_id			:
		\- max_items		:
		\- handles			:
		\- p_actual_size	:
	\Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtractsRecordingsFromView)

	XSTATUS				stat = X_OK;
	XSTATUS				itr_stat = X_ERROR;
	/* reference variables */
	OBC					obc;
	VIEW_REFERENCE		*p_view_ref;
	/* iterator variables */
	OBC_READ_ITERATOR	itr;
	int					num_returned;
	XBOOL				itr_dirty;
	/* job variables */
	RCM_JOB				*p_job;
	RCM_JOB_TYPE		job_type;
	XRCM_JOB_HANDLE		job_handle;

	/* return values init */
	*p_actual_size = 0;
	XDEBUG_ASSERT(max_items > 0);

	/* open references */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);
	
	stat = VIEWS_MANAGER_GetViewReference(view_id, &p_view_ref);
	XERR_OK_AB(stat);

	/* open the iterator */
	itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	/* read from the iterator */
	do{
		stat = OBC_Iterator_GetNext(
			itr, 1, &job_handle, &num_returned, &itr_dirty);
		XERR_OK_AB(stat);

		if(num_returned > 0)
		{
			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);
			stat = JOB_GetType(p_job, &job_type);
			XERR_OK_AB(stat);

			if(job_type == E_RCM_JOB_TYPE_RECORDING)
			{
				handles[*p_actual_size] = job_handle;
				++(*p_actual_size);
			}
		}
	}while(num_returned > 0 && (*p_actual_size) < max_items);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		stat = (itr_stat != X_OK) ? itr_stat : stat;
	}

	if(stat != X_OK)
	{
		*p_actual_size = 0;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckFgPlusMenuForLive(
					_in_	XRCM_JOB_HANDLE				live_job_handle,
					_in_    RCM_JOB						*p_live_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
/*!<
  \Description: Check if there is a recording job on same display with 
  different service. See additional details in IsFgPlusMenu().
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckFgPlusMenuForLive)
	XSTATUS				stat = X_OK;

	XBOOL				is_fg = XFALSE;
	XBOOL				is_same_service = XFALSE;
	XBOOL				is_same_display = XFALSE;
	XRCM_JOB_HANDLE		active_recordings[MAX_ACTIVE_RECORDINGS];
	int					num_of_recordings = 0;
	RCM_JOB				*p_job = XNULL; /* temp job ptr */
	XULONG				temp_dest_id = 0;
	int					i = 0;

	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = GetActiveRecordings(MAX_ACTIVE_RECORDINGS, active_recordings,
			&num_of_recordings);
	XERR_AB(stat == X_OK);

	/* Loop over the active recordings and check if there is a job that
	associated with same destination as the 'new_job' BUT has a different
	service.*/
	for ( i = 0; i < num_of_recordings; ++i )
	{
		stat = JOBS_GetJobByHandle(active_recordings[i], &p_job);
		XERR_AB(stat == X_OK);

		stat = IsFG(p_job, &is_fg);
		XERR_AB(stat==X_OK);

		if ( is_fg == XTRUE )
		{
			stat = JOBS_IsSameAssociatedDisplay (live_job_handle, active_recordings[i],
				&is_same_display);
			XERR_OK_AB(stat);

			if (is_same_display == XTRUE)
			{
				stat = JOBS_IsSameService(live_job_handle, active_recordings[i], 
					&is_same_service);
				XERR_AB(stat==X_OK);
				if (is_same_service == XFALSE) 
				{
					/* Live + FG on same display but different services - 
					policy rule violation */
					p_conf_info->rule_id =	
						E_AP_CONFLICT_SPECIAL_RULE_FG_WITH_MENU;
					p_conf_info->num_of_jobs = 1;
					p_conf_info->jobs[0] = active_recordings[i];
					*is_violated = XTRUE;
					break; /* Rule is violated. No need to continue checking */

				} /* if not same service */	
			} /* if same display */
		} /* if recording is FG */
	} /* for loop over active recordings */

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckFgPlusMenuForRec(
					_in_	XRCM_JOB_HANDLE				rec_job_handle,
					_in_    RCM_JOB						*p_rec_job,
					_out_   XBOOL						*is_violated,
					_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
/*!<
  \Description: Check if there is a live viewing on same display with 
  different service. See additional details in IsFgPlusMenu().
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckFgPlusMenuForRec)

	XSTATUS			stat = X_OK;
	XSTATUS			view_ref_stat = X_ERROR;
	XSTATUS			itr_stat = X_ERROR;

	XBOOL			is_fg = XFALSE;

	/* OBC variables */
	OBC				obc = XNULL; 
	VIEW_REFERENCE	*p_live_jobs_view_ref = XNULL;
	/* Iterator variables */
	OBC_READ_ITERATOR	itr = XNULL;
	int					num_returned = 0;
	XBOOL				itr_dirty = XFALSE;
	/* Job variables */
	RCM_JOB				*p_live_job = XNULL;
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
	XRCM_JOB_HANDLE		job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	XBOOL				is_logically_holding_tuner = XFALSE;
	XBOOL				is_same_display = XFALSE;
	XBOOL				is_same_service = XFALSE;

	JOB_ASSOCIATION_WITH_RESOURCE		res_association;

	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = IsFG(p_rec_job, &is_fg);
	XERR_OK_AB(stat);

	if (is_fg == XTRUE)
	{
		/* Get obc reference */
		stat = RCM_CONTEXT_GetCurrentOBC(&obc);
		XERR_OK_AB(stat);

		view_ref_stat = VIEWS_MANAGER_GetViewReference (E_RCM_VIEW_LIVE_JOBS_VIEW_ID,
			&p_live_jobs_view_ref);
		stat = view_ref_stat;
		XERR_OK_AB(stat);

		itr_stat = OBC_View_GetIterator (obc, p_live_jobs_view_ref->view, &itr);
		stat = itr_stat;
		XERR_OK_AB(stat);

		stat = OBC_Iterator_GetNext (itr, 1 /* num_next */, &job_handle, 
			&num_returned, &itr_dirty);
		XERR_OK_AB(stat);
		
		while (num_returned == 1)
		{	
			stat = JOBS_GetJobByHandle (job_handle, &p_live_job);
			XERR_OK_AB(stat);
			
			/* Eitan: Check that live is logically holding a tuner */
			res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
			res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
			res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
			res_association.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
			res_association.num_states = 2;
			
			/* Set return value if job is logically holding a tuner */
			stat = JOB_IsAssociatedWithResource(p_live_job, &res_association,
				&is_logically_holding_tuner, XNULL, XNULL);
			XERR_OK_AB(stat);

			if (is_logically_holding_tuner == XTRUE)
			{				
				stat = JOBS_IsSameAssociatedDisplay (rec_job_handle, job_handle, 
					&is_same_display);
				XERR_OK_AB(stat);
				
				if (is_same_display == XTRUE)
				{
					/* Check if jobs are of different service. */
					stat = JOBS_IsSameService (rec_job_handle, job_handle, &is_same_service);
					XERR_OK_AB(stat);
					
					if (is_same_service == XFALSE)
					{
					/* Live + FG on same display but different services - 
						policy rule violation */
						p_conf_info->rule_id =	
							E_AP_CONFLICT_SPECIAL_RULE_FG_WITH_MENU;
						p_conf_info->num_of_jobs = 1;
						p_conf_info->jobs[0] = job_handle;
						*is_violated = XTRUE;
						break; /* Rule is violated. No need to continue checking */
						
					} /* if not same service */
				} /* if same display */
			} /* if live job is logically holding a tuner */
	
			stat = OBC_Iterator_GetNext (itr, 1 /* num_next */, &job_handle, 
				&num_returned, &itr_dirty);
			XERR_OK_AB(stat);
		} /* while */
	} /* if recording job is FG */

	XDEBUG_EXIT_POINT;
	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		stat = (itr_stat != X_OK) ? itr_stat : stat;
	}
	if (view_ref_stat == X_OK)
	{
		view_ref_stat = VIEWS_MANAGER_ReleaseViewReference (p_live_jobs_view_ref);
		stat = (view_ref_stat != X_OK) ? view_ref_stat : stat;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FindOtherLiveSameDestLogicallyHoldingTuner(
					_in_	XRCM_JOB_HANDLE			live_job,
					_out_	XRCM_JOB_HANDLE			*p_other)
/*!<
  \Description: Tells whether there is a live job other than the given one
				on same display which is logically holding a tuner.
  \Parameters: 
      \- live_job : Handle of known live job.
      \- p_other : Valid live job handle if found another live logically 
				   holding a tuner on same display.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FindOtherLiveSameDestLogicallyHoldingTuner)

	XSTATUS				stat = X_OK;
	XSTATUS				enable_stat = X_ERROR;
	XSTATUS				itr_stat = X_ERROR;
	XSTATUS				exit_point_stat = X_ERROR;
	RCM_JOB_TYPE		live_type = E_RCM_JOB_TYPE_LIVE;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC					obc = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	XRCM_JOB_HANDLE		other_job = XRCM_JOB_HANDLE_ILLEGAL;
	int					num_returned = 0;
	XBOOL				is_dirty = XFALSE;
	XBOOL				is_same_display = XFALSE;

	XDEBUG_ASSERT(p_other);

	*p_other = XRCM_JOB_HANDLE_ILLEGAL;

	/* open references */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(
		E_RESOURCE_USE_HOLDERS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

	static_TunerData.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
	static_TunerData.resource_identifier.instance_id =
		RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	static_TunerData.resource_identifier.resource_type =
		F_RCM_RESOURCE_TYPE_TUNER;
	static_TunerData.num_uses = 1;
	static_TunerData.use_assignments[0].resource_use.use_type =
		E_RCM_USE_TYPE_TUNER_TRIVIAL;

	enable_stat = OBC_View_Enable(
		p_view_ref->view, obc, XNULL, &static_TunerData);
	stat = enable_stat;
	XERR_OK_AB(stat);

	itr_stat = OBC_View_GetFilteredIterator(
		obc, p_view_ref->view, &live_type, AP_JobTypeFilter, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	do {
		stat = OBC_Iterator_GetNext(
			itr, 1, &other_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned > 0)
		{
			stat = JOBS_IsSameAssociatedDisplay (live_job, other_job, &is_same_display);
			XERR_OK_AB(stat);

			if ( (is_same_display == XTRUE) &&  (other_job != live_job) )
			{
				*p_other = other_job;
				break;
			}
		}
	} while (num_returned > 0);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		stat = (itr_stat != X_OK) ? itr_stat : stat;
	}

	if(enable_stat == X_OK)
	{
		enable_stat = OBC_View_Disable(p_view_ref->view);
		stat = (enable_stat != X_OK) ? enable_stat : stat;
	}

	if(p_view_ref)
	{
		exit_point_stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
	}

	if(stat != X_OK)
	{
		*p_other = XRCM_JOB_HANDLE_ILLEGAL;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL AP_JobTypeFilter(
	_in_ RCM_JOB		*p_job,
	_in_ void			*p_view_data,
	_in_ RCM_JOB_TYPE	*p_type)
/*!<
  \Description: Filter for an OBC iterator according to job type.
				Returns XTRUE if p_job is of the same type as p_type,
				XFALSE otherwise.
  \Parameters: 
      \- p_job : Job to check
      \- p_view_data : Not used by function
      \- p_type : Type for comparison.
  \Returns: XTRUE or XERROR - see description.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AP_JobTypeFilter)

	XSTATUS stat = X_OK;
	RCM_JOB_TYPE	job_type;
	XBOOL result = XFALSE;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(*p_type > E_RCM_JOB_TYPE_UNDEF &&
		*p_type < E_RCM_JOB_TYPE_LAST);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if(job_type == *p_type)
	{
		result = XTRUE;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		result = XFALSE;
	}

	return result;
}

