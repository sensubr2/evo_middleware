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
#include "resource_uses.h"
#include "plg_configurator_funcs.h"
#include "disk_resource_factory.h"
#include "disk_imm_conf.h"
#include "conflict_policy.h"
#include "xsetup.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("assignment_policy.c", RCM)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* In secong recording constraint the recordings are divided into sharing 
groups. Each sharing group represent a set of recordings that share a single
tuner. In total there are sharing groups as the number of tuners and 
additional group for the job which issues the current request for a tuner. */
#define MAX_SHARING_GROUPS	(MAX_TUNERS + 1)

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS IsChannelChangeClash (
				_in_		XRCM_JOB_HANDLE						new_job,
				_out_		XBOOL								*is_violated,
				_out_		PRE_ASSIGN_RULE_VIOLATION			*p_conf_info);

PRVFUNC XSTATUS IsTwoXsiRequests (
				_in_		XRCM_JOB_HANDLE						new_job,
				_out_		XBOOL								*is_violated,
				_out_		PRE_ASSIGN_RULE_VIOLATION			*p_conf_info);

PRVFUNC XSTATUS IsNewJobXSIAssigned (
	_in_	XRCM_JOB_HANDLE					new_job,
	_in_	RM_CONFIGURATION_ASSIGNMENT		*assignment,
	_out_	XBOOL							*is_violated);

PRVFUNC XSTATUS SecondRecordingRestriction (
	_in_    XRCM_JOB_HANDLE				new_job,
	_out_   XBOOL						*is_violated,
	_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC	XSTATUS	IsLiveViewingExists(
				_out_		XBOOL					*p_is_exits);

PRVFUNC XSTATUS FindOtherLiveWithTuner(
				_in_		XRCM_JOB_HANDLE			live_job,
				_out_		XRCM_JOB_HANDLE			*p_other);

PRVFUNC XSTATUS CheckSecondRecordingRestriction(
	_in_		XRCM_JOB_HANDLE	job_handle,
	_in_out_	XRCM_JOB_HANDLE	sharing_groups[],
	_out_		XBOOL			*p_is_second_recording);

PRVFUNC XSTATUS GetXSIStatus(
	_in_		RCM_JOB			*p_job,
	_out_		LOCATOR_STATUS	*p_status);

PRVFUNC XSTATUS CheckIfResourceIsAssigned(
                _in_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment,
				_out_	XBOOL							*p_are_all_met);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* The definition is after the functions prototypes because the array of
function must know the function's names.*/

/* Holds pointer to functions that implement the pre assign hooks. */
static	AP_PRE_ASSIGN_HOOK AP_PreAssignHooks[] =
{SecondRecordingRestriction, IsChannelChangeClash, IsTwoXsiRequests};

/* Holds pointer to functions that implement the pre assign hooks. */
static	AP_POST_ASSIGN_HOOK AP_PostAssignHooks[] =
{IsNewJobXSIAssigned };


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS AP_FindBestSolution(
    _in_    RM_CONFIGURATION_ASSIGNMENTS_TO_INSPECT   *p_to_inspect,
	_out_	JR_CONFIG_REQUIREMENT_ID						  *config_id,
    _out_   RM_CONFIGURATION_ASSIGNMENT               *p_config_assignment)
{
	/* XDEBUG_DEFINE_FUNC(AP_FindBestSolution) */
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
	XBOOL						is_single_feed = XFALSE;
        XBOOL						is_assigned = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_TYPE	device_type;

	XDEBUG_ASSERT( p_possible_assignment->num_resources <= MAX_RESOURCE_INSTANCES_ALL );
	/*for convenience */
	p_current_resource = p_possible_assignment->resource_assignment;
	/* finds the best assign_result among the possible instances */
	if (p_current_resource->resource.resource_identifier.resource_type != F_RCM_RESOURCE_TYPE_DISK)
    {
		stat = XSETUP_GetSingleTuner(&is_single_feed);
	    if (stat != X_OK )
	    {
			XDEBUG_ERROR_1(0u, "XSETUP_GetSingleTuner returns stat = %d", stat);
			stat = X_OK;
	    }
 		if ( XTRUE == is_single_feed )
		{
			/* If there are more than 1 possible tuner (we are in tuner scope)*/
			if ( p_possible_assignment->num_resources > 1 )
			{
				/* Take the resource instance T1 */
				for ( i = 0; i < p_possible_assignment->num_resources; ++i )
				{
					if ( p_possible_assignment->resource_assignment[i].resource.resource_identifier.instance_id == 1 )
					{
						XDEBUG_LOW_REPORT_0(0u, "T1 was found");
						p_possible_assignment->resource_assignment[0] = p_possible_assignment->resource_assignment[i];
						filtered_indedx = 1;
						is_assigned = XTRUE;
						break;
					}			
				}
			}
		}/* Is single feed*/
		if ( !is_assigned )
		{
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
		}
		/*update num of resources in the filtered assignment*/
		p_possible_assignment->num_resources = filtered_indedx;
	}
	else/* Handling the disk instance */
	{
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

					if (device_type == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL)
					{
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
		if (!bDiskFound)
		{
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
				_out_	int						*num_of_hooks)
{
	XDEBUG_DEFINE_FUNC(AP_GetPostAssignHooks)

	*p_hooks = AP_PostAssignHooks;
	*num_of_hooks = sizeof(AP_PostAssignHooks) / sizeof(AP_PostAssignHooks[0]);
	XDEBUG_ASSERT(*num_of_hooks <= MAX_POST_ASSIGN_HOOKS);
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
PRVFUNC XSTATUS SecondRecordingRestriction (
	_in_    XRCM_JOB_HANDLE				new_job,
	_out_   XBOOL						*is_violated,
	_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
/*!<
  \Description: This function meant to enforce the restriction that two 
  recordings on same channel cannot get tuner unless:
  1. There is NO 'real' live (i.e. live with prioirty 5) in the system.
  2. There is an RB job with tuner.

  Notes:
  1. In case one of the recordings is exclusive (e.g. manual recording), the 
  tuner instance will prevent the sharing.
  2. If the recording is a second one and RB is active, but not on same 
  channel with the recordings, the tuner instance will prevent the sharing.

  \Parameters:
      \- new_job : Handle of the new job.
      \- is_violated : True if the constraint is violated.
      \- p_conf_info : contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SecondRecordingRestriction)

	XSTATUS	stat = X_OK;
	int		i;
	
	/* variables for decision */
	XBOOL live_exists = XFALSE;
	XBOOL rb_exists = XFALSE;
	XBOOL is_second_recording_on_channel = XFALSE;
	XBOOL is_new_in_holders = XFALSE;
	/* variable to decide on iteration control */
	XBOOL keep_on = XTRUE;
	
	/* variables to be used while iterating jobs in view */
	XBOOL			local_is_second_rec;
	XBOOL			is_dirty;
	int				num_returned;
	XRCM_JOB_HANDLE	current_job;
	RCM_JOB			*p_job;
	RCM_JOB_TYPE	current_type;
	
	/* an array to collect representatives from each tuner to check sharing
	possibility */
	XRCM_JOB_HANDLE	sharing_groups[MAX_SHARING_GROUPS];
		
	/* data for the view on all tuner (logical) holders */
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;
	/* references to OBC and view access */
	OBC					obc;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr;
	/* status variables for OBC access cleanup, init to error */
	XSTATUS	enable_stat = X_ERROR;
	XSTATUS	itr_stat = X_ERROR;

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	/* Check if there is live viewing in the system. The result is true if
	there is a live job in this context, thus includes channel change context.*/
	stat = IsLiveViewingExists(&live_exists);
	XERR_AB(stat==X_OK);

	if(live_exists == XFALSE)
	{
		/* no restriction violated */
		return stat;
	}

	for(i = 0 ; i < MAX_SHARING_GROUPS ; ++i)
	{
		sharing_groups[i] = XRCM_JOB_HANDLE_ILLEGAL;
	}

	tuner_trivial.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
	tuner_trivial.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
	tuner_trivial.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	tuner_trivial.num_uses = 1;
	tuner_trivial.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RESOURCE_USE_HOLDERS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

	enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &tuner_trivial);
	stat = enable_stat;
	XERR_OK_AB(stat);

	itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	while(keep_on)
	{
		stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned == 0)
		{
			/* This is the last iteration. Iterator is exahusted */
			current_job = XRCM_JOB_HANDLE_ILLEGAL;
			keep_on = XFALSE;
			
			if(is_new_in_holders == XFALSE)
			{
				/* if the new job was not already found, process it now */
				current_job = new_job;
			}
		}

		if(current_job != XRCM_JOB_HANDLE_ILLEGAL)
		{
			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);
			XDEBUG_ASSERT(p_job);

			stat = JOB_GetType(p_job, &current_type);
			XERR_OK_AB(stat);

			if(current_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
			{
				rb_exists = XTRUE;
				keep_on = XFALSE;
			}
			else if(current_type == E_RCM_JOB_TYPE_RECORDING)
			{
				/* Only recording jobs are 'interesting' */
				stat = CheckSecondRecordingRestriction(
					current_job, sharing_groups, &local_is_second_rec);
				XERR_OK_AB(stat);

				if(local_is_second_rec == XTRUE)
				{
					is_second_recording_on_channel = XTRUE;
				}

				if(current_job == new_job)
				{
					is_new_in_holders = XTRUE;
				}
			}
		}/* endif current_job is valid */
	}/* end while keep_on == XTRUE */

	if(rb_exists == XFALSE && is_second_recording_on_channel == XTRUE)
	{
		*is_violated = XTRUE;
		p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE;
		/* RCM_PATCHES : The set of the conflicted jobs is not updated, since
		nobody is interested in it. */
	}

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if(enable_stat == X_OK)
	{
		stat = OBC_View_Disable(p_view_ref->view);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if(p_view_ref)
	{
		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XDEBUG_ASSERT(stat == X_OK);
	}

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

	XSTATUS			stat = X_OK;
	XRCM_JOB_HANDLE	other_live;
	RCM_JOB			*p_job = XNULL;
	RCM_JOB_TYPE	job_type = E_RCM_JOB_TYPE_UNDEF;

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
		stat = FindOtherLiveWithTuner(new_job, &other_live);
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


PRVFUNC XSTATUS IsTwoXsiRequests (
								  _in_	XRCM_JOB_HANDLE					new_job,
								  _out_	XBOOL							*is_violated,
								  _out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info)
/*!<
\Description: Checks if there are 2 jobs with XSI requests in the system, where one of them is exclusive.
This function is relevant only for DA or LIVE jobs. Because of that, it is assumed that the job has only one resource (tuner)
and its use is in [0].
\Parameters:
\- new_job : Handle of the new job.
\- is_violated : True if the system has 2 XSI requests.
\- p_conf_info : Contains information about the conflict.
\Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsTwoXsiRequests)

	XSTATUS				stat = X_OK;
	OBC					obc;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr;
	RCM_JOB				*p_new_job = XNULL;
	XSTATUS				itr_stat = X_ERROR;
	LOCATOR_STATUS		new_job_loc_status;
	LOCATOR_STATUS		curr_job_loc_status;

	/* jobs iteration variables */
	XRCM_JOB_HANDLE	current_job;
	XBOOL			is_dirty = XFALSE;
	int				num_returned = 0;
	RCM_JOB			*p_current_job = XNULL;
	RCM_RESOURCE_USES_ASSIGNMENT_SET assignment;

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job, &p_new_job);
	XERR_AB(stat == X_OK);

	/* Check if the new job requests XSI (exlcusive or not) */
	stat = GetXSIStatus(p_new_job, &new_job_loc_status);
	XERR_AB(stat == X_OK);

	if (new_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_SHARE || new_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE)
	{
		/* Get the default OBC */
		stat = RCM_CONTEXT_GetCurrentOBC(&obc);
		XERR_OK_AB(stat);
		stat = VIEWS_MANAGER_GetViewReference(E_RCM_DEFAULT_VIEW_ID, &p_view_ref);
		XERR_OK_AB(stat);

		itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
		stat = itr_stat;
		XERR_OK_AB(stat);

		/* Find out if there is another job except the requesting one which is 
		logically holding (PENDING or ASSIGNED) with XSI request */
		do {
			stat = OBC_Iterator_GetNext(
				itr, 1, &current_job, &num_returned, &is_dirty);
			XERR_AB(stat==X_OK);

			if(num_returned > 0)
			{
				if (current_job == new_job)
				{
					continue;
				}

				stat = JOBS_GetJobByHandle(current_job, &p_current_job);
				XERR_AB(stat==X_OK);

				stat = GetXSIStatus(p_current_job, &curr_job_loc_status);
				XERR_AB(stat == X_OK);

				/* the current job has no xsi at all --> continue */
				if ( (curr_job_loc_status != E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE )&& (curr_job_loc_status != E_LOCATOR_STATUS_WITH_XSI_SHARE) )
				{
					continue;
				}
				/* one of the current/new job is XSI exclusive */
                if ( (curr_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE) || (new_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE)  )
				{
					/* now check if the current job is in pending or assigned state */
					stat = JOB_GetCurrentAssignment(p_current_job, &assignment);
						XERR_AB(stat==X_OK);

					if(assignment.num_assignments > 0)
					{
						if(assignment.resource_assignments[0].use_assignments[0].state ==
							E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED ||
							assignment.resource_assignments[0].use_assignments[0].state ==
							E_RCM_USE_ASSIGNMENT_STATE_PENDING)
						{
							p_conf_info->rule_id = E_AP_CONFLICT_2_XSI_REQUESTS;
							*is_violated = XTRUE;
							break;
						}
					}
				}
			}
		} while(num_returned > 0);


	}

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(itr_stat == X_OK);
	}
	return stat;
}

PRVFUNC XSTATUS IsNewJobXSIAssigned (
	_in_	XRCM_JOB_HANDLE					new_job,
	_in_	RM_CONFIGURATION_ASSIGNMENT		*p_assignment,
	_out_	XBOOL							*is_violated
	)
/*!<
  \Description: Checks if there are 2 jobs with XSI requests in the system.
  \Parameters:
      \- new_job : Handle of the new job.
	  \- p_assignment : assignment decided by the assigner algorithm
      \- is_violated : True if the system has 2 XSI requests.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsNewJobXSIAssigned)

	XSTATUS				stat = X_OK;
	XSTATUS				itr_stat = X_ERROR;
	OBC					obc = XNULL;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	RCM_JOB				*p_new_job = XNULL;
	LOCATOR_STATUS		new_job_loc_status;
	LOCATOR_STATUS		curr_job_loc_status;
	XBOOL				is_assigned = XFALSE;

	/* jobs iteration variables */
	XRCM_JOB_HANDLE	current_job;
	XBOOL			is_dirty = XFALSE;
	int				num_returned = 0;
	RCM_JOB			*p_current_job = XNULL;
	RCM_RESOURCE_USES_ASSIGNMENT_SET current_job_assignment;

	/* Safe init */
	*is_violated = XFALSE;
	
	stat = JOBS_GetJobByHandle(new_job, &p_new_job);
	XERR_AB(stat == X_OK);

	/* Check if the new job requests XSI (exlcusive or not) */
	stat = GetXSIStatus(p_new_job, &new_job_loc_status);
	XERR_AB(stat == X_OK);

	if (new_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_SHARE || new_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE)
	{
		stat = CheckIfResourceIsAssigned(p_assignment, &is_assigned);
		XERR_AB(stat == X_OK);
		
		/* Get the default OBC */
		stat = RCM_CONTEXT_GetCurrentOBC(&obc);
		XERR_OK_AB(stat);
		stat = VIEWS_MANAGER_GetViewReference(E_RCM_DEFAULT_VIEW_ID, &p_view_ref);
		XERR_OK_AB(stat);

		itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
		stat = itr_stat;
		XERR_OK_AB(stat);

		/* Find out if there is another job except the requesting one which is 
		assigned or realeasing */
		do {
			stat = OBC_Iterator_GetNext(
				itr, 1, &current_job, &num_returned, &is_dirty);
			XERR_AB(stat == X_OK);

			if(num_returned > 0)
			{
				if (current_job == new_job)
				{
					continue;
				}

				stat = JOBS_GetJobByHandle(current_job, &p_current_job);
				XERR_AB(stat == X_OK);
				
				stat = GetXSIStatus(p_current_job, &curr_job_loc_status);
				XERR_AB(stat == X_OK);

                		/* the current job has no xsi at all --> continue */
				if ( (curr_job_loc_status != E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE )&& (curr_job_loc_status != E_LOCATOR_STATUS_WITH_XSI_SHARE) )
				{
					continue;
				}
				/* one of the current/new job is XSI exclusive */
                if ( (curr_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE) || (new_job_loc_status == E_LOCATOR_STATUS_WITH_XSI_EXCLUSIVE)  )
				{
					/* now check if the current job is in pending or assigned state */
					stat = JOB_GetCurrentAssignment(p_current_job, &current_job_assignment);
						XERR_AB(stat == X_OK);

					if(current_job_assignment.num_assignments > 0)
					{
						/* PENDING state doesn't care */
						/* We check only the use 0 since it's DA or Live jobs and they only have one resource and one use */
						if(current_job_assignment.resource_assignments[0].use_assignments[0].state ==
							E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED ||
							current_job_assignment.resource_assignments[0].use_assignments[0].state ==
							E_RCM_USE_ASSIGNMENT_STATE_RELEASING)
						{
							*is_violated = XTRUE;
							break;
						}
					}
				}
			}
		}while(num_returned > 0);
	}

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(itr_stat == X_OK);
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	IsLiveViewingExists(_out_ XBOOL *p_is_exits)
/*!<
  \Description: Checks if there is a viewing live  in the system. A viewing
  live is live job that its priority is E_JOB_PRIORITY_EPG_SCREENS and its IS_TERM property
  is XFALSE.

  \Parameters:
      \- p_is_exits : True when there is a viewing live in the system.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsLiveViewingExists)

	XSTATUS					stat = X_OK;
	XSTATUS					itr_stat = X_ERROR;
	XRCM_JOB_HANDLE			live_job;
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	OBC						obc;
    VIEW_REFERENCE          *p_view_ref = XNULL;
	OBC_READ_ITERATOR		itr;
	XBOOL					is_dirty = XFALSE;
	int						num_returned = 0;
	XBOOL					is_term = XFALSE;

	XDEBUG_ASSERT(p_is_exits);

	/* Safe init*/
	*p_is_exits = XFALSE;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

	itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	/* Find out if this live is a viewing live according to its priority.
	See definitions in x37_priorities.h file*/
	do {
		stat = OBC_Iterator_GetNext(
			itr, 1, &live_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned > 0)
		{
			stat = JOBS_GetJobByHandle(live_job, &p_job);
			XERR_OK_AB(stat);


			stat = JOB_GetProp(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);
			/* Filter out dummy live job.*/
			if (prop_value.value.boolVal == XTRUE )
			{
				XDEBUG_LOW_REPORT_1(0u, "dummy live job 0x%x ", live_job);
				continue;
			}

			stat = JOB_GetProp(p_job, E_LIVE_PROP_PRIORITY, PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);

			if (prop_value.value.ulongVal >= E_JOB_PRIORITY_EPG_SCREENS)
			{
				stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &is_term);
				XERR_OK_AB(stat);
				
				if ( is_term == XFALSE )
				{
				*p_is_exits = XTRUE;
				break;
			}
				else
				{
					XDEBUG_LOW_REPORT_1(0u, "live job 0x%x is terminated", live_job);
				}
			}
		}
	} while(num_returned > 0);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(itr_stat == X_OK);
	}

    if ( p_view_ref != XNULL ) {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

	if(stat != X_OK)
	{
		*p_is_exits = XFALSE;
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FindOtherLiveWithTuner(
	_in_	XRCM_JOB_HANDLE	live_job,
	_out_	XRCM_JOB_HANDLE	*p_other)
/*!<
	\Description: Tells whether there's a live job other than the given one
	that holds a tuner in ASSIGNED or PENDING mode.
	\Parameters:
		\- live_job : Handle of known live job.
		\- p_other :
	\Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FindOtherLiveWithTuner)

	XSTATUS stat = X_OK;

	/* OBC access variable */
	XSTATUS				itr_stat = X_ERROR;
	OBC					obc;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr;

	/* jobs iteration varibles */
	XRCM_JOB_HANDLE	current_job;
	RCM_JOB			*p_job;
	XBOOL			is_dirty = XFALSE;
	int				num_returned = 0;
	RCM_RESOURCE_USES_ASSIGNMENT_SET assignment;

	/* Safe init*/
	*p_other = XRCM_JOB_HANDLE_ILLEGAL;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

	itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	/* Find out if there is a live job, other than given job, 
	which holds a tuner */
	do {
		stat = OBC_Iterator_GetNext(
			itr, 1, &current_job, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned > 0 && current_job != live_job)
		{
			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetCurrentAssignment(p_job, &assignment);
			XERR_OK_AB(stat);

			if(assignment.num_assignments > 0)
			{
				/* Assumptions on the assignement of a live job */
				XDEBUG_ASSERT(assignment.num_assignments == 1);
				XDEBUG_ASSERT(assignment.resource_assignments[0].
					resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER);
				XDEBUG_ASSERT(assignment.resource_assignments[0].num_uses == 1);
				XDEBUG_ASSERT(assignment.resource_assignments[0].
					use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL);

				if(assignment.resource_assignments[0].use_assignments[0].state ==
					E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED ||
					assignment.resource_assignments[0].use_assignments[0].state ==
					E_RCM_USE_ASSIGNMENT_STATE_PENDING)
				{
					*p_other = current_job;
					break;
				}
			}
		}
	} while(num_returned > 0);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(itr_stat == X_OK);
	}

	if ( p_view_ref != XNULL ) {
		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if(stat != X_OK)
	{
		*p_other = XRCM_JOB_HANDLE_ILLEGAL;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CheckSecondRecordingRestriction(
	_in_		XRCM_JOB_HANDLE	job_handle,
	_in_out_	XRCM_JOB_HANDLE	sharing_groups[],
	_out_		XBOOL			*p_is_second_recording)
/*!<
	\Description: This function checks whether the given job is in one of the
	given sharing groups. If the new job is in one of the groups XTRUE is 
	returned, else a new sharing group is created.
	\Parameters: 
		\- job_handle:
		\- sharing_groups: Assumed to be an array of MAX_SHARING_GROUPS job
		handles.
		\- p_is_second_recording:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(CheckSecondRecordingRestriction)

	RCM_JOB	*p_job;
	XBOOL	is_manual	= XFALSE;
	XSTATUS stat		= X_OK;
	int		i;
	
	/* return value init */
	*p_is_second_recording = XFALSE;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_manual);
	XERR_OK_AB(stat);

	for(i = 0 ; (i < MAX_SHARING_GROUPS) && (is_manual == XFALSE) ; ++i)
	{
		if(sharing_groups[i] == XRCM_JOB_HANDLE_ILLEGAL)
		{
			sharing_groups[i] = job_handle;
			break;
		}

		stat = JOBS_IsSameService(job_handle, sharing_groups[i], p_is_second_recording);
		XERR_OK_AB(stat);

		if((*p_is_second_recording) == XTRUE)
		{
			break;
		}
	}

	/* One of the 'break's must be caught, else it means there are too many 
	sharing groups. */
	XDEBUG_ASSERT(i < MAX_SHARING_GROUPS);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_is_second_recording = XFALSE;
	}

	return stat;
}
/*===========================================================================*/
/*!<
	\Description: This function finds what is the state of the locator, regarding to its XSI
	status. It is relevant only for DA or LIVE jobs!!
	\Parameters: 
		\- job_handle:
		\- sharing_groups: Assumed to be an array of MAX_SHARING_GROUPS job
		handles.
		\- p_is_second_recording:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
PRVFUNC XSTATUS GetXSIStatus(
	_in_		RCM_JOB			*p_job,
	_out_		LOCATOR_STATUS	*p_status)
{

	XDEBUG_DEFINE_FUNC(GetXSIStatus)

	XSTATUS stat		= X_OK;
	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
	XLOCATOR_EVENT		eventLoc;
	XLOCATOR			eventRef;
	PLG_CONFIG_FUNCS	*p_cfg_funcs = XNULL;
	XBOOL				is_null = XFALSE;
	XBOOL				is_event_null = XFALSE;

	/* safe init */
	*p_status = E_LOCATOR_STATUS_NONE;

	stat = JOB_GetType(p_job, &job_type);
	XERR_AB(stat == X_OK);

	if (job_type == E_RCM_JOB_TYPE_LIVE)
	{
		stat = LIVE_JOB_IsSrcLocatorNull(p_job, &is_null);
		XERR_AB(stat == X_OK);
	}
	if (job_type == E_RCM_JOB_TYPE_DATA_ACQUISITION ||
		((job_type == E_RCM_JOB_TYPE_LIVE) && (is_null == XFALSE)))
	{
		/* get the job event */
		stat = JOB_GetEvent(p_job, &eventLoc, &is_event_null);
		XERR_AB(stat == X_OK);
		XDEBUG_ASSERT(is_event_null == XFALSE);

		/* get the locator from the locator event */
		stat = XMW_LOCATOR_MakeFromLocatorEvent_External(&eventLoc, &eventRef);
		XERR_AB(stat == X_OK);

		/* Get project-specific xsi locator flag */
		stat = PLG_CFG_FUNCS_Get(&p_cfg_funcs);
		XERR_AB(stat == X_OK);

		stat = p_cfg_funcs->get_locator_status(&eventRef, p_status);
		XERR_AB(stat == X_OK);
	}
	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckIfResourceIsAssigned(
                _in_    RM_CONFIGURATION_ASSIGNMENT     *p_config_assignment,
				_out_	XBOOL							*p_is_assigned)
/*!<
  \Description: Check if all resources for Live or DA jobs in configuration are with status 
				"Assigned". Assumes configuration has exaclty one resoruce (tuner - since DA and LIVE)
  \Parameters: 
      \- p_config_assignment : Configuration to check
      \- p_are_all_met : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckIfResourceIsAssigned)

	XSTATUS								stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_USE_ASSIGNMENT					*p_use;
	USES_ITERATOR						use_itr = XNULL;

	XDEBUG_ASSERT(p_config_assignment->num_resources == 1);
	
	*p_is_assigned = XTRUE;

	/* For convenience */
	p_resource = &(p_config_assignment->resource_assignment[0].resource);

	stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
	XERR_AB(stat == X_OK);

	while( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
	{
		if(p_use->state != E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
		{
			*p_is_assigned = XFALSE;
			break;
		}
	}

	stat = USES_ITERATOR_Close(use_itr);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

