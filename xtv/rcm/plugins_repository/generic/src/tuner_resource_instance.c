/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements the function's virtual table of
  RESOURCE_INSTANCE.

  The Tuner has specific assign algorithm as described below :
	1. Check if the job is enable and doesn't need a specific resource instance
	OR this is the specific instance that the job requires.
	instance.
		if no - return can't assign.
		if no - continue to 2.
	2. Check if all the jobs that are 'logically holding' the instance allow the
	new job to run using this instance.
		if no - return can not assign.
		if yes - go to 3

	4. Check if the jobs that are 'releasing' the instance allow the new job to
	use this instance.
		if yes - return can assign.
		if no - return can assign (Pending).

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rm_common.h"
#include "xt_t048.h"
#include "tuner_resource_instance.h"
#include "job.h"
#include "recording_job.h"
#include "live_job.h"
#include "rcm_proj_defs.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "views_manager.h"
#include "resource_uses.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("tuner_resource_instance.c", RCM)

#define DISABLE		(0)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

#ifdef XTVSER_CLIENT_MAX_LINEAR_SR
#define CLIENT_MAX_LINEAR_SR  XTVSER_CLIENT_MAX_LINEAR_SR
#else
#define CLIENT_MAX_LINEAR_SR  (2)
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/* Private static functions
\*===========================================================================*/

PRVFUNC XBOOL TUNER_INSTANCE_CanAssign(
                 _in_    RESOURCE_INSTANCE				*_this,
				 _in_	 XRCM_JOB_HANDLE					job_handle,
                 _in_    RCM_RESOURCE_USES_ASSIGNMENT    *p_resource_request,
                 _out_   RM_RESOURCE_ASSIGNMENT			*p_resource_assignment);

PRVFUNC XSTATUS	TUNER_INSTANCE_GetResourceInfo(
				_in_		RESOURCE_INSTANCE           *_this,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);

PRVFUNC XSTATUS LogicallyHoldingJobsAllowNewJobToRun(
				_in_	RESOURCE_INSTANCE       *_this,
				_in_	XRCM_JOB_HANDLE			requesting_job,
				_out_	XBOOL					*allow_running,
				_out_	XBOOL					*p_is_holder,
				_out_	XBOOL					*p_other_holders,
				_out_	XBOOL					*p_rb_exists,
				_out_	XBOOL					*p_is_same_service,
				_out_	XBOOL					*p_is_xsi_share);

PRVFUNC XSTATUS ReleasingJobsAllowNewJobToRun(
				_in_	RESOURCE_INSTANCE       *_this,
				_in_	XRCM_JOB_HANDLE			requesting_job,
				_in_	XBOOL					rb_exists,
				_out_	XBOOL					*allow_running,
				_out_   XBOOL					*p_is_channel_change
				#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined(XTVSER_FEATURE_CSER_ENABLE)
				/*new parameter p_is_same_service is added to check the requesting job and
	the releasing job are in same service*/
				, _out_   XBOOL					*p_is_same_service
				#endif
				);

PRVFUNC XSTATUS AllowNewJobToRun(
			    _in_	XRCM_JOB_HANDLE			jobs[],
				_in_	int						num_of_jobs,
				_in_	XRCM_JOB_HANDLE			requesting_job,
				_out_	XBOOL					*allow_running,
				_out_	XBOOL					*p_is_same_service,
				_out_	XBOOL					*p_is_xsi_share);

PRVFUNC XBOOL IsExclusiveLive(_in_ RCM_JOB *p_job);

PRVFUNC XSTATUS IsSameTransportStream(
	_in_   XRCM_JOB_HANDLE   jobHandle1,
	_in_   XRCM_JOB_HANDLE   jobHandle2,
	_out_  XBOOL             *pIsSame);

PRVFUNC XSTATUS TUNER_INSTANCE_CanShareInstanceInternal(
					_in_		XRCM_JOB_HANDLE			requesting_job,
					_in_		XRCM_JOB_HANDLE			holding_job,
					_out_		XBOOL					*p_can_share,
					_out_		XBOOL					*p_is_same_service,
					_out_	XBOOL						*p_is_xsi_share);

PRVFUNC XSTATUS GetLiveXsiStatus(_in_   XRCM_JOB_HANDLE   live_job_handle,
								 _out_	LOCATOR_STATUS	  *p_live_loc_status );

PRVFUNC XSTATUS IsLiveWithXSIShare(_in_   XRCM_JOB_HANDLE   live_job_handle,
								   _out_	XBOOL			*p_is_xsi_share);

PRVFUNC XSTATUS TUNER_INSTANCE_DoesAssignmentViolatesSRRule (
								_in_	XRCM_JOB_HANDLE					new_job_handle,
								_in_	RCM_RESOURCE_INSTANCE_ID		instance_id,
								_out_	XBOOL							*is_violated );

PRVFUNC XSTATUS CalculateNumOfTunerUsed (
						_in_   RCM_VIEW_ID		id,
						_in_out_ XBOOL *tuner_usage,
						_in_out_ XUCHAR *num_of_tuner_used,
						_in_out_ XRCM_JOB_HANDLE *p_participating_jobs);

PRVFUNC XSTATUS RecalculateNumOfTunerUsed (
						_in_   	 XRCM_JOB_HANDLE *p_participating_jobs,
						_in_out_ XUCHAR *num_of_tuner_used );

#ifdef XTVSER_FEATURE_CSER_ENABLE

PRVFUNC XSTATUS TUNER_INSTANCE_INTL_IsCSERBookingType(RCM_JOB *p_job, XBOOL* p_is_cser_booking);

#endif /*XTVSER_FEATURE_CSER_ENABLE*/

PRVFUNC XSTATUS TUNER_INSTANCE_INTL_IsExclusiveJob(RCM_JOB* p_job, XBOOL* p_is_exclusive);

PRVFUNC XBOOL   TUNER_INSTANCE_INTL_IsTimeBasedRecording(_in_ RCM_JOB* p_job);

typedef XSTATUS (*TUNER_INSTANCE_SHARE_HOOK)
    (
        _in_ XRCM_JOB_HANDLE requesting_job,
        _in_ XRCM_JOB_HANDLE holding_job,
        _out_ XBOOL * p_can_share,
        _out_ XBOOL * p_is_same_service,
        _out_ XBOOL * p_is_xsi_share,
        _out_ XBOOL * p_stop_checking
    );

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_INSTANCE_Init(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_tuner,
					_out_	TUNER_INSTANCE					*_this)
{
	/* assign the virtual functions to their implementation	*/
	_this->generic_info.canAssign		= TUNER_INSTANCE_CanAssign;
	_this->generic_info.getResourceInfo	= TUNER_INSTANCE_GetResourceInfo;

	/* Initiate the resource data fields	*/
	_this->generic_info.resource_data.resource_identifier = p_tuner->resource_identifier;
	// The below fields will become proper value within UpdateResource context */
	_this->generic_info.is_enable			= XFALSE;
	_this->tuner_type = XINVALID_FRONTEND;


	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_INSTANCE_CanShareInstance(
					_in_		XRCM_JOB_HANDLE			requesting_job,
					_in_		XRCM_JOB_HANDLE			holding_job,
					_out_		XBOOL				*p_can_share)
{
	XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_CanShareInstance)

	XSTATUS	stat = X_OK;
	XBOOL same_service = XFALSE;
	XBOOL is_xsi_share = XFALSE;

	stat = TUNER_INSTANCE_CanShareInstanceInternal(requesting_job,
																	holding_job,
																	p_can_share,
																	&same_service,
																	&is_xsi_share);
	XERR_OK_AB(stat);

    XDEBUG_HIGH_REPORT_4(0u, "requesting_job 0x%lx, holding_job 0x%lx, can_share %d, same_service %d",
                         requesting_job, holding_job, *p_can_share, same_service);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL TUNER_INSTANCE_CanAssign(
                _in_    RESOURCE_INSTANCE				*_this,
				_in_	XRCM_JOB_HANDLE					job_handle,
                _in_    RCM_RESOURCE_USES_ASSIGNMENT    *p_resource_request,
                _out_   RM_RESOURCE_ASSIGNMENT			*p_resource_assignment)
{
	XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_CanAssign)

	XSTATUS	stat = X_OK;
	XBOOL	allow_running = XFALSE;
    XBOOL   is_holder;
	XBOOL   other_holders;
	XBOOL	rb_exists;
	XBOOL	is_pending = XFALSE;
	XBOOL	is_same_service = XFALSE;
	XBOOL	is_xsi_share = XFALSE;
	TUNER_INSTANCE						*p_tuner;
	XFRONTEND_TYPE			frontend_type;
	XBOOL 				is_violated;

	/* Variables to extract job's current assignment */
	RCM_JOB								*p_job;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	XBOOL								is_channel_change = XFALSE;

	#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined(XTVSER_FEATURE_CSER_ENABLE)
	XBOOL is_releasing_same_service = XFALSE;
	#endif
	RCM_JOB_TYPE						current_job_type;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	static char	assignment_string[100];
#endif

	/*Safe init*/
	p_resource_assignment->resource.resource_identifier =
		_this->resource_data.resource_identifier;
	p_resource_assignment->resource.num_uses = 0;
	p_resource_assignment->assign_result = F_ASSIGN_METHOD_UNDEF;

	p_tuner = (TUNER_INSTANCE*)_this;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(p_job);

	stat = JOB_GetFrontEndType( p_job, &frontend_type);
	XERR_OK_AB(stat);

    XDEBUG_HIGH_REPORT_2(0u, "checking resource type %d, instance %d " ,
                     p_resource_assignment->resource.resource_identifier.resource_type,
                     p_resource_assignment->resource.resource_identifier.instance_id);

	/* If instance is disable OR the requirement is for a specific instance
	and this isn't the specific instance => instance can't be assigned OR
	tuner type and the job service type mismatches */
	if ( _this->is_enable == DISABLE ||
		( (p_resource_request->resource_identifier.instance_id !=
		RCM_RESOURCE_INSTANCE_ID_ILLEGAL)&&
		( _this->resource_data.resource_identifier.instance_id !=
		p_resource_request->resource_identifier.instance_id) ) ||
		( p_tuner->tuner_type != frontend_type ) )
	{
		return XFALSE;
	}

    stat = LogicallyHoldingJobsAllowNewJobToRun(_this,
	 															job_handle,
	 															&allow_running,
	 															&is_holder,
	 															&other_holders,
	 															&rb_exists,
	 															&is_same_service,
	 															&is_xsi_share);
	XERR_OK_AB(stat);

	if ( allow_running == XTRUE )
	{
		/* Resource assignments details that common to PENDING And ASSIGNED state. */
		p_resource_assignment->resource.num_uses = 1;
		p_resource_assignment->resource.use_assignments[0].resource_use.use_type =
			E_RCM_USE_TYPE_TUNER_TRIVIAL;
		p_resource_assignment->resource.use_assignments[0].state =
			E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;

		if(other_holders == XTRUE)
		{
			/* if it is share from same service*/
			if (is_same_service == XTRUE)
			{
				p_resource_assignment->assign_result |= F_ASSIGN_METHOD_SHARE_SAME_SERVICE;
			}
			/*  if it is share from 2 xsi share requests*/
			if (is_xsi_share == XTRUE)
			{
				p_resource_assignment->assign_result |= F_ASSIGN_METHOD_SHARE_XSI;
			}

			p_resource_assignment->assign_result |= F_ASSIGN_METHOD_SHARING;
		}

		/*passed job is already holding this tuner*/
		if(is_holder)
		{
			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);
			XDEBUG_ASSERT(p_job);

			stat = JOB_GetCurrentAssignment(p_job, &assignment);
			XERR_OK_AB(stat);

			stat = RESOURCES_SET_FindResource(&assignment,
				&(_this->resource_data.resource_identifier), &p_resource);
			XERR_OK_AB(stat);

			/* assertions on found resource */
			XDEBUG_ASSERT(p_resource);
			XDEBUG_ASSERT(p_resource->num_uses == 1);
			XDEBUG_ASSERT(p_resource->use_assignments[0].resource_use.use_type ==
				E_RCM_USE_TYPE_TUNER_TRIVIAL);

			if(p_resource->use_assignments[0].state ==
				E_RCM_USE_ASSIGNMENT_STATE_PENDING)
			{
				is_pending = XTRUE;
			}
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			else
			{
				/* the job supposed to be an holder */
				XDEBUG_ASSERT(p_resource->use_assignments[0].state ==
					E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED);
			}
#endif
		}

		/* CQ73273 - if resource is already logically held by job next is skipped */
		/* CQ86227 - If the holder is in pending, the check is taken */
		if(is_holder == XFALSE || is_pending == XTRUE)
		{
			stat = ReleasingJobsAllowNewJobToRun(	_this
																,job_handle
																,rb_exists
																,&allow_running
																,&is_channel_change
#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined(XTVSER_FEATURE_CSER_ENABLE)

				, &is_releasing_same_service
				#endif
				);
			XERR_OK_AB(stat);

			if(allow_running == XFALSE)
			{
				/* releasers do not allow immediate running, return pending state */
				p_resource_assignment->resource.use_assignments[0].state =
					E_RCM_USE_ASSIGNMENT_STATE_PENDING;

				/* restore allow_running value, this is the return value */
				allow_running = XTRUE;
			}
			/* If this is channel change and allow_running is true then the new
			live is either on same service as the old live, or it is on a
			different service but there weew no recordings/RB sharing with old live.*/
			else if ( XTRUE == is_channel_change)
			{
				p_resource_assignment->assign_result |= F_ASSIGN_METHOD_NO_RETUNE;
			}
		}

		stat = JOB_GetType(p_job, &current_job_type);
		XERR_OK_AB(stat);

		/* Check if the tuner is decided to be assigned and if assigned would SR rule gets violated */
		if ((p_resource_assignment->resource.use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) 
					&& (current_job_type == E_RCM_JOB_TYPE_RECORDING))
		{
			stat = TUNER_INSTANCE_DoesAssignmentViolatesSRRule ( job_handle,
													_this->resource_data.resource_identifier.instance_id,
													&is_violated );
			XERR_OK_AB(stat);

			if ( is_violated == XTRUE )
			{
				p_resource_assignment->resource.use_assignments[0].state = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
			}
		}

		if(p_resource_assignment->resource.use_assignments[0].state ==
			E_RCM_USE_ASSIGNMENT_STATE_PENDING)
		{
			p_resource_assignment->assign_result |= F_ASSIGN_METHOD_PENDING;

#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined(XTVSER_FEATURE_CSER_ENABLE)

/*the below check is added because, cases like there will be 2 tuner instances available for the job in pending state
and the astro B2B requirement is to use the same tuner for the B2B  recordings on the same service, so to prioritize the
tuner resource instance in which there is a recording in the releaseing state, added the new result to tbe previous result
so as to get the bigger number*/
			if(is_releasing_same_service)
			{
				p_resource_assignment->assign_result |= F_ASSIGN_METHOD_SHARING;
			}
#endif
		}
		/* If NO_RETUNE flag was not set */
		else if( (p_resource_assignment->assign_result & F_ASSIGN_METHOD_NO_RETUNE) == 0)

		{
			p_resource_assignment->assign_result |= F_ASSIGN_METHOD_ASSIGNED;
		}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		assignment_string[0] = '\0';

		sprintf(assignment_string, "tuner #%ld is available for job 0x%lx",
			_this->resource_data.resource_identifier.instance_id,
			job_handle);

		if(is_same_service)
		{
			strcat(assignment_string, " SERVICE");
		}

		if(is_xsi_share)
		{
			strcat(assignment_string, " XSI");
		}

		if(other_holders)
		{
			strcat(assignment_string, " SHARED");
		}

		if(is_holder)
		{
			strcat(assignment_string, " HOLDER");
		}

		if(p_resource_assignment->resource.use_assignments[0].state ==
			E_RCM_USE_ASSIGNMENT_STATE_PENDING)
		{
			strcat(assignment_string, " PENDING");
		}
		else
		{
			strcat(assignment_string, " ASSIGNED");
		}
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
		printf("0000 ^00000000 !LO	-%-4s <F:%s P:%s L:%d >%s\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, assignment_string);
#else
		XDEBUG_LOW_REPORT_0(0u, assignment_string);
#endif


#endif
	}/* endif running is allowed by holders */
	else
	{
		XDEBUG_LOW_REPORT_2(0u, "holders avoid tuner #%d from job 0x%x",
			_this->resource_data.resource_identifier.instance_id,
			job_handle);
	}

	return allow_running;
	XDEBUG_EXIT_POINT;

	MIL_LOG_4(stat,TUNER_CAN_BE_ASSIGNED__JOB_x_RESOURCE_INSTANCE_ID_d_RESOURCE_USE_STATE_d_ASSIGN_RESULT_d,
		job_handle,
		p_resource_assignment->resource.resource_identifier.instance_id,
		p_resource_assignment->resource.use_assignments[0].state,
		p_resource_assignment->assign_result);

	/*If some error occurred => this instance won't be assigned. */
	return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	TUNER_INSTANCE_GetResourceInfo(
				_in_		RESOURCE_INSTANCE           *_this,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
{
	XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_GetResourceInfo)
	XDEBUG_ASSERT_ZERO("In DualTV tuner has no info \n");

	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)_this;
	p_rcm_un_used_var = (char*)p_resource_query;


	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS LogicallyHoldingJobsAllowNewJobToRun(
				_in_	RESOURCE_INSTANCE       *_this,
				_in_	XRCM_JOB_HANDLE			requesting_job,
				_out_	XBOOL					*allow_running,
	_out_	XBOOL				*p_is_holder,
	_out_	XBOOL				*p_other_holders,
	_out_	XBOOL				*p_rb_exists,
	_out_	XBOOL				*p_is_same_service,
	_out_	XBOOL				*p_is_xsi_share)
/*!<
	\Description: Tells whether the currently holders of this instance allow
	the running of the requesting job.
	\Parameters:
		\- _this :
		\- requesting_job :
		\- allow_running : The result.
		\- p_is_holder : Indicates whether the requesting job is one of the
		currently holders. If allow_running == XFALSE this field is
		irrelevant.
		\- p_other_holders: Indicates whether there are holders of this
		resource, other than the requesting job.
		\- p_rb_exists: Indicates whether one of the holders is RB.
		\- p_is_same_service: Indicates whether the requesting job is on the same
		service as at least one of the holding jobs. In case
		allow_running == XFALSE and/or p_other_holders == XFALSE, this field
		is XFALSE.
		\- p_is_xsi_share: Indicates whether the requesting job has a xsi shareable
		request (LIVE or DA) and there is at least another one with the same request.
		In case allow_running == XFALSE and/or p_other_holders == XFALSE, this field
		is XFALSE.
	\Returns: X_OK when executed without errors, X_ERROR if not.

\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(LogicallyHoldingJobsAllowNewJobToRun)

	XSTATUS							stat;
	RCM_JOB							*p_requesting_job;
	XRCM_JOB_HANDLE					logic_holding_jobs[
		MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE];
	int								num_logic_holding = 0;

	int								ids_num = 2;
	void							*views_data[2];
	RCM_VIEW_ID						views_ids[] = {
		E_RCM_DEFAULT_VIEW_ID,
		E_RCM_VIEW_LOGICALLY_HOLDING_RESOURCE_ID};
	int								tail_size;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	data;

	int i;

	/* return values init */
	*allow_running = XTRUE;
	*p_is_holder = XFALSE;
	*p_other_holders = XFALSE;
	*p_rb_exists = XFALSE;
	*p_is_same_service = XFALSE;
	*p_is_xsi_share = XFALSE;

	/* get requesting job object */
	stat = JOBS_GetJobByHandle(requesting_job, &p_requesting_job);
	XERR_AB(stat==X_OK);

	data.resource_id = _this->resource_data.resource_identifier;
	data.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
	data.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	data.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
	data.num_of_uses = 2;
	data.num_of_types = 0;

	/* set views data array */
	views_data[0] = XNULL;
	views_data[1] = &data;

	/* getting the views contents */
	stat = VIEWS_MANAGER_GetViewsChainContents(
		ids_num									/* chain size */,
		views_ids								/* ids list */,
		views_data								/* views' data */,
		XFALSE									/* tail size only */,
		MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE /* handles list size */,
		logic_holding_jobs						/* handles list */,
		&num_logic_holding						/* actual returned number */,
		&tail_size								/* tail view size */);
	XERR_OK_AB(stat);

	/* ensuring tail wasn't larger than allocated buffer */
	XERR_AB(tail_size <= MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE);

	XDEBUG_HIGH_REPORT_2(0u, "Tuner instance %d Number of logically holding jobs %d",
		_this->resource_data.resource_identifier.instance_id, num_logic_holding);

	XDEBUG_ASSERT(num_logic_holding <= MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE);

	if ( num_logic_holding > 0 )
	/* There are some 'logically holding' jobs. */
	{
		stat = AllowNewJobToRun(logic_holding_jobs,
										num_logic_holding,
										requesting_job,
										allow_running,
										p_is_same_service,
										p_is_xsi_share);
		XERR_AB(stat==X_OK);

		/* if the other holders do not allow running, it is unneeded to check
		if the requesting is a holder or if rb exists */
		if( (*allow_running) == XTRUE )
		{
			RCM_JOB_TYPE	job_type;
			RCM_JOB			*p_holder_job;
			XBOOL			other_recording = XFALSE;

		#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING
			XBOOL 			live_exists = XFALSE;
		#endif

			/* loop to find:
			1. Whether the requesting is already a holder.
			2. If there is RB job among the holders.
			3. Is there other recording among the holders.
			4. Is there holder which is not the requesting job. */
			for(i = 0 ; i < num_logic_holding ;	++i)
			{
				stat = JOBS_GetJobByHandle(logic_holding_jobs[i], &p_holder_job);
				XERR_OK_AB(stat);

				stat = JOB_GetType(p_holder_job, &job_type);
				XERR_OK_AB(stat);

				if(job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
				{
#ifdef XTVSER_LDAI_TUNER_SHARING
                    XBOOL is_same_service = XFALSE;

                    stat = JOBS_IsSameService(requesting_job, logic_holding_jobs[i],
                                              &is_same_service);
                    XDEBUG_ASSERT(stat == X_OK);

                    if (is_same_service == XTRUE)
#endif /* XTVSER_LDAI_TUNER_SHARING */
                    {
                        *p_rb_exists = XTRUE;
                    }
				}

#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING
		/*checking if live exists because that is used below*/
				if(job_type == E_RCM_JOB_TYPE_LIVE)
				{
					live_exists = XTRUE;
				}
#endif

				if(logic_holding_jobs[i] == requesting_job)
				{
					(*p_is_holder) = XTRUE;
				}
				else
				{
					*p_other_holders = XTRUE;

					if(job_type == E_RCM_JOB_TYPE_RECORDING)
					{
#ifdef XTVSER_LDAI_TUNER_SHARING
                        XBOOL is_same_service = XFALSE;

                        stat = JOBS_IsSameService(requesting_job, logic_holding_jobs[i],
                                                  &is_same_service);
                        XDEBUG_ASSERT(stat == X_OK);

                        if (is_same_service == XTRUE)
#endif /* XTVSER_LDAI_TUNER_SHARING */
                        {
                            other_recording = XTRUE;
                        }
					}
				}
			}

			stat = JOB_GetType(p_requesting_job, &job_type);
			XERR_OK_AB(stat);

			/* check below whether the requesting recording job is allowed with
			 * other recording in this instance with RB or not*/
			if((job_type == E_RCM_JOB_TYPE_RECORDING)
				&& (other_recording == XTRUE))
			{
#ifdef XTVSER_FEATURE_CSER_ENABLE
				XBOOL is_cser_booking;

				TUNER_INSTANCE_INTL_IsCSERBookingType (p_requesting_job, &is_cser_booking);
				XERR_OK_AB(stat);

				/*allow only second cser recording job*/
				if(is_cser_booking == XTRUE)
				{
					*allow_running = *p_rb_exists;
				}
				else
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
				{
					if((*p_rb_exists) == XFALSE)
					{
#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING
						/*need to allow the two recordings only in standby*/
						*allow_running = (live_exists == XFALSE) ? XTRUE : XFALSE;
#else
						*allow_running = XFALSE;
#endif /*XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING*/
					}
				}

				XDEBUG_LOW_REPORT_3(0u, "job 0x%x is a second recording on tuner #%d and it is %s allowed",
				requesting_job,
				_this->resource_data.resource_identifier.instance_id,
				(*allow_running == XTRUE) ? "" : "NOT");
			}
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*allow_running = XFALSE;
		*p_other_holders = XFALSE;
		*p_is_holder = XFALSE;
		*p_rb_exists = XFALSE;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ReleasingJobsAllowNewJobToRun(
	_in_	RESOURCE_INSTANCE	*_this,
	_in_	XRCM_JOB_HANDLE		requesting_job,
	_in_	XBOOL				rb_exists,
	_out_	XBOOL					*allow_running,
	_out_   XBOOL					*p_is_channel_change
	#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined(XTVSER_FEATURE_CSER_ENABLE)
	/*new parameter p_is_same_service is added to check the requesting job and
	the releasing job are in same service*/
	, _out_   XBOOL					*p_is_same_service
	#endif
	)
{
	
	XDEBUG_DEFINE_FUNC(ReleasingJobsAllowNewJobToRun)

	XSTATUS							stat;
	RCM_JOB							*p_releasing_job;
	RCM_JOB							*p_requesting_job;
	XRCM_JOB_HANDLE					releasing_jobs[
		MAX_JOBS_RELEASING_RESOURCE];
	int								num_releasing_jobs;
	int								ids_num = 2;
	void							*views_data[2];
	RCM_VIEW_ID						views_ids[] = {
		E_RCM_DEFAULT_VIEW_ID,
		E_RCM_VIEW_RELEASING_RESOURCE_ID};
	int								tail_size;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	data;
	RCM_JOB_TYPE					releasing_job_type;
	RCM_JOB_TYPE					requesting_job_type;
    int                             idx;
	XBOOL							is_same_service = XFALSE;
	XBOOL							is_xsi_share = XFALSE;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)rb_exists	;

	/* return value init */
	*allow_running = XTRUE;
	#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined(XTVSER_FEATURE_CSER_ENABLE)
	*p_is_same_service = XFALSE;
	#endif

	/* get requesting job object */
	stat = JOBS_GetJobByHandle(requesting_job, &p_requesting_job);
	XERR_AB(stat==X_OK);

	stat = JOB_GetType(p_requesting_job, &requesting_job_type);
	XERR_OK_AB(stat);

	data.res_data_check_type = RESOURCE_DATA_CHECK_TYPE_PARTICULAR;
	data.resource_id = _this->resource_data.resource_identifier;
	data.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
	data.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;
	data.num_of_uses = 1;
	data.num_of_types = 0;

	/* set views data array */
	views_data[0] = XNULL;
	views_data[1] = &data;

	/* getting the views contents */
	stat = VIEWS_MANAGER_GetViewsChainContents(
		ids_num									/* chain size */,
		views_ids								/* ids list */,
		views_data								/* views' data */,
		XFALSE									/* tail size only */,
		MAX_JOBS_RELEASING_SPECIFIC_RESOURCE	/* handles list size */,
		releasing_jobs							/* handles list */,
		&num_releasing_jobs						/* actual returned number */,
		&tail_size								/* tail view size */);
	XERR_OK_AB(stat);

	/* ensuring tail wasn't larger than allocated buffer */
	XERR_AB(tail_size <= MAX_JOBS_RELEASING_RESOURCE);

	/* remove live job from list. Reason is that releasing live job allows new live to
	become assigned. This is necessary because if the live was previously pending due
	to recording + live that are releasing, it will return pending. If now the recording
	releases the resources, RCM sends retry, but when the new request arrives, if we don't
	remove the live (as we do now), it will return pending again. This contradicts the
	agreement to return 'assigned' when the only conflict is with live */

	if ( requesting_job_type == E_RCM_JOB_TYPE_LIVE || requesting_job_type == E_RCM_JOB_TYPE_RECORDING)
	{
        idx = 0;
        while ( idx < num_releasing_jobs )
		{
            stat = JOBS_GetJobByHandle(releasing_jobs[idx], &p_releasing_job);
			XERR_AB(stat==X_OK);

			stat = JOB_GetType(p_releasing_job, &releasing_job_type);
			XERR_AB(stat==X_OK);

			if ( (releasing_job_type == E_RCM_JOB_TYPE_LIVE) &&
				 (requesting_job_type == E_RCM_JOB_TYPE_LIVE) )
			{
				/* CQ 100604
				Remove releasing live job from list only if requesting is live,
				then new live in channel change should be ASSIGNED as the agreement above.
				If requesting is a recording job then tuner should be pending for it
				until the releasing live job actually releases the tuner. */
                XDEBUG_LOW_REPORT_1(0u, "remove live 0x%x from releasing", releasing_jobs[idx]);
				num_releasing_jobs--;
                releasing_jobs[idx] = releasing_jobs[num_releasing_jobs];
				*p_is_channel_change = XTRUE;
			}
#ifdef XTVSER_LDAI_TUNER_SHARING
            else if ((requesting_job_type == E_RCM_JOB_TYPE_LIVE) &&
                     (releasing_job_type == E_RCM_JOB_TYPE_RECORDING) &&
                     (RECORDING_JOB_IsBDL(p_releasing_job) == XTRUE))
            {
                /* This allows new live to become ASSIGNED without PENDING for the releasing
                 * BDL to finish releasing the Tuner. We then depend on XMW to pend the new
                 * live if BDL has not yet released. This change is to improve channel change
                 * performance when the releasing BDL is sharing tuner with releasing LIVE */
                XDEBUG_LOW_REPORT_2(0u, "requesting LIVE job 0x%x and releasing BDL job 0x%x, "
                                        "remove BDL from releasing",
                                    requesting_job, releasing_jobs[idx]);
                num_releasing_jobs--;
                releasing_jobs[idx] = releasing_jobs[num_releasing_jobs];
            }
#endif /* XTVSER_LDAI_TUNER_SHARING */
            else
			{
				if((requesting_job_type == E_RCM_JOB_TYPE_RECORDING)
					&& (releasing_job_type == E_RCM_JOB_TYPE_RECORDING))
				{
					XDEBUG_ASSERT(p_releasing_job != p_requesting_job);

					XDEBUG_LOW_REPORT_2(0u, "Releasing recording on tuner #%d without rb, job 0x%x should be PENDING",
						_this->resource_data.resource_identifier.instance_id,
						requesting_job);

#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined(XTVSER_FEATURE_CSER_ENABLE)

				{
					XBOOL same_service;

						stat = JOBS_IsSameService(releasing_jobs[idx], requesting_job, &same_service);
						XERR_OK_AB(stat);

#if 0//def XTVSER_FEATURE_CSER_ENABLE
						{
							XBOOL is_req_job_cser;
							XBOOL is_releasing_job_cser;

							stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_requesting_job, &is_req_job_cser);
							XERR_OK_AB(stat);

							stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_requesting_job, &is_releasing_job_cser);
					XERR_OK_AB(stat);

							if(is_req_job_cser == XTRUE
								&& is_releasing_job_cser == XTRUE
								&& same_service == XTRUE)
							{
								*p_is_same_service = XTRUE;
							}
						}
#else
					if(same_service == XTRUE)
					{
						*p_is_same_service = XTRUE;
					}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
					}
#endif
					*allow_running = XFALSE;
					num_releasing_jobs = 0;

					break;
				}
				idx++;
            }
		}
	}

	if ( num_releasing_jobs > 0 )
	{
		stat = AllowNewJobToRun(releasing_jobs,
										num_releasing_jobs,
										requesting_job,
										allow_running,
										&is_same_service,
										&is_xsi_share);
		XERR_AB(stat==X_OK);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*allow_running = XFALSE;
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AllowNewJobToRun(
			    _in_	XRCM_JOB_HANDLE			jobs[],
				_in_	int						num_of_jobs,
				_in_	XRCM_JOB_HANDLE			requesting_job,
				_out_	XBOOL					*allow_running,
				_out_	XBOOL					*p_is_same_service,
				_out_	XBOOL					*p_is_xsi_share)
{
	XDEBUG_DEFINE_FUNC(AllowNewJobToRun)

	XSTATUS				stat = X_OK;
	XBOOL				can_share = XFALSE;
	int					i;
	XBOOL				job_same_service = XFALSE;
	XBOOL				job_xsi_share = XFALSE;

    *allow_running = XTRUE;
	*p_is_same_service = XFALSE;
	*p_is_xsi_share = XFALSE;

	for ( i = 0; i < num_of_jobs; ++i )
	{
		stat = TUNER_INSTANCE_CanShareInstanceInternal(requesting_job,
																		jobs[i],
																		&can_share,
																		&job_same_service,
																		&job_xsi_share);
		XERR_GO(stat==X_OK);

		if (job_same_service == XTRUE)
		{
			*p_is_same_service = XTRUE;
		}

		if (job_xsi_share == XTRUE)
		{
			*p_is_xsi_share = XTRUE;
		}

		if ( can_share == XFALSE )
		{
			/*if any of the holders disallow the new job then exit*/
			*allow_running = XFALSE;
            break;
		}
	}/* for	 */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IsExclusiveLive(_in_ RCM_JOB *p_job)
/*!<
  \Description: Returns XTRUE if p_job is a live job that requires an
				exclusive tuner according to its strategy.
  \Parameters:
      \- p_job : job to check
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(IsExclusiveLive)

	XSTATUS				stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_val;

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
    XBOOL is_pip_live = XFALSE;
#endif

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
    stat = TUNER_INSTANCE_IsPIPLive(p_job, &is_pip_live);
    XERR_OK_AB(stat);

    if(XTRUE == is_pip_live)
    {
        return XTRUE;
    }
#endif /* FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING */

		/* Get live job strategy */
	stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

		/* Check if live has STRATEGY_EXCLUSIVE */
	if(prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_EXCLUSIVE)
	{
		return XTRUE;
	}

	XDEBUG_EXIT_POINT;

	return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsSameTransportStream(
	_in_   XRCM_JOB_HANDLE   jobHandle1,
	_in_   XRCM_JOB_HANDLE   jobHandle2,
	_out_  XBOOL             *pIsSame)
{
    XSTATUS             stat = X_OK;
    RCM_JOB             *p_job[2];
    XLOCATOR_EVENT      events[2];
	XBOOL				is_null[2];

    XDEBUG_DEFINE_FUNC(IsSameTransportStream)

    stat = JOBS_GetJobByHandle (jobHandle1, &p_job[0]);
    XERR_AB(stat == X_OK);

    stat = JOBS_GetJobByHandle (jobHandle2, &p_job[1]);
    XERR_AB(stat == X_OK);

    stat = JOB_GetEvent(p_job[0], &events[0], &is_null[0]);
    XERR_AB(stat == X_OK);

    stat = JOB_GetEvent(p_job[1], &events[1], &is_null[1]);
    XERR_AB(stat == X_OK);

	if((is_null[0] == XTRUE) || (is_null[1] == XTRUE))
	{
		/* NULL locator is not relevant for checking transport
		stream */
		*pIsSame = XFALSE;
	}
	else
	{
    stat = XMW_LOCATOR_IsSameTransportStream (&events[0], &events[1], pIsSame);

	/* If the XMW_LOCATOR_IsSameTransportStream function returned XSTATUS_NOT_AVAILABLE or error: in both case
	we return false but don't assert since we can have not available or live job with NULL locator somewhere ... */
	if(stat != X_OK)
	{
		*pIsSame = XFALSE;
		XDEBUG_WARNING_1(0u, "stat: 0x%x", stat);
		XERR_RECOVER(stat);
	}
	}

    XDEBUG_EXIT_POINT;
	return stat;

}

PRVFUNC XSTATUS GetLiveXsiStatus(_in_   XRCM_JOB_HANDLE   live_job_handle,
								 _out_	LOCATOR_STATUS	  *p_live_loc_status )
{
	XSTATUS             stat = X_OK;
    RCM_JOB             *p_live_job;
	RCM_JOB_TYPE		live_job_type = E_RCM_JOB_TYPE_UNDEF;
	XLOCATOR_EVENT		live_event_loc;
	XLOCATOR			live_event_ref;
	XBOOL				is_null = XFALSE;
	XBOOL				is_event_null = XFALSE;

	PLG_CONFIG_FUNCS	*p_cfg_funcs = XNULL;

    XDEBUG_DEFINE_FUNC(GetLiveXsiStatus)

	/* safe init */
	*p_live_loc_status = E_LOCATOR_STATUS_NONE;

    stat = JOBS_GetJobByHandle (live_job_handle, &p_live_job);
    XERR_AB(stat == X_OK);

	stat = JOB_GetType(p_live_job, &live_job_type);
	XERR_OK_GO(stat);

	XERR_AB(live_job_type == E_RCM_JOB_TYPE_LIVE);

	stat = LIVE_JOB_IsSrcLocatorNull(p_live_job, &is_null);
	XERR_AB(stat == X_OK);

	if (is_null == XFALSE)
	{
	/* get the live job event */
		stat = JOB_GetEvent(p_live_job, &live_event_loc, &is_event_null);
	XERR_AB(stat == X_OK);
		XDEBUG_ASSERT(is_event_null == XFALSE);

	/* get the locator from the locator event */
	stat = XMW_LOCATOR_MakeFromLocatorEvent_External(&live_event_loc, &live_event_ref);
	XERR_AB(stat == X_OK);

	/* Get project-specific xsi locator flag */
	stat = PLG_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_AB(stat == X_OK);

	/* Get the XSI status  of the live job */
	stat = p_cfg_funcs->get_locator_status(&live_event_ref, p_live_loc_status);
	XERR_AB(stat == X_OK);
	}

	XDEBUG_EXIT_POINT;

	return stat;

}

PRVFUNC XSTATUS IsLiveWithXSIShare(_in_   XRCM_JOB_HANDLE   live_job_handle,
								   _out_	XBOOL			*p_is_xsi_share)
{

	XSTATUS             stat = X_OK;
	LOCATOR_STATUS		live_loc_status = E_LOCATOR_STATUS_NONE;

	XDEBUG_DEFINE_FUNC(IsLiveWithXSIShare)

	stat = GetLiveXsiStatus(live_job_handle, &live_loc_status);
	XERR_AB(stat == X_OK);

	if (live_loc_status == E_LOCATOR_STATUS_WITH_XSI_SHARE)
	{
		*p_is_xsi_share = XTRUE;
	}
	else
	{
		*p_is_xsi_share = XFALSE;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*/
PUBFUNC XBOOL TUNER_IsExclusiveRecording(_in_ RCM_JOB *p_job)
/*!<
	\Description: Returns XTRUE if p_job is a recording job that requires an
	exclusive tuner. Exclusive recording job can't share it's tuner.
	\Parameters:
		\- p_job : job to check
	\Returns: XSTATUS_OK or RSTATUS_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TUNER_IsExclusiveRecording)

	XSTATUS  stat = XSTATUS_OK;
	RCM_JOB_PROPERTY_VALUE	prop_val;

	stat = JOB_GetProp(p_job, E_REC_PROP_QUOTA_ID, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);

#ifdef XTVSER_LDAI_TUNER_SHARING
    /* If LDAI Tuner Sharing is enabled, then BDL is allowed to share TUNER with LIVE */
    if (RECORDING_JOB_IsBDL(p_job) == XTRUE)
    {
        XDEBUG_LOW_REPORT_0(0u, "XTVSER_LDAI_TUNER_SHARING enabled so treating BDL as NOT exclusive");
        return XFALSE;
    }
#endif /* XTVSER_LDAI_TUNER_SHARING */

	/* If the recording is not on the user quota. */
	if ( prop_val.value.ulongVal != XQUOTA_ID_USER )
	{
		return XTRUE;
	}

	if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT))
	{
	REC_JOB_STRATEGY	strategy;

	stat = RECORDING_JOB_GetStrategy(p_job, &strategy);
	XERR_OK_AB(stat);

		if(strategy == E_REC_JOB_STRATEGY_RECORD && REC_IsFg(p_job) == XFALSE)
	{
		return XTRUE;
	}
	}
	/* Manual recording is considered to be BG, when this feature is supported,
	however if FG/BG not supported, there is a need to check explicitly for
	manual recordings */
	else
	{
		if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_TBR_SHARING) == XFALSE)
		{
		XBOOL	is_manual;

		stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_manual);
		XERR_OK_AB(stat);

		if(is_manual == XTRUE)
		{
			return XTRUE;
		}
	}
	}

	XDEBUG_EXIT_POINT;

	return XFALSE;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*---------------------------------------------------------------------------*/
PUBFUNC	XSTATUS TUNER_PrintInstance(
								_in_	TUNER_INSTANCE		*p_tuner)
/*!<
  \Description: TBD: should be different when using views.
  \Parameters:
      \- p_tuner :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TUNER_PrintInstance)

	XDEBUG_HIGH_REPORT_0(0u, "Tuner details");
	XDEBUG_HIGH_REPORT_0(0u, "================");

	XDEBUG_HIGH_REPORT_3(0u, "Tuner type = %d, host = %d, ID = %d ",
		p_tuner->generic_info.resource_data.resource_identifier.resource_type, p_tuner->generic_info.resource_data.resource_identifier.host_id,
		p_tuner->generic_info.resource_data.resource_identifier.instance_id);

	return X_OK;
}
#else
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TUNER_PrintInstance(_in_ TUNER_INSTANCE*    p_tuner)
/*!<
  \Description: TBD: should be different when using views.
  \Parameters:
      \- p_tuner :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TUNER_PrintInstance)

    XDEBUG_HIGH_REPORT_0(0u, "Tuner details");
    XDEBUG_HIGH_REPORT_0(0u, "================");

    XDEBUG_HIGH_REPORT_3(0u,
                         "Tuner type = %d, host = %d, ID = %d ",
                         p_tuner->generic_info.resource_data.resource_identifier.resource_type,
                         p_tuner->generic_info.resource_data.resource_identifier.host_id,
                         p_tuner->generic_info.resource_data.resource_identifier.instance_id);

    return XSTATUS_OK;
}
#endif

PRVFUNC XBOOL TUNER_INSTANCE_INTL_IsTimeBasedRecording(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_INTL_IsTimeBasedRecording)
		
	XSTATUS		stat = X_OK;
	XBOOL		is_manual = XFALSE;
	
	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_manual);

	if(stat != X_OK)
	{
		is_manual = XFALSE;
	}

	return is_manual;
}

/*
matrix of [holding_job][requesting_job]

Note:
Ex  => Exclusive
TBE => Time Based Recording
 -  => Not possible

                |--------------------------------------------------------------------|
                |                     requesting job                                 |                
                |-----------|----------|----------|-----------|----------|-----------|
                |   Live    |  Ex_Live |  Record  | Ex_Record |    TBR   |     RB    |        
|---|-----------|-----------|----------|----------|-----------|----------|-----------|
| h |      Live |    n/a    |    n/a   |  share   | no_share  | *share   |   share   |
| o |-----------|-----------|----------|----------|-----------|----------|-----------|
| l |   Ex_Live |    n/a    |    n/a   | no_share | no_share  | no_share | no_share  |
| d |-----------|-----------|----------|----------|-----------|----------|-----------|
| i |    Record |   share   | no_share |  share   | no_share  | no_share |  share    |
| n |-----------|-----------|----------|----------|-----------|----------|-----------|
| g | Ex_Record | no_share  | no_share | no_share | no_share  | no_share | no_share  |
|   |-----------|-----------|----------|----------|-----------|----------|-----------|
| j |       TBR | *share    | no_share | no_share | no_share  |   n/a    | no_share  |
| o |-----------|-----------|----------|----------|-----------|----------|-----------|
| b |        RB |  share    | no_share |  share   | no_share  | no_share |    n/a    |
|---|-----------|-----------|----------|----------|-----------|----------|-----------|

*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TUNER_INSTANCE_CanShareInstanceInternal(
					_in_		XRCM_JOB_HANDLE			requesting_job,
					_in_		XRCM_JOB_HANDLE			holding_job,
					_out_		XBOOL					*p_can_share,
					_out_		XBOOL					*p_is_same_service,
					_out_		XBOOL					*p_is_xsi_share)
/*!<
   \Description: Check if the requesting_job and holding job can share the
  same tuner.
  \Parameters:
      \- requesting_job : Job that requests tuner.
      \- holding_job : Job that already holds the tuner.
      \- can_share : True if both jobs can use the same tuner, false otherwise.
	  \- p_is_same_service: True if both jobs are on the same service. Else false.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_CanShareInstanceInternal)

	XSTATUS			stat = X_OK;
	RCM_JOB			*p_requesting_job = XNULL;
	RCM_JOB			*p_holding_job = XNULL;
	RCM_JOB_TYPE	requesting_job_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_TYPE	holding_job_type = E_RCM_JOB_TYPE_UNDEF;
	XBOOL			same_service = XFALSE;
	XBOOL			same_transport_stream = XFALSE;
	XBOOL			same_display = XFALSE;
	XBOOL			is_exclusive = XFALSE;
	XBOOL			is_tbr = XFALSE;
	XBOOL			is_live_XSI_share = XFALSE;
	XBOOL			result_finalized = XFALSE;
	XRCM_JOB_HANDLE da_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE live_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	/* indicator whether to check sharing according to TS instead of service */
	XBOOL			check_ts_sharing = XFALSE;
	char			*p_extra_info = "";
	RCM_JOB_PROPERTY_VALUE	prop_val;

	XDEBUG_ASSERT(p_can_share);

	*p_is_same_service = XFALSE;
	*p_is_xsi_share = XFALSE;

	if(XFALSE == result_finalized)
	{
		/* if existing job and requesting job are the same */
		if(requesting_job == holding_job)
		{
			*p_can_share= XTRUE;
			result_finalized = XTRUE;
		}
	}

	if(XFALSE == result_finalized)
	{
		/* getting the job objects */
		stat = JOBS_GetJobByHandle(requesting_job, &p_requesting_job);
		XERR_GO(stat==X_OK);
		stat = JOBS_GetJobByHandle(holding_job, &p_holding_job);
		XERR_GO(stat==X_OK);

		/* getting the jobs' types */
		stat = JOB_GetType(p_requesting_job, &requesting_job_type);
		XERR_OK_GO(stat);
		stat = JOB_GetType(p_holding_job, &holding_job_type);
		XERR_OK_GO(stat);

		switch(requesting_job_type)
		{
		case E_RCM_JOB_TYPE_RECORDING:
			is_exclusive = TUNER_IsExclusiveRecording(p_requesting_job);
			break;
		case E_RCM_JOB_TYPE_LIVE:
			is_exclusive = IsExclusiveLive(p_requesting_job);
			break;
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		case E_RCM_JOB_TYPE_CDL:
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			/* those jobs tpyes can not be exclusive */
			break;
		default:
			XDEBUG_ERROR_1(0u, "Unexpected requesting job type %d",requesting_job_type);
			break;
		}

		if(is_exclusive == XFALSE)
		{
			switch(holding_job_type)
			{
			case E_RCM_JOB_TYPE_RECORDING:
				is_exclusive = TUNER_IsExclusiveRecording(p_holding_job);
				break;
			case E_RCM_JOB_TYPE_LIVE:
				is_exclusive = IsExclusiveLive(p_holding_job);
				break;
			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			case E_RCM_JOB_TYPE_CDL:
			case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			/* those jobs tpyes can not be exclusive */
				break;
			default:
				XDEBUG_ERROR_1(0u, "Unexpected holding job type %d", holding_job_type);
				break;
			}
		}

		/* is_exclusive meaning:
		is_exclusive = true: at least one of the 2 jobs is exclusive
		is_exclusive = false: both can share */
		if(XTRUE == is_exclusive)
		{
			*p_can_share = XFALSE;
			result_finalized = XTRUE;
		}
	}

#ifdef XTVSER_FEATURE_CSER_ENABLE

	if(XFALSE == result_finalized)
	{
		XBOOL is_req_job_cser = XFALSE;
		XBOOL is_hold_job_cser = XFALSE;

		if(requesting_job_type == E_RCM_JOB_TYPE_RECORDING)
		{
			stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_requesting_job, &is_req_job_cser);
			XERR_OK_AB(stat);

			if(is_req_job_cser == XTRUE)
			{
				if(holding_job_type == E_RCM_JOB_TYPE_RECORDING)
				{
					stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_holding_job, &is_hold_job_cser);
					XERR_OK_AB(stat);

					if(is_hold_job_cser == XTRUE)
					{
						stat = JOBS_IsSameService(requesting_job, holding_job, &same_service);
						XERR_OK_AB(stat);

						if(XTRUE == same_service)
						{
							*p_can_share = XTRUE;
							*p_is_same_service = XTRUE;
							result_finalized = XTRUE;
							p_extra_info = "(SERVICE)";
						}
						else
						{
							*p_can_share = XFALSE;
							result_finalized = XTRUE;
						}
					}
				}
				else
				{
					switch(holding_job_type)
					{
						case E_RCM_JOB_TYPE_LIVE:
						case E_RCM_JOB_TYPE_REVIEW_BUFFER:
						{
							stat = JOBS_IsSameService(requesting_job, holding_job, &same_service);
							XERR_OK_AB(stat);

							if(XTRUE == same_service)
							{
								*p_can_share = XTRUE;
								*p_is_same_service = XTRUE;
								result_finalized = XTRUE;
								p_extra_info = "(SERVICE)";
							}
							else
							{
								*p_can_share = XFALSE;
								result_finalized = XTRUE;
							}
						}
							break;
					}

//					*p_can_share = XFALSE;
//					result_finalized = XTRUE;
				}
			}
		}

		if(result_finalized == XFALSE)
		{
			if(holding_job_type == E_RCM_JOB_TYPE_RECORDING)
			{
				stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_holding_job, &is_hold_job_cser);
				XERR_OK_AB(stat);

				if(is_hold_job_cser == XTRUE)
				{
					if(requesting_job_type == E_RCM_JOB_TYPE_RECORDING)
					{
						stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_requesting_job, &is_req_job_cser);
						XERR_OK_AB(stat);

						if(is_req_job_cser == XTRUE)
						{
							stat = JOBS_IsSameService(requesting_job, holding_job, &same_service);
							XERR_OK_AB(stat);

							if(XTRUE == same_service)
							{
								*p_can_share = XTRUE;
								*p_is_same_service = XTRUE;
								result_finalized = XTRUE;
								p_extra_info = "(SERVICE)";
							}
							else
							{
								*p_can_share = XFALSE;
								result_finalized = XTRUE;
							}
						}
					}
					else
					{
						switch(requesting_job_type)
						{
							case E_RCM_JOB_TYPE_LIVE:
							case E_RCM_JOB_TYPE_REVIEW_BUFFER:
							{
								stat = JOBS_IsSameService(requesting_job, holding_job, &same_service);
								XERR_OK_AB(stat);

								if(XTRUE == same_service)
								{
									*p_can_share = XTRUE;
									*p_is_same_service = XTRUE;
									result_finalized = XTRUE;
									p_extra_info = "(SERVICE)";
								}
								else
								{
									*p_can_share = XFALSE;
									result_finalized = XTRUE;
								}
							}
								break;
						}
//						*p_can_share = XFALSE;
//						result_finalized = XTRUE;
					}
				}
			}
		}
	}

#endif /*XTVSER_FEATURE_CSER_ENABLE*/

	if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_TBR_SHARING) == XTRUE)
	{
		if(XFALSE == result_finalized)
		{
			switch(requesting_job_type) 
			{
				case E_RCM_JOB_TYPE_RECORDING:
					is_tbr = TUNER_INSTANCE_INTL_IsTimeBasedRecording(p_requesting_job);

					if(is_tbr == XTRUE)
					{
						switch(holding_job_type)
						{
							case E_RCM_JOB_TYPE_REVIEW_BUFFER:
							case E_RCM_JOB_TYPE_RECORDING:
								is_exclusive = XTRUE;
								break;
								
							case E_RCM_JOB_TYPE_LIVE:/*comment it*/
                                stat = JOB_GetProp(p_holding_job, E_LIVE_PROP_LIVE_PLAY_TYPE, PROP_USE_ILLEGAL, &prop_val);
                                XERR_OK_AB(stat);
                                /*TBR and Live Pause can not share the same tuner*/
                                if(E_RCM_LIVE_PLAY_TYPE_PAUSE_LIVE == (E_RCM_LIVE_PLAY_TYPE)prop_val.value.ulongVal)
                                {
                                    is_exclusive = XTRUE;
                                }
							case E_RCM_JOB_TYPE_CDL:
							case E_RCM_JOB_TYPE_DATA_ACQUISITION:
							default:
								break;
						}
					}
					break;
					
				case E_RCM_JOB_TYPE_REVIEW_BUFFER:
					if(holding_job_type == E_RCM_JOB_TYPE_RECORDING)
					{
						is_exclusive = TUNER_INSTANCE_INTL_IsTimeBasedRecording(p_holding_job);
					}
					break;
					
				case E_RCM_JOB_TYPE_LIVE:/*comment it*/
                     stat = JOB_GetProp(p_requesting_job, E_LIVE_PROP_LIVE_PLAY_TYPE, PROP_USE_ILLEGAL, &prop_val);
                     XERR_OK_AB(stat);
                     /*TBR and Live Pause can not share the same tuner*/
                     if(E_RCM_LIVE_PLAY_TYPE_PAUSE_LIVE == (E_RCM_LIVE_PLAY_TYPE)prop_val.value.ulongVal
                        && E_RCM_JOB_TYPE_RECORDING == holding_job_type)
                     {
                        is_exclusive = TUNER_INSTANCE_INTL_IsTimeBasedRecording(p_holding_job);
                     }
                    break;
				case E_RCM_JOB_TYPE_CDL:
				case E_RCM_JOB_TYPE_DATA_ACQUISITION:
					break;

				default:
					XDEBUG_ERROR_1(0u, "Unexpected requesting job type %d",requesting_job_type);
					break;
			}

			if(is_exclusive == XFALSE)
			{
				switch(holding_job_type) 
				{
					case E_RCM_JOB_TYPE_RECORDING:
						switch(requesting_job_type)
						{
							case E_RCM_JOB_TYPE_REVIEW_BUFFER:
							case E_RCM_JOB_TYPE_RECORDING:
								is_exclusive = TUNER_INSTANCE_INTL_IsTimeBasedRecording(p_holding_job);
								break;

							case E_RCM_JOB_TYPE_LIVE:/*comment it*/
							case E_RCM_JOB_TYPE_CDL:
							case E_RCM_JOB_TYPE_DATA_ACQUISITION:
							default:
								break;
						}

		 				break;
					case E_RCM_JOB_TYPE_REVIEW_BUFFER:
						if(requesting_job_type == E_RCM_JOB_TYPE_RECORDING)
						{
							is_exclusive = TUNER_INSTANCE_INTL_IsTimeBasedRecording(p_requesting_job);
						}
						break;
						
					case E_RCM_JOB_TYPE_LIVE:/*comment it*/
					case E_RCM_JOB_TYPE_CDL:
					case E_RCM_JOB_TYPE_DATA_ACQUISITION:
						break;

					default:
						XDEBUG_ERROR_1(0u, "Unexpected requesting job type %d",requesting_job_type);
						break;
				}
			}

			/* is_exclusive meaning:
			is_exclusive = true: at least one of the 2 jobs is exclusive
			is_exclusive = false: both can share */
			if(XTRUE == is_exclusive)
			{
				*p_can_share = XFALSE;
				result_finalized = XTRUE;
			}
		}
	}

	if(XFALSE == result_finalized)
	{
		/* in systems with multiple EPGs verify that both jobs refer to same
		destination */
		if(XFALSE == FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_SINGLE_EPG))
		{
			stat = JOBS_IsSameAssociatedDisplay(requesting_job, holding_job,
				&same_display);
			XERR_OK_AB(stat);

			if(XFALSE == same_display)
			{
				*p_can_share = XFALSE;
				result_finalized = XTRUE;
			}
		}
	}

	if(XFALSE == result_finalized)
	{
		/*if both jobs are live then it is MAIN and PIP live, so we need to return false because
		  both are using different decoders and hence different tuners*/
		if(requesting_job_type == E_RCM_JOB_TYPE_LIVE && holding_job_type == E_RCM_JOB_TYPE_LIVE)
		{
			same_display = XTRUE;

			stat = JOBS_IsSameAssociatedDisplay(requesting_job, holding_job, &same_display);
			XERR_OK_AB(stat);

			if(XFALSE == same_display)
			{
				*p_can_share = XFALSE;
				result_finalized = XTRUE;
			}
		}
	}

	if(XFALSE == result_finalized)
	{
		switch(holding_job_type)
		{
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			da_job_handle = holding_job;
			break;
		case E_RCM_JOB_TYPE_LIVE:
			live_job_handle = holding_job;
			break;
		default:
			break;
		}

		switch(requesting_job_type)
		{
		case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			XDEBUG_ASSERT(XRCM_JOB_HANDLE_ILLEGAL == da_job_handle);
			da_job_handle = requesting_job;
			break;
		case E_RCM_JOB_TYPE_LIVE:
			XDEBUG_ASSERT(XRCM_JOB_HANDLE_ILLEGAL == live_job_handle);
			live_job_handle = requesting_job;
			break;
		default:
			break;
		}

		/* Check whether a live with XSI share request is involved, if there is
		no live the value of is_live_XSI_share is XFALSE from init */
		if(XRCM_JOB_HANDLE_ILLEGAL != live_job_handle)
		{
			stat = IsLiveWithXSIShare(live_job_handle, &is_live_XSI_share);
			XERR_OK_AB(stat);

			/* if the live requests XSI the sharing should be checked according
			to the TS */
			check_ts_sharing = is_live_XSI_share;
		}

		/* If one of the jobs is DA it can share tuner if both jobs refer to
		same transport stream */
		if (XRCM_JOB_HANDLE_ILLEGAL != da_job_handle)
		{
			/* the sharing decision is based on TS when dealing with DA */
			check_ts_sharing = XTRUE;
		}

#ifdef XTVSER_LDAI_TUNER_SHARING
        /* If LDAI Tuner Sharing is enabled, share tuner between LIVE/RECORD/RB jobs
         * and BDL job on the same transport stream. Note that this sharing is not
         * between regular user jobs such as LIVE/RECORD/RB */
        if ((requesting_job_type == E_RCM_JOB_TYPE_LIVE ||
               requesting_job_type == E_RCM_JOB_TYPE_RECORDING ||
               requesting_job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) &&
            (holding_job_type == E_RCM_JOB_TYPE_RECORDING) &&
            (RECORDING_JOB_IsBDL(p_holding_job) == XTRUE))
        {
            XDEBUG_LOW_REPORT_0(0u, "requesting job is LIVE/REC and holding job is BDL, check TS sharing");
            check_ts_sharing = XTRUE;
        }

        if ((holding_job_type == E_RCM_JOB_TYPE_LIVE ||
               holding_job_type == E_RCM_JOB_TYPE_RECORDING ||
               holding_job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) &&
            (requesting_job_type == E_RCM_JOB_TYPE_RECORDING) &&
            (RECORDING_JOB_IsBDL(p_requesting_job) == XTRUE))
        {
            XDEBUG_LOW_REPORT_0(0u, "requesting job is BDL and holding job is LIVE/REC, check TS sharing");
            check_ts_sharing = XTRUE;
        }
#endif /* XTVSER_LDAI_TUNER_SHARING */

		if(XTRUE == check_ts_sharing)
		{
			stat = IsSameTransportStream(requesting_job, holding_job,
				                         &same_transport_stream);
			XERR_OK_AB(stat);

            XDEBUG_HIGH_REPORT_4(0u, "IsSameTransportStream(0x%x,0x%x) returns stat %d and isSame %d",
                                 requesting_job, holding_job, stat, same_transport_stream);

			if(XTRUE == same_transport_stream)
			{
				*p_can_share = XTRUE;
				result_finalized = XTRUE;

				/* if both jobs use XSI (one is DA and other is live with XSI
				share request, then indicate the sharing as XSI as well */
				if((XRCM_JOB_HANDLE_ILLEGAL != da_job_handle) &&
					(XTRUE == is_live_XSI_share))
				{
					*p_is_xsi_share = XTRUE;
					p_extra_info = "(XSI)";
				}
#ifdef XTVSER_LDAI_TUNER_SHARING
                else
                {
                    /* Not same_service and not xsi_share. It is important not to set is_same_service
                       so that SAME_SERVICE sharing is considered more suitable than SAME_TS sharing
                       if one tuner is suitable for SAME_TS and other for SAME_SERVICE */
                    p_extra_info = "(SAME_TS)";
                }
#endif /* XTVSER_LDAI_TUNER_SHARING */
			}
			else
			{
				*p_can_share = XFALSE;
				result_finalized = XTRUE;
			}
		}
		/* not TS sharing */
		else
		{
			stat = JOBS_IsSameService(requesting_job, holding_job, &same_service);
			XERR_OK_AB(stat);

			if(XTRUE == same_service)
			{
				*p_can_share = XTRUE;
				*p_is_same_service = XTRUE;
				result_finalized = XTRUE;
				p_extra_info = "(SERVICE)";
			}
			else
			{
				*p_can_share = XFALSE;
				result_finalized = XTRUE;
			}
		}
	}

	XDEBUG_ASSERT(XTRUE == result_finalized);

	XDEBUG_EXIT_POINT;

	/* If result was not finalized by now, it means that error occurred -
	prevent	the sharing */
	if(XFALSE == result_finalized)
	{
		*p_can_share = XFALSE;
	}

	XDEBUG_LOW_REPORT_4(0u, "requesting job 0x%x and holding job 0x%x can %s share %s\n",
		requesting_job,
		holding_job,
		( (*p_can_share)? "" : "NOT"),
		p_extra_info);

	USE_PTR(p_extra_info)

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TUNER_INSTANCE_DoesAssignmentViolatesSRRule (
	_in_	XRCM_JOB_HANDLE					new_job_handle,
	_in_	RCM_RESOURCE_INSTANCE_ID		instance_id,
	_out_	XBOOL							*is_violated )
	/*!<
	  \Description: Checks if the max sr rule is violated because of the new assignment, we need to consider, releasing jobs,
	  in addition to logical holders to calculate number of tuners used at this moment.
	  \Parameters:
		  \- new_job_handle : Handle of the new job.
		  \- p_assignment : assignment decided by the assigner algorithm
		  \- is_violated : True if the maxsr rule is violatged.
	  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_DoesAssignmentViolatesSRRule)

	XSTATUS 			stat = X_OK;
	RCM_JOB 			*p_new_job = XNULL;
	int 				num_of_sr;
	int				    num_of_enabled_tuners;
	XBOOL				tuner_usage[MW_MAX_TUNERS];
	XUCHAR				num_of_tuner_used = 0;
	RCM_JOB_TYPE		new_job_type;
	XRCM_JOB_HANDLE		participating_jobs[MW_MAX_TUNERS+1];
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
	XBOOL				is_PVOD = XFALSE;
#endif


	/* Safe init */
	*is_violated = XFALSE;
	memset ( tuner_usage, XFALSE, sizeof(tuner_usage) );
	memset ( participating_jobs, XRCM_JOB_HANDLE_ILLEGAL, sizeof(participating_jobs));

	stat = JOBS_GetJobByHandle(new_job_handle, &p_new_job);
	XERR_AB(stat == X_OK);

	stat = JOB_GetType(p_new_job, &new_job_type);
	XERR_OK_AB(stat);

	if( new_job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER )
	{
		return (stat);
	}
	/* Get number of SR to be supported */
	stat = RCM_PROJ_GetNumOfSR ( &num_of_sr );
	XERR_OK_AB(stat);

#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
	if(( new_job_type == E_RCM_JOB_TYPE_RECORDING) && (num_of_sr > CLIENT_MAX_LINEAR_SR ))
	{
		is_PVOD = RECORDING_JOB_IsPVOD(p_new_job);
		if(is_PVOD == XTRUE)
		{
			return (stat);
		}
	}
#endif

#ifdef XTVSER_FEATURE_CSER_ENABLE
	{
		XBOOL is_cser_booking;

		stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_new_job, &is_cser_booking);
		XERR_OK_AB(stat);

		/*don't include the CSER recording job*/
		if(is_cser_booking == XTRUE)
		{
			return stat;
		}
	}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

	XDEBUG_LOW_REPORT_2(0u, "New Job Type[%d] Job_handle [0x%x]", new_job_type, new_job_handle);

	/* Get number of SR to be supported */
	stat = RCM_PROJ_GetNumOfSR ( &num_of_sr );
	XERR_OK_AB(stat);

	/* Get number of tuners enabled */
	stat = RCM_PROJ_GetNumEnabledTuners ( &num_of_enabled_tuners );
	XERR_OK_AB(stat);

	/* Only when number of enabled tuners is greater than number of SR to support this should be validated */
	/* It is not possible to have num_of_enabled_tuners < num_of_sr*/
	/* In case both are equal then SR rule need not be checked */
	if ( num_of_enabled_tuners >  num_of_sr )
	{
		stat = CalculateNumOfTunerUsed ( E_RESOURCE_USE_HOLDERS_VIEW_ID, tuner_usage, &num_of_tuner_used, &participating_jobs);
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_1(0u, "No of holders [%d]", num_of_tuner_used);

		stat = CalculateNumOfTunerUsed ( E_RESOURCE_USE_RELEASERS_VIEW_ID, tuner_usage, &num_of_tuner_used, &participating_jobs );
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_1(0u, "No of releasers [%d]", num_of_tuner_used);

		if ( tuner_usage[instance_id-1] == XFALSE )
		{
			participating_jobs[num_of_tuner_used] = new_job_handle;
			++num_of_tuner_used;
		}

		/* ULive02369894 : Partial/Failed recording are seen when num_of_enabled_tuners > num_of_sr 
		   Issue Description: When more no. of recording starting at same time are participating, extra 
		   				 	  unused tuner are utilized even though the max_sr is less than max_enabled_tuners
		   Solution :		Reducing the num_of_tuner_used for more than 1 job of same service
		   					using extra tuners 
		*/
		stat = RecalculateNumOfTunerUsed (&participating_jobs, &num_of_tuner_used);
		XERR_OK_AB(stat);
		
		if ( num_of_tuner_used > num_of_sr )
		{
			XDEBUG_LOW_REPORT_0(0u, "Violated");
			*is_violated = XTRUE;
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS CalculateNumOfTunerUsed (
						_in_   RCM_VIEW_ID		id,
						XBOOL *tuner_usage,
						XUCHAR *num_of_tuner_used,
						XRCM_JOB_HANDLE *p_participating_jobs)
{
	XDEBUG_DEFINE_FUNC(CalculateNumOfTunerUsed)

	XSTATUS 			stat = X_OK;
	XSTATUS 			enable_stat = X_ERROR;
	RCM_JOB 			*p_job = XNULL;
	OBC 				obc = XNULL;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;

	XBOOL								is_dirty = XFALSE;
	int									num_returned = 0;
	XRCM_JOB_HANDLE						current_job = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_RESOURCE_USES_ASSIGNMENT_SET 	assignment;

	/* data for the view on all tuner */
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource =  XNULL;
	RCM_RESOURCE_IDENTIFIER	any_tuner_id = {
					F_RCM_RESOURCE_TYPE_TUNER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL};
	RCM_JOB_TYPE		job_type;
	XBOOL is_live_exist = XFALSE;
	XLONG live_instance_id = -1;
	XUSHORT tuner_ids[MAX_TUNERS] = {0};
	XUSHORT tuner_count = 0;
        XBOOL   is_tuner_reserved_for_live = XFALSE;
        int     loop = 0;

#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
	XBOOL							    is_PVOD = XFALSE;
	int							    num_of_sr;
#endif

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
    XBOOL is_pip_live = XFALSE;
#endif

	tuner_trivial.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
	tuner_trivial.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
	tuner_trivial.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	tuner_trivial.num_uses = 1;
	tuner_trivial.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(id, &p_view_ref);
	XERR_OK_AB(stat);

	enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &tuner_trivial);
	stat = enable_stat;
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	XERR_OK_AB(stat);
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
		/* Get number of SR to be supported */
		stat = RCM_PROJ_GetNumOfSR(&num_of_sr);
		XERR_OK_AB(stat);
#endif
        stat = RCM_PROJ_IsTunerReservedForLive(&is_tuner_reserved_for_live);
        if(stat != X_OK) {
            stat = X_OK;
            is_tuner_reserved_for_live = XFALSE;
        }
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

                        if(is_tuner_reserved_for_live) {
			    switch(job_type)
                            {
                                case E_RCM_JOB_TYPE_LIVE:
                                {
                                    is_live_exist = XTRUE;

                                    stat = JOB_GetCurrentAssignment (p_job, &assignment);
                                    XERR_OK_AB(stat);

                                    stat = RESOURCES_SET_FindResource(&assignment,&any_tuner_id, &p_resource);
                                    XERR_OK_AB(stat);

                                    if(p_resource != NULL)
                                    {
                                        live_instance_id = p_resource->resource_identifier.instance_id;
                                    }
				}
                                break;

				case E_RCM_JOB_TYPE_REVIEW_BUFFER:
                                    break;

				case E_RCM_JOB_TYPE_RECORDING:
				{
                                    stat = JOB_GetCurrentAssignment (p_job, &assignment);
                                    XERR_OK_AB(stat);

                                    stat = RESOURCES_SET_FindResource(&assignment,&any_tuner_id, &p_resource);
                                    XERR_OK_AB(stat);

                                    if(p_resource != NULL)
                                    {
#if 0
                                        /*if both live and recording using the same tuner then don't include*/
                                        if((is_live_exist == XTRUE)
                                           && (live_instance_id == p_resource->resource_identifier.instance_id))
                                        {
                                            break;
                                        }
#endif

                                        tuner_ids[tuner_count++] =  p_resource->resource_identifier.instance_id;

#ifdef XTVSER_FEATURE_CSER_ENABLE
                                        {
                                            XBOOL is_cser_booking;

                                            stat = TUNER_INSTANCE_INTL_IsCSERBookingType (p_job, &is_cser_booking);
                                            XERR_OK_AB(stat);

                                            /*don't include the CSER recording job*/
                                            if(is_cser_booking == XTRUE)
                                            {
                                                break;
                                            }
                                        }
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

                                        if ( tuner_usage[p_resource->resource_identifier.instance_id-1] == XFALSE )
                                        {
                                            tuner_usage[p_resource->resource_identifier.instance_id-1] = XTRUE;
                                            ++(*num_of_tuner_used);
                                        }
                                    }
				}
				break;

                                default:
                                    break;
                            }

			    if(is_live_exist == XTRUE)
                            {
                                loop = 0;

                                for(loop = 0; loop < MAX_TUNERS; loop++)
                                {
                                    if((live_instance_id == tuner_ids[loop]) && (*num_of_tuner_used >0))
                                    {
                                        --(*num_of_tuner_used);
                                    }
                                }
                            }
                        }
#ifdef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
			/* Consider only Live and recording alone as RB can't exists without live other than live streaming use case */
			if((job_type!=E_RCM_JOB_TYPE_REVIEW_BUFFER)&&(job_type!=E_RCM_JOB_TYPE_STREAMING))
			{
				stat = JOB_GetCurrentAssignment (p_job, &assignment);
				XERR_OK_AB(stat);

				stat = RESOURCES_SET_FindResource(&assignment,&any_tuner_id, &p_resource);
				XERR_OK_AB(stat);

				if ( p_resource != NULL )
				{
					if ( tuner_usage[p_resource->resource_identifier.instance_id-1] == XFALSE )
					{
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
						if(job_type==E_RCM_JOB_TYPE_RECORDING)
						{
							is_PVOD = RECORDING_JOB_IsPVOD(p_job);
						}

						if(((is_PVOD == XTRUE) && (num_of_sr == CLIENT_MAX_LINEAR_SR)) ||
							((is_PVOD == XFALSE) && (num_of_sr >= CLIENT_MAX_LINEAR_SR)))
#endif
						{
							 tuner_usage[p_resource->resource_identifier.instance_id-1] = XTRUE;
							 ++(*num_of_tuner_used);
						}
					}
				}
			}
#else
            if(is_tuner_reserved_for_live == XFALSE) {

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
            stat = TUNER_INSTANCE_IsPIPLive(p_job, &is_pip_live);
            XERR_OK_AB(stat);

            if(XFALSE == is_pip_live)
            {
#endif /* FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING */
			stat = JOB_GetCurrentAssignment (p_job, &assignment);
			XERR_OK_AB(stat);

			stat = RESOURCES_SET_FindResource(&assignment,&any_tuner_id, &p_resource);
			XERR_OK_AB(stat);

			if ( p_resource != NULL )
			{
				if ( tuner_usage[p_resource->resource_identifier.instance_id-1] == XFALSE )
				{
					tuner_usage[p_resource->resource_identifier.instance_id-1] = XTRUE;
					p_participating_jobs[*num_of_tuner_used] = current_job;
					++(*num_of_tuner_used);
				}
			}
#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
            }
#endif /* FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING */
            }
#endif /* XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING */

		}
	}
	while ( (num_returned > 0) && (is_dirty == XFALSE) );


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

PRVFUNC XSTATUS RecalculateNumOfTunerUsed (
					_in_   		XRCM_JOB_HANDLE *p_participating_jobs,
					_in_out_ 	XUCHAR *num_of_tuner_used)
{
	XDEBUG_DEFINE_FUNC(RecalculateNumOfTunerUsed)

	XSTATUS 	stat = X_OK;
	int			i = 0, j = 0;
	XBOOL 		 isSame = XFALSE;
	int 		numTuners = *num_of_tuner_used;
	
	if (numTuners > 1)
	{
        for(i=0; (i<numTuners) && (p_participating_jobs[i] != XRCM_JOB_HANDLE_ILLEGAL); ++i)
		{
            for(j = i+1; (j<numTuners) && (p_participating_jobs[j] != XRCM_JOB_HANDLE_ILLEGAL); ++j)
				{
					// Making NULL of one of the repeating job in an array
					if(p_participating_jobs[i] == p_participating_jobs[j])
					{
						p_participating_jobs[j] = XRCM_JOB_HANDLE_ILLEGAL;
					}
					else
					{
						stat = JOBS_IsSameService(p_participating_jobs[i], p_participating_jobs[j], &isSame);
						XERR_OK_AB(stat);

						if (XTRUE == isSame)
						{
							// Decrementing the num_of_tuner_used if both the jobs are from same service.
							p_participating_jobs[j] = XRCM_JOB_HANDLE_ILLEGAL;
							*num_of_tuner_used--;
						}
					}
				}
			}
		}

	XDEBUG_LOW_REPORT_1(0u, "No. of tuner used = %d", *num_of_tuner_used);
	
	XDEBUG_EXIT_POINT;
	return stat;
}


#ifdef XTVSER_FEATURE_CSER_ENABLE

PRVFUNC XSTATUS TUNER_INSTANCE_INTL_IsCSERBookingType(RCM_JOB *p_job, XBOOL* p_is_cser_booking)
{
	XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_INTL_IsCSERBookingType)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_val;

	*p_is_cser_booking = XFALSE;

	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);

	if(prop_val.value.ulongVal == F_XBOOKING_TYPE_CSER)
	{
		XDEBUG_LOW_REPORT_0(0u, "job is cser booked");
		*p_is_cser_booking = XTRUE;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

#endif /*XTVSER_FEATURE_CSER_ENABLE*/

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
PUBFUNC XSTATUS TUNER_INSTANCE_IsPIPLive(_in_ RCM_JOB *p_job, XBOOL *is_pip_live)
{
    XSTATUS                     stat                   = X_OK;
    E_RCM_LIVEJOB_TYPE          req_live_job_subtype   = E_RCM_LIVEJOB_TYPE_UNDEF;
    RCM_JOB_TYPE                job_type               = E_RCM_JOB_TYPE_UNDEF;
    RCM_JOB_PROPERTY_VALUE      job_prop_val;

    XDEBUG_DEFINE_FUNC(TUNER_INSTANCE_IsPIPLive)

    *is_pip_live = XFALSE;

    stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);

    if(job_type == E_RCM_JOB_TYPE_LIVE)
    {
        stat = JOB_GetProp(p_job, E_LIVE_PROP_LIVE_SUBTYPE, PROP_USE_ILLEGAL, &job_prop_val);
        XERR_OK_AB(stat);

        req_live_job_subtype = job_prop_val.value.ulongVal;

        if (req_live_job_subtype == E_RCM_LIVEJOB_TYPE_PIP) *is_pip_live = XTRUE;
    }

    XDEBUG_EXIT_POINT;
    return stat;
}
#endif /* FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING */

/*============================  E   O    F  =================================*/
