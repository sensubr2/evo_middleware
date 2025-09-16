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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("assignment_policy.c", RCM)

typedef	struct _JOB_INFO
{
	XRCM_JOB_HANDLE		job_handle;
	XULONG				start_time;
	XULONG				end_time;
}JOB_INFO;
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* In secong recording constraint the recordings are divided into sharing 
groups. Each sharing group represent a set of recordings that share a single
tuner. In total there are sharing groups as the number of tuners and 
additional group for the job which issues the current request for a tuner. */
#define MAX_SHARING_GROUPS	(MAX_TUNERS + 1)
#define	MAX_RELEASING_JOBS  (3)
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS IsChannelChangeClash (
				_in_		XRCM_JOB_HANDLE						new_job,
				_out_		XBOOL								*is_violated,
				_out_		PRE_ASSIGN_RULE_VIOLATION			*p_conf_info);

PRVFUNC XSTATUS SecondRecordingRestriction (
	_in_    XRCM_JOB_HANDLE				new_job,
	_out_   XBOOL						*is_violated,
	_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC	XSTATUS	IsRbExistsOnSameService(
					_in_		XRCM_JOB_HANDLE		job,
					_out_		XBOOL				*p_is_exist);

PRVFUNC	XSTATUS	IsLiveViewingExistsOnSameService(
						_in_		XRCM_JOB_HANDLE		job,
						_out_		XBOOL				*p_is_exist);

PRVFUNC XSTATUS FindOtherLiveWithTuner(
				_in_		XRCM_JOB_HANDLE			live_job,
				_out_		XRCM_JOB_HANDLE			*p_other);

PRVFUNC XSTATUS CheckSecondRecordingRestriction(
	_in_		XRCM_JOB_HANDLE	job_handle,
	_in_out_	XRCM_JOB_HANDLE	sharing_groups[],
	_out_		XBOOL			*p_is_second_recording);

PRVFUNC XSTATUS IsRecordingAllowed (
						_in_			XRCM_JOB_HANDLE				new_job,
				        _out_			XBOOL						*is_violated,
				        _out_			PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS CheckBooking(
						_in_	XRCM_JOB_HANDLE		assigned_rec_arr[],
						_in_	XRCM_JOB_HANDLE		new_job,
						_out_	XBOOL				*p_booking_allowed);


PRVFUNC	XSTATUS CalculateNumAssignedTuners (
										_in_    XRCM_JOB_HANDLE	jobs_arr[],
										 _in_    int				num_of_jobs,
										 _out_   int				*p_num_of_relevant_jobs);

PRVFUNC XBOOL AssignedJobsFilter(
									_in_    OBC_OBJECT              obj,
									_in_	void					*p_data,
									_in_    void                    *p_resources);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* The definition is after the functions prototypes because the array of
function must know the function's names.*/

/* Holds pointer to functions that implement the pre assign hooks. */
static	AP_PRE_ASSIGN_HOOK AP_PreAssignHooks[] =
{IsRecordingAllowed,SecondRecordingRestriction, IsChannelChangeClash};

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
	XDEVMAN_LOGICAL_DEVICE_TYPE	device_type;

	XDEBUG_ASSERT( p_possible_assignment->num_resources <= MAX_RESOURCE_INSTANCES_ALL );
	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)job_handle;
	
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

/*---------------------------------------------------------------------------*/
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
	RCM_JOB			*lp_job = XNULL;
	RCM_JOB			*curr_job = XNULL;
	int				comp_result = 0;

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

	/* Check if there are b2b recordings on same service among the active 
	recordnigs plus new job (if it is a recording job) */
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

	itr_stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter,  &itr);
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

			if(current_type == E_RCM_JOB_TYPE_RECORDING)
			{
				/* Only recording jobs are 'interesting' */
				stat = CheckSecondRecordingRestriction(
					current_job, sharing_groups, &local_is_second_rec);
				XERR_OK_AB(stat);

				if(local_is_second_rec == XTRUE)
				{
					is_second_recording_on_channel = XTRUE;
					keep_on = XFALSE;
				}

				if(current_job == new_job)
				{
					is_new_in_holders = XTRUE;
				}
			}
		}/* endif current_job is valid */
	}/* end while keep_on == XTRUE */

	/* Continue to check the hook only if there is b2b on same service*/
	if(is_second_recording_on_channel)
	{
		/* Check if the live is on same service as the b2b recordings.*/
		stat = IsLiveViewingExistsOnSameService(current_job, &live_exists);
		XERR_AB(stat==X_OK);

		/* Check if the RB is on same service as the b2b recordings.*/
		stat = IsRbExistsOnSameService(current_job,&rb_exists);
		XERR_AB(stat==X_OK);

		/* If live or RB is on same service as b2b, the b2b can not have different tuners */
		if(live_exists && !rb_exists)
	{
		*is_violated = XTRUE;
		p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE;
		}/* live_exists || rb exists */
		else
		{	
			XDEBUG_LOW_REPORT_0(0u, "There is no live viewing nor RB");
			/* to avoid non debug warning*/ ;
		}
	}/* if(is_second_recording_on_channel) */
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "There are no b2b recordings on same service");
			/* to avoid non debug warning*/ ;
	}

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	if(enable_stat == X_OK)
	{
		enable_stat = OBC_View_Disable(p_view_ref->view);
		stat = (enable_stat != X_OK) ? enable_stat : stat;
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

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	IsRbExistsOnSameService(
						  _in_		XRCM_JOB_HANDLE		job,
						  _out_		XBOOL				*p_is_exist)
/*!<
  \Description: Checks if there is an active RB on same service as new_job.
  The assumption is that the given job is a recording job.

  \Parameters:
	  \- job : Handle to RCM job. 		
      \- p_is_exist : True when there is an active RB on same service as the
	  given job.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsRbExistsOnSameService)

	XSTATUS					stat = X_OK;
    VIEW_REFERENCE          *p_view_ref = XNULL;
	OBC_READ_ITERATOR		itr = XNULL;
	XRCM_JOB_HANDLE			current_job = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					is_dirty = XFALSE;
	int						num_returned = 0;
	RCM_JOB					*p_job;
	OBC						obc;
	RCM_JOB_TYPE			job_type;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB			*p_job;
		RCM_JOB_TYPE	job_type;

		stat = JOBS_GetJobByHandle(job, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

		XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);
	}
#endif

	*p_is_exist = XFALSE;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ACTIVE_RECORDINGS_ID, &p_view_ref);
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
		XERR_OK_AB(stat);

	do
		{
		stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
			XERR_OK_AB(stat);

		if(num_returned > 0)
			{
			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetType(p_job, &job_type);
				XERR_OK_AB(stat);
				
			if ( job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER )
			{
					stat = JOBS_IsSameService(job, current_job, p_is_exist );
					XERR_OK_AB(stat);
					
					XDEBUG_LOW_REPORT_3(0u, "RB job 0x%x and b2b job 0x%x are %s on same service",current_job, job, ((*p_is_exist == XTRUE)? "" : "NOT") );
				break;
			}
		}
	}while ( (num_returned > 0) && (is_dirty == XFALSE) );

	XDEBUG_EXIT_POINT;

	if (itr != XNULL)
	{
        OBC_View_ReleaseIterator(itr);
	}
    if (p_view_ref != XNULL)
	{
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	XDEBUG_LOW_REPORT_2(0u, "RB %s exists, job handle 0x%x ", ((*p_is_exist == XTRUE)? "" : "does not"), current_job);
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
			XDEBUG_LOW_REPORT_2(0u, "job 0x%x and job 0x%x are b2b on same service", job_handle,sharing_groups[i]); 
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

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	IsLiveViewingExistsOnSameService(
						_in_		XRCM_JOB_HANDLE		job,
						_out_		XBOOL				*p_is_exist)
/*!<
  \Description: Checks if there is a viewing live  in the system. A viewing
  live is live job that its priority is E_JOB_PRIORITY_EPG_SCREENS and its IS_TERM property
  is XFALSE. The assumption is the given job is recording.

  \Parameters:
      \- new_job : The new job in assign.
	  \- p_is_exist : XTRUE, if the live viewing is on same service as new_job.
						otherwise XFALSE.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsLiveViewingExistsOnSameService)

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

	XDEBUG_ASSERT(p_is_exist);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB			*p_job;
		RCM_JOB_TYPE	job_type;

		stat = JOBS_GetJobByHandle(job, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);
	}
#endif

	/* Safe init*/
	*p_is_exist = XFALSE;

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
					stat = JOBS_IsSameService(job, live_job, p_is_exist );
					XERR_OK_AB(stat);

					XDEBUG_LOW_REPORT_3(0u, "Live job 0x%x and b2b job 0x%x are %s on same service",live_job, job, ((*p_is_exist == XTRUE)? "" : "NOT") );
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
		*p_is_exist = XFALSE;
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsRecordingAllowed (
						_in_		XRCM_JOB_HANDLE				new_job,
				        _out_		XBOOL						*is_violated,
				        _out_       PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
/*!<
  \Description: This function meant to enforce the restriction that no more 
				than 2 explicit user recordings in BODY are allowed, unless we are in a 
				special case called(tzav 8) see document 
				"Foxtel and SNT Four-Tunes STU Requirements".
  \Parameters:
      \- new_job : Handle of the new job.
      \- is_violated : True if the constraint is violated.
      \- p_conf_info : contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsRecordingAllowed)

	XSTATUS							stat = X_OK;
	/* status variables for OBC access cleanup, init to error */
	XSTATUS	enable_stat = X_ERROR;
	XSTATUS	itr_stat = X_ERROR;

    VIEW_REFERENCE					 *p_view_ref = XNULL;
	OBC_READ_ITERATOR				itr = XNULL;
	XRCM_JOB_HANDLE					current_job = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL							is_dirty = XFALSE;
	int								num_returned = 0;
	RCM_JOB							*p_job;
	OBC								obc;
	RCM_JOB_TYPE					job_type;
	XRCM_JOB_HANDLE					log_holding_arr[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
	int								num_holding_rec =0;
	XBOOL							booking_allowed = XTRUE;
	int								i = 0;
	int								num_assigned_tuners= 0;
	RCM_JOB_PROPERTY_VALUE			prop_val;

	/* data for the view on all tuner (logical) holders */
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	/* Only if the new job is user explicit recording than 3SR is not allowed. */
	if ( job_type == E_RCM_JOB_TYPE_RECORDING )
	{
		stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

		/* Push events are not relevant for 3sr hook */
		if( ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_PUSH) != 0) )
	{
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x is push event and is not relevant to 3sr hook", new_job);
			return X_OK;
		}

	    /* Get all the jobs that are assigned with tuner (this will prevent also 3sr in PTT) */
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

		itr_stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter,  &itr);
		stat = itr_stat;
			XERR_OK_AB(stat);

		do
		{
			stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
			XERR_OK_AB(stat);
				
			if(num_returned > 0)
			{
				stat = JOBS_GetJobByHandle(current_job, &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetType(p_job, &job_type);
				XERR_OK_AB(stat);

				if ( (job_type == E_RCM_JOB_TYPE_RECORDING) && (current_job != new_job) )
				{
					/* Only explicit user recording events are relveant to this AP rule */
					stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
					XERR_OK_AB(stat);
					/* push event is not relevant for 3sr hook */
					if ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_PUSH) != 0)
					{
						XDEBUG_LOW_REPORT_1(0u, "job 0x%x is push event and is not relevant to 3sr hook",
							current_job);
						continue;
					}
					else
					{
						log_holding_arr[num_holding_rec] = current_job;
						++num_holding_rec;
						XDEBUG_LOW_REPORT_1(0u, "Tuner holder job 0x%x", current_job);
					}
				}
			}
		}while ( (num_returned > 0) && (is_dirty == XFALSE) );
		
		XDEBUG_LOW_REPORT_1(0u, "number of tuenr holders recordings = %d", num_holding_rec);

		/* Recordings on same tuner should be calculated as one MSCQ 53395
		If 3 tuners are assigned to active recordings than we are in 3sr hook situation*/
		stat = CalculateNumAssignedTuners(log_holding_arr , num_holding_rec, &num_assigned_tuners);
		XERR_OK_AB(stat);

		if ( num_assigned_tuners == 2)
		{
			stat = CheckBooking(log_holding_arr, new_job, &booking_allowed);
			XERR_OK_AB(stat);
		}
		if ( (!booking_allowed) || (num_assigned_tuners >= 3) )
		{
			*is_violated = XTRUE;
			p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_3SR;
			p_conf_info->num_of_jobs = num_assigned_tuners;
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x violated rule E_AP_CONFLICT_SPECIAL_RULE_3SR the conflicting jobs are:", new_job);
			/* copy all relevant job */
			for(i = 0; i < num_assigned_tuners; ++i)
			{
				p_conf_info->jobs[i] = log_holding_arr[i];
				XDEBUG_LOW_REPORT_1(0u, "0x%x", p_conf_info->jobs[i]);
			}
		}
	} /* if type == RECORDING */

	XDEBUG_EXIT_POINT;

	if (itr != XNULL)
	{
        OBC_View_ReleaseIterator(itr);
	}

	if(enable_stat == X_OK)
	{
		enable_stat = OBC_View_Disable(p_view_ref->view);
		stat = (enable_stat != X_OK) ? enable_stat : stat;
	}

    if (p_view_ref != XNULL)
	{
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckBooking(
						_in_	XRCM_JOB_HANDLE		assigned_rec_arr[],
						_in_	XRCM_JOB_HANDLE		new_job,
						_out_	XBOOL				*p_booking_allowed)
/*!<
  \Description: This function checks wether all given jobs can be booked.
				Meaning that there are no more than 2 jobs which are overlapped
				in their BODY segment in every point of time.
				ASSUMPTION: assigned_rec_arr contains only 2 recordings.

  \Parameters:
      \- assigned_rec_arr : Array of active recordings.
      \- new_job : Handle of the new job.
      \- p_booking_allowed : XTRUE if bookingis allowed as described in above,
							 otherwise XFALSE.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckBooking)

	XSTATUS					stat = X_OK;
	int						i = 0;
	int						j = 0;
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	prop_val;
	/* array to store the 2 active recordings and the new job */
	JOB_INFO				jobs_arr[3];

	*p_booking_allowed = XFALSE;

	/* Set the jbos array */
	jobs_arr[0].job_handle = assigned_rec_arr[0];
	jobs_arr[1].job_handle = assigned_rec_arr[1];
	jobs_arr[2].job_handle = new_job;
	for ( i = 0; i < 3; ++i )
	{
		JOBS_GetJobByHandle(jobs_arr[i].job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);
		jobs_arr[i].start_time = prop_val.value.ulongVal;

		stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);
		/* duration is in milli seconds*/
		jobs_arr[i].end_time = jobs_arr[i].start_time + (prop_val.value.ulongVal/1000);

		XDEBUG_LOW_REPORT_3(0u, "job 0x%x start time %d end time %d", jobs_arr[i].job_handle,
			jobs_arr[i].start_time, jobs_arr[i].end_time);
	}

	/* Checking overlapping for each pair of jobs within the three jobs in jobs_arr*/
	for ( i = 0; i < 3; ++i )
	{
		for( j = i+1; j < 3; ++j )
		{
			/* if one of the pairs is not overlapped than there is no problem */
			
			XDEBUG_LOW_REPORT_4(0u, "Start time1 %d  start time2 %d end time1 %d end time2 %d",
					jobs_arr[i].start_time, jobs_arr[j].start_time, jobs_arr[i].end_time, jobs_arr[j].end_time);
		
			/* overlapping can be one of the three:
			1. Both events start at the same time
			2. start_time0 < end_time1 <= end_time0
			3. start_time1 < end_time0 <= end_time1 
				if no one of the conditions is true then there is no overlapping
				start_time0 = jobs_arr[i].start_time;
				start_time1 = jobs_arr[j].start_time;
				end_time0 = jobs_arr[i].end_time;
				end_time1 = jobs_arr[j].end_time;*/

			if( !( (jobs_arr[i].start_time < jobs_arr[j].end_time)     && (jobs_arr[j].end_time <= jobs_arr[i].end_time) )
				&& !( (jobs_arr[j].start_time < jobs_arr[i].end_time)	 && (jobs_arr[i].end_time <= jobs_arr[j].end_time) ) ) 
			{
				*p_booking_allowed = XTRUE;
				break;
			}
		}
	}
	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS CalculateNumAssignedTuners (
										_in_    XRCM_JOB_HANDLE	jobs_arr[],
										 _in_    int				num_of_jobs,
										_out_   int				*p_num_assigned_tuners)

/*!<  \Description: Check how many tuner are assigned to given jobs (active recordings)

  \Parameters:
      \- jobs_arr : Array of active recordings.
      \- num_of : Number of jobs in array.
      \- num_of_relevant_jobs : Number of jobs on different services

  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CalculateNumAssignedTuners)

	XSTATUS				stat = X_OK;
	int					i = 0;
	RCM_JOB				*p_job;

	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_res;
	XBOOL				result = XFALSE;

	/* indices */
	int	res_idx = 0;
	int	use_idx = 0;

	*p_num_assigned_tuners = 0;
		
	for ( i = 0; i < num_of_jobs; ++i )
	{
		result = XFALSE;
		/* get the job's assignment*/
		stat = JOBS_GetJobByHandle(jobs_arr[i], &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
				XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "Job 0x%x has %d resources", jobs_arr[i], job_assignment.num_assignments);

		/* iterate over all resource uses in assignment and check for assigned tuners */
		/* loop for each resource in assignment */
		for(res_idx = 0 ; res_idx < job_assignment.num_assignments ; ++res_idx)
				{
			p_res = &(job_assignment.resource_assignments[res_idx]);

			/* loop for each use in resource */
			for(use_idx = 0 ; use_idx < p_res->num_uses ; ++use_idx)
		{
				/* check only uses in assigned state */
				if( (p_res->use_assignments[use_idx].state ==
					E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) &&
					(p_res->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER) )
				{
					result = XTRUE;
					(*p_num_assigned_tuners)++;
					break;
				}/* endif use is assigned */
			}/* end loop for each use in resource */

			if(result)
			{
				break;
		}
		}/* end loop for each resource in assignment */
	}

	XDEBUG_LOW_REPORT_1(0u, "num of assigned tuners %d", *p_num_assigned_tuners);

	XDEBUG_EXIT_POINT;

	return stat;
}
/*===========================================================================*/
PRVFUNC XBOOL AssignedJobsFilter(
    _in_    OBC_OBJECT              obj,
	_in_	void					*p_data,
    _in_    void                    *p_resources)

/*!<
  \Description: For the given job, return XTRUE if the job has tuner in assigned 
  state.
  \Parameters:
      \- obj : the object of the filter (job in this case).
      \- p_data : 
      \- p_resources : 
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AssignedJobsFilter)

	XSTATUS stat = X_OK;
	/* the current job's assignment */
	/* refernce pointers */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_res;
    RCM_JOB                         *p_job = (RCM_JOB*)obj;


	static RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	/* indices */
	int	res_idx;
	int	use_idx;
	/* the filter result */
	XBOOL result = XFALSE;

	
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;
	p_rcm_un_used_var = (char*)p_resources;

	/* get the job's assignment*/
	stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
	XERR_OK_AB(stat);

	/* iterate over all resource uses in assignment and check pending ones */
	/* loop for each resource in assignment */
	for(res_idx = 0 ; res_idx < job_assignment.num_assignments ; ++res_idx)
	{
		p_res = &(job_assignment.resource_assignments[res_idx]);

		/* loop for each use in resource */
		for(use_idx = 0 ; use_idx < p_res->num_uses ; ++use_idx)
		{
			/* check only uses in pending state */
			if( (p_res->use_assignments[use_idx].state ==
				E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) &&
				(p_res->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER) )
			{
				result = XTRUE;
				break;
			}/* endif use is pending */
		}/* end loop for each use in resource */

		if(result)
		{
			break;
		}
	}/* end loop for each resource in assignment */

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		result = XFALSE;
	}

	return result;
}
