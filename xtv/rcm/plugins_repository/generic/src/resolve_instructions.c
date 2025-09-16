/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
  Builds conflict resolution instructions for jobs.
  The instructions are sent to RM in order to commit the resolution.

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "job.h"
#include "job_private.h"
#include "recording_job.h"
#include "resolve_instructions.h"
#include "resource_uses.h"
#include "live_job.h"
#include "xtv1_037.h"
#include "observed_container.h"
#include "views_manager.h"
#include "type2str.h"

/* xinfo is required for ctlg to compile */
#include "xinfo.h"
#include "ctlg.h"

/* In order to convert record-state to string. */
#include "record.h"
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#include "transcode_job.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("resolve_instructions.c", RCM)

#ifdef RCM_PATCHES
/* This definition MAX_STATE_STRING_LEN appears in record.c and we need to use
 it in order to convert record state to string. As long as this definition is
 in record.c file and not in record.h we need to have our definition with the
 same value.*/
#define RCM_MAX_STATE_STRING_LEN	(30)
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS ReleaseAllAssignment(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment);

PRVFUNC XSTATUS KeepReleasedDiskSpace(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PRVFUNC XSTATUS KeepReleasedDiskReserved(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment);
#endif

PRVFUNC XSTATUS ExtractReleasingListFromAssignment(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET  *p_assignment,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET  *p_releasing);

PRVFUNC	XBOOL HasSpecificResource(
					_in_	RCM_JOB				*p_job,
					_in_	RCM_RESOURCE_TYPE	resource_type,
					_in_	RCM_USE_TYPE		use_type);

PRVFUNC	XSTATUS	HasTuner(
					_in_	RCM_JOB				*p_job,
					_out_	XBOOL				*p_has_tuner);


PRVFUNC	XSTATUS	IsSecondJobInB2B(
					_in_	XRCM_JOB_HANDLE		job,
					_out_	XBOOL				*p_is_second);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC void PrintResourceSet(
		_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET   *p_resource_set);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
                   _in_        XRCM_JOB_HANDLE                 job_handle,
                   _in_        RCM_JOB_FAIL_REASON			   reason,
				   _in_		   XRCM_JOB_HANDLE				   *p_tuner_holders,
				   _in_		   int							   num_of_jobs,
				   _in_		   RCM_CONFLICT_TYPE			   conflict_type,
                   _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info,
				   _out_	   XBOOL						   *p_is_valid)
{
	XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildStopRecordingInstruction)

    XSTATUS							stat = X_OK;
    RCM_JOB                         *p_job = XNULL;
	JOB_PROP_INFO					job_prop_info;
	RCM_JOB_PROPERTY_VALUE			job_prop_val;
	XUCHAR							record_state = 0;
	int								i = 0;

	XBOOL							keep_disk_space = XFALSE;

	XBOOL							has_fixed_disk = XFALSE;
	XBOOL							has_oc_disk = XFALSE;
	XBOOL							has_tuner = XFALSE;
	XBOOL							is_series = XFALSE;
	XBOOL							is_second = XFALSE;

	/* indicates that the recording should delete content already recorded, and keep the request for
	recording valid, in case a tuner becomes available. */
	XBOOL							delete_and_keep_request = XFALSE;
    XBOOL                           no_disk_rb_dependant = XFALSE;

	XDEBUG_ASSERT(p_info != XNULL);
	XDEBUG_ASSERT(p_is_valid != XNULL);

	/* Safe init. Usually the instruction will be valid*/
	*p_is_valid = XTRUE;

	XDEBUG_LOW_REPORT_2(0u, "Canceling recording 0x%x reason %d", job_handle, reason);

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	p_info->instruction.job = job_handle;

	/* 2. Update instruction sent to job's client (PSC) */
	/* Clean the instruction. */
	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_NONE;

	/* Get the record state of the event.*/
	job_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	job_prop_info.prop = E_REC_PROP_RECORD_STATE;
	stat = JOB_COMMON_GetCachedProperty(p_job, &job_prop_info, &job_prop_val);
	XERR_OK_AB(stat);
	record_state = job_prop_val.value.ucharVal;

	stat = JOB_GetPropBool(p_job, E_REC_PROP_STRATEGY_SERIES, PROP_USE_ILLEGAL, &is_series);
	XERR_OK_AB(stat);

	has_fixed_disk = HasSpecificResource(p_job, F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_SPACE);
	has_oc_disk = HasSpecificResource(p_job, F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE);
	stat = HasTuner(p_job, &has_tuner);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_3(0u, "Record state = 0x%x has tuner = %d has fixed disk = %d ", record_state, has_tuner, has_fixed_disk);

#ifdef RCM_PATCHES
	/* For unknown reason this function is called sometime for a recording job that dosn't have tuner but
	have a fixed disk. this strange assignment cause an instruction of only FORGO, and this is not
	acceptable by the PSC_RCM. We give STOP_RECORDING in all cases and this is o.k by PSC*/
	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_RECORDING;
#endif


	/* Remove from catalog */
	switch ( conflict_type )
	{
	case E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE:
		if (reason == E_RCM_JOB_FAIL_REASON_DISK_DELETE )
		{
#ifdef XTVSER_FEATURE_CSER_ENABLE
			XULONG							booking_type = 0;;
			RCM_JOB_PROPERTY_VALUE			prop_val = {0, 0};			
			
			stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
			XERR_OK_AB(stat);
			
			booking_type = prop_val.value.ulongVal;
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

			p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG;
#ifdef XTVSER_FEATURE_CSER_ENABLE
			/* This function will be called for user quota deletion only. User quota contains manual recordings. 
				So checking if this event is booked for PrimeTime also.*/
			//if((booking_type & F_XBOOKING_TYPE_CSER) != 0)
			if (IS_BIT_SET(booking_type, F_XBOOKING_TYPE_CSER))
			{
				/* if the event is booked for PrimeTime also, then we need not delete the content, 
				just give intruction to reset manual recording flag.*/
				BIT_SET(p_info->instruction.instruction, F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_MANUAL_RECORDING);
				//p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_MANUAL_RECORDING;
				
				/* For PT+Manual recordings, content is not released and only booking type flags are reset. So resources that are
				assigned to this recording should not be released. Therefore no new assignments should be taken for the same resources*/
				p_info->dont_handle_new_assignement = XTRUE;
			}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
			
		}
		else
		{
			/* Stopping a recording in disk immediate - might be a recording that
			never started if reason was job assignment. If this is the case
			then mark the job as cancelled by the user and set its requirement.
			Note that setting the requirement ID is needed because no resources
			are released for the job and without that its requirement won't change */
			if (has_oc_disk == XFALSE)
			{
				if (has_fixed_disk)
				{
					stat = JOB_SetRequirementId(p_job, E_JR_REQUIREMENT_ID_DISK_FIX);
					XERR_OK_AB(stat);
				}
				else
				{
					stat = JOB_SetRequirementId(p_job, E_JR_REQUIREMENT_ID_EMPTY);
					XERR_OK_AB(stat);

                    /* CQ 93797 - if this is a RB recording then it must be
                     forgo so it will be stopped not canceled and re-tried */
                    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_RB, PROP_USE_ILLEGAL,
                                           &no_disk_rb_dependant);
					XERR_OK_AB(stat);
				}

				stat = JOB_SetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT, PROP_USE_ILLEGAL, XTRUE);
				XERR_OK_AB(stat);
				XDEBUG_LOW_REPORT_1(0u, "job 0x%x marked as requiring current assignment", job_handle);
			}
		}
		break;

	case E_RCM_CONFLICT_TYPE_REMINDER: /* CQ123883: Fall through with TUNER_BOOKING is intentional.
										  Changes to the behavior for booking conflict may require
										  a change to the instruction built for reminder conflicts */
	case E_RCM_CONFLICT_TYPE_TUNER_BOOKING:
		if ( (has_fixed_disk == XFALSE) || (record_state == E_RECORD_STATE_SGT) || (record_state == E_RECORD_STATE_PRE_TUNE) )
		{
			if (is_series == XFALSE)
			{
				p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG;
			}
			else
			{
				p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_MAKE_GHOST;
			}
		}
		break;

	case E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_WITH_USER:
		if ( (has_fixed_disk == XFALSE) )
		{
			if (is_series == XFALSE)
			{
				p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG;
			}
			else
			{
				p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_MAKE_GHOST;
			}
		}
		/* Edge case when canceling a stored event, no instruction should be sent.
		In booking conflict stored event are handled before calling to this function*/
		if ( (has_tuner == XFALSE) && (has_fixed_disk == XTRUE ) &&
			(conflict_type == E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_WITH_USER) )
		{
			/* Job only has fixed disk - Set property denoting that current
			assignment is also the job's requirement.
			Set requirement to disk fix - Since no resources are released then
			JR_RequirementChangeTakeEffect() is not called and if requirement
			is not set then job will still require tuner and disk OC */
			stat = JOB_SetRequirementId(p_job, E_JR_REQUIREMENT_ID_DISK_FIX);
			XERR_OK_AB(stat);

			stat = JOB_SetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
            /* Settg inbelow property to TRUE, so that FF filter avoids this event in the immediate cycle.
				This property will be reset when E_INTERNAL_REC_RECORDED is updated for the job.
				This is done avoid an edge case, where use books a stopped rec again and that event participates in RTC and chosen to stop again.
				Since, no resource is released in this case, FF considers this event until catalog prop update arrived.*/
			stat = JOB_SetPropBool(p_job, E_REC_PROP_MOVING_TO_RECORDED, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x marked as requiring current assignment", job_handle);
		}
		break;
	default :
		XDEBUG_LOW_REPORT_1(0u, "The event shouldn't be removed from catalog in conflict type %d", conflict_type);
	}

	/* In order to solve CQ 92172 we need to know in case of conflict type
	E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_B2B_SAME_SERVICE_WITH_LIVE
	whether the job to be stopped is the first or the second.*/
	if ( conflict_type == E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_B2B_SAME_SERVICE_WITH_LIVE)
	{
		stat = IsSecondJobInB2B(job_handle, &is_second);
		XERR_OK_AB(stat);
	}

	/* When stopping event in SGT in internal conflict, or if stopping the second event in
	b2b with live assignment policy conflict, the content of the event should be deleted, and
	the requirement to record should remain valid.
	For convenience and readability we save those two long condition in a boolean flag.*/
	delete_and_keep_request = CAST2BOOL( ( (conflict_type == E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_INTERNAL) &&
			((record_state == E_RECORD_STATE_SGT)|| (record_state == E_RECORD_STATE_PRE_TUNE)) )
			||( (conflict_type == E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_B2B_SAME_SERVICE_WITH_LIVE) &&
			(is_second == XTRUE) ) );

	if ( ((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0)
		|| ((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_MAKE_GHOST) != 0) )
	{
		if ((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0)
		{
			stat = JOB_SetPropBool(p_job, E_REC_PROP_REMOVING, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x should be removed from catalog", job_handle);
		}
		/* Set the property of the job so RCM will know how to treat this job
		until it will be removed from catalog or made active again.*/
		stat = JOB_SetPropBool(p_job, E_REC_PROP_INVISIBLE, PROP_USE_ILLEGAL, XTRUE);
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_1(0u, "job 0x%x should be invisible", job_handle);
		/* invisible jobs should also have no requirement */
		stat = JOB_SetRequirementId(p_job, E_JR_REQUIREMENT_ID_EMPTY);
		XERR_OK_AB(stat);

		stat = JOB_SetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT, PROP_USE_ILLEGAL, XTRUE);
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_1(0u, "job 0x%x marked as requiring current assignment", job_handle);
	}
	else
	{
		/* see definition of delete_and_keep_request */
		if ( delete_and_keep_request == XFALSE )
		{
			keep_disk_space = XTRUE;
		}
	}

	/* Setting FORGO flag.*/

	/* if MAKE_GHOST - always FORGO*/
	if ( (p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_MAKE_GHOST) != 0)
	{
		p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO;
	}

	else if  ( ((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0 )
        || (has_fixed_disk == XTRUE)
        || (no_disk_rb_dependant == XTRUE) )
	{
		if ( delete_and_keep_request == XFALSE)
		{
			p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO;
		}

	}

	XDEBUG_LOW_REPORT_4(0u, "Built p_info->instruction 0x%x for job 0x%x conflict type 0x%x record state 0x%x", p_info->instruction.instruction, job_handle, conflict_type, record_state);

	if ( *p_is_valid == XFALSE )
	{
		XDEBUG_LOW_REPORT_0(0u, "There is no instruction to be sent");
		return X_OK;
	}

	/* If as a result of internal conflict the instruction is only to stop the recording (without forgo)
	CQ 98717. Note: F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_RECORDING is set ni all cases. */
	if( (conflict_type == E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_INTERNAL) &&
		((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) == 0) &&
		((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO) == 0) )
	{
		stat = JOB_SetPropBool(p_job, E_REC_PROP_STOPPED_WITHOUT_FORGO, PROP_USE_ILLEGAL, XTRUE);
		XERR_OK_AB(stat);
	}

	/* 3. Update instruction data */

    p_info->instruction.info.reason = reason;

	/* make sure we don't have too many jobs in the list */
	XDEBUG_ASSERT(num_of_jobs <= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS);
	for ( i = 0 ; i < num_of_jobs; ++i )
	{
		p_info->instruction.info.job[i] = p_tuner_holders[i];
	}
	p_info->instruction.info.num_jobs = num_of_jobs;

	/* 4. Update resources to release */

	/* Leave in list all resources in assigned mode, so they will be released */
	stat = JOB_GetCurrentAssignment(p_job, &p_info->new_assignment);
	XERR_GO(stat == X_OK);


#ifdef XTVSER_FEATURE_CSER_ENABLE

	if(	((conflict_type == E_RCM_CONFLICT_TYPE_TUNER_BOOKING)
			&& (reason == E_RCM_JOB_FAIL_REASON_TBC_USER_CANCELLED_WITH_CSER))
		||
			((conflict_type == E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_INTERNAL)
			&& (reason == E_RCM_JOB_FAIL_REASON_TIC_CANCELLED_WITH_CSER))
			/* Do not release assignments if the instruciton is "delete only manual recording" and conflict type is "disk immediate"
				as this event is booked for prime time also*/
		|| ((conflict_type == E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE)
		   && (IS_BIT_SET(p_info->instruction.instruction, F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_MANUAL_RECORDING))) )
		
	{
	}
	else
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
	{
	stat = ReleaseAllAssignment(&p_info->new_assignment);
	XERR_OK_AB(stat);

	if(keep_disk_space)
	{
		stat = KeepReleasedDiskSpace(&p_info->new_assignment);
		XERR_OK_AB(stat);
	}
	}

	/* 5. Update flags used by RM */
	p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

#ifdef XTVSER_FEATURE_CSER_ENABLE
	if(	((conflict_type == E_RCM_CONFLICT_TYPE_TUNER_BOOKING)
			&& (reason == E_RCM_JOB_FAIL_REASON_TBC_USER_CANCELLED_WITH_CSER))
		||
			((conflict_type == E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_INTERNAL)
				&& (reason == E_RCM_JOB_FAIL_REASON_TIC_CANCELLED_WITH_CSER))
		|| ((conflict_type == E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE)
		   && ((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_MANUAL_RECORDING) != 0)))
	{
		/*This code part will get executed for any of the above 3 ORed cases are true. So again checking particularly 
			third OR case for disk immediate conflict*/
		if((conflict_type == E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE)
			&& (IS_BIT_SET(p_info->instruction.instruction, F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_MANUAL_RECORDING)) )
		{
			p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;
		}
		else
		{
			p_info->commit_options |= F_RM_COMMIT_RESOLUTION_FLAGS_ASSIGN_CONTEXT;
		}
	}
	else
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
	{
	/* 6. Update the job's new assignment */
	stat = ExtractReleasingListFromAssignment(
		&p_info->new_assignment, &p_info->instruction.resources_to_release);
	XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;

}

#ifdef XTVSER_FEATURE_CSER_ENABLE

PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildDiskDeleteInstruction(
                   _in_        XRCM_JOB_HANDLE                 job_handle,
                   _in_        RCM_JOB_FAIL_REASON			   reason,
				   _in_		   XRCM_JOB_HANDLE				   *p_tuner_holders,
				   _in_		   int							   num_of_jobs,
				   _in_		   RCM_CONFLICT_TYPE			   conflict_type,
                   _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info,
				   _out_	   XBOOL						   *p_is_valid)
{
	XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildDiskDeleteInstruction)

    XSTATUS							stat = X_OK;
    RCM_JOB                         *p_job = XNULL;
	int								i = 0;

	XBOOL							keep_disk_space = XFALSE;
	XBOOL							has_fixed_disk = XFALSE;
	XBOOL							has_oc_disk = XFALSE;
	
	/* indicates that the recording should delete content already recorded, and keep the request for
	recording valid, in case a tuner becomes available. */
    XBOOL                           no_disk_rb_dependant = XFALSE;
	RCM_JOB_PROPERTY_VALUE			prop_val;
	XULONG							booking_type;

	XDEBUG_ASSERT(p_info != XNULL);
	XDEBUG_ASSERT(p_is_valid != XNULL);

	/* Safe init. Usually the instruction will be valid*/
	*p_is_valid = XTRUE;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	p_info->instruction.job = job_handle;

	/* 2. Update instruction sent to job's client (PSC) */
	/* Clean the instruction. */
	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_RECORDING;

	has_fixed_disk = HasSpecificResource(p_job, F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_SPACE);
	has_oc_disk = HasSpecificResource(p_job, F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE);
	XERR_OK_AB(stat);
	
	stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);

	booking_type = prop_val.value.ulongVal;
	
	/* Remove from catalog */
	switch ( conflict_type )
	{
		case E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE:
		{
			if (reason == E_RCM_JOB_FAIL_REASON_DISK_DELETE_FOR_CSER)
			{
				p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG;

				/* This function will be called for network quota deletion only. Network quota contains PT and PDL recordings. 
				So checking if this event is booked other than prime time.*/
				//if((booking_type & (~F_XBOOKING_TYPE_CSER)) != 0) 
				if (IS_BIT_OTHER_SET(booking_type, F_XBOOKING_TYPE_CSER))
				{
					BIT_SET(p_info->instruction.instruction, F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_CSER_RECORDING);
					//p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_CSER_RECORDING;
					
					/*For PT+Manual recordings, content is not released and only booking type flags are reset. So resources that are
					assigned to this recording should not be released. Therefore not new assignments should be taken for the same resource.*/
					p_info->dont_handle_new_assignement = XTRUE;
					
				}
			}
			else
			{
				/* Stopping a recording in disk immediate - might be a recording that
				never started if reason was job assignment. If this is the case
				then mark the job as cancelled by the user and set its requirement.
				Note that setting the requirement ID is needed because no resources
				are released for the job and without that its requirement won't change */
				if (has_oc_disk == XFALSE)
				{
					if (has_fixed_disk)
					{
						stat = JOB_SetRequirementId(p_job, E_JR_REQUIREMENT_ID_DISK_FIX);
						XERR_OK_AB(stat);
					}
					else
					{
						stat = JOB_SetRequirementId(p_job, E_JR_REQUIREMENT_ID_EMPTY);
						XERR_OK_AB(stat);

	                    /* CQ 93797 - if this is a RB recording then it must be
	                     forgo so it will be stopped not canceled and re-tried */
	                    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_RB, PROP_USE_ILLEGAL,
	                                           &no_disk_rb_dependant);
						XERR_OK_AB(stat);
					}

					stat = JOB_SetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT, PROP_USE_ILLEGAL, XTRUE);
					XERR_OK_AB(stat);
					XDEBUG_LOW_REPORT_1(0u, "job 0x%x marked as requiring current assignment", job_handle);
				}
			}
		}
		break;

		default:
		{
			XDEBUG_LOW_REPORT_1(0u, "The event shouldn't be removed from catalog in conflict type %d", conflict_type);
		}
	}

	if ((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0)
	{
		/*Reset event properties only if "delete only cser recording" flag is not set. This function will be called only 
		 for network quota deletion. So the event should be removed, only if this flag is not set.*/
		if((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_CSER_RECORDING) == 0)
		{
			stat = JOB_SetPropBool(p_job, E_REC_PROP_REMOVING, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
			/* Set the property of the job so RCM will know how to treat this job
			until it will be removed from catalog or made active again.*/
			stat = JOB_SetPropBool(p_job, E_REC_PROP_INVISIBLE, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);

			/* invisible jobs should also have no requirement */
			stat = JOB_SetRequirementId(p_job, E_JR_REQUIREMENT_ID_EMPTY);
			XERR_OK_AB(stat);

			stat = JOB_SetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
		}
	}
	else
	{
		keep_disk_space = XTRUE;
	}

	/* Setting FORGO flag.*/

	/* if MAKE_GHOST - always FORGO*/
	if  ( ((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0 )
        || (has_fixed_disk == XTRUE)
        || (no_disk_rb_dependant == XTRUE) )
	{
		p_info->instruction.instruction |= F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO;
	}

	/* 3. Update instruction data */

    p_info->instruction.info.reason = reason;

	/* make sure we don't have too many jobs in the list */
	XDEBUG_ASSERT(num_of_jobs <= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS);
	
	for ( i = 0 ; i < num_of_jobs; ++i )
	{
		p_info->instruction.info.job[i] = p_tuner_holders[i];
	}

	p_info->instruction.info.num_jobs = num_of_jobs;

	/* 4. Update resources to release */

	if((p_info->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_CSER_RECORDING) == 0)
	{
		/* Leave in list all resources in assigned mode, so they will be released */
		stat = JOB_GetCurrentAssignment(p_job, &p_info->new_assignment);
		XERR_GO(stat == X_OK);

		stat = ReleaseAllAssignment(&p_info->new_assignment);
		XERR_OK_AB(stat);

		if(keep_disk_space)
		{
			stat = KeepReleasedDiskSpace(&p_info->new_assignment);
			XERR_OK_AB(stat);
		}
		
		/* 5. Update flags used by RM */
		p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

		/* 6. Update the job's new assignment */
		stat = ExtractReleasingListFromAssignment(&p_info->new_assignment, &p_info->instruction.resources_to_release);
		XERR_OK_AB(stat);
	}
	else
	{
		/* 5. Update flags used by RM */
		p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;
	}
	
	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;

}

#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopTranscodeInstruction(
                   _in_        XRCM_JOB_HANDLE                 job_handle,
                   _in_        RCM_JOB_FAIL_REASON			   reason,
				   _in_		   XRCM_JOB_HANDLE				   *p_decoders_holders,
				   _in_		   int							   num_of_jobs,
				   _in_		   RCM_CONFLICT_TYPE			   conflict_type,
                   _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info,
				   _out_	   XBOOL						   *p_is_valid)
{
	XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildStopTranscodeInstruction)

    XSTATUS							stat = X_OK;
    RCM_JOB                         *p_job = XNULL;
	int								i = 0;
	XBOOL							has_reserved_disk = XFALSE;
	XBOOL							has_oc_disk = XFALSE;


	XDEBUG_ASSERT(p_info != XNULL);
	XDEBUG_ASSERT(p_is_valid != XNULL);

	/* Safe init. Usually the instruction will be valid*/
	*p_is_valid = XTRUE;

	XDEBUG_LOW_REPORT_2(0u, "Canceling recording 0x%x reason %d", job_handle, reason);

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	p_info->instruction.job = job_handle;

	/* 2. Update instruction sent to job's client (PSC) */
	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_TRANSCODE;

	has_reserved_disk = HasSpecificResource(p_job, F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_RESERVATION);
	has_oc_disk = HasSpecificResource(p_job, F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE);

    p_info->instruction.info.reason = reason;

	/* make sure we don't have too many jobs in the list */
	XDEBUG_ASSERT(num_of_jobs <= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS);
	for ( i = 0 ; i < num_of_jobs; ++i )
	{
		p_info->instruction.info.job[i] = p_decoders_holders[i];
	}
	p_info->instruction.info.num_jobs = num_of_jobs;

	/* 4. Update resources to release */

	/* Leave in list all resources in assigned mode, so they will be released */
	stat = JOB_GetCurrentAssignment(p_job, &p_info->new_assignment);
	XERR_GO(stat == X_OK);

	stat = ReleaseAllAssignment(&p_info->new_assignment);
	XERR_OK_AB(stat);
    /*calling this function is required
    because already catalog property is set for the disk reservation*/
	stat = KeepReleasedDiskReserved(&p_info->new_assignment);
	XERR_OK_AB(stat);

	/* 5. Update flags used by RM */
	p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

	/* 6. Update the job's new assignment */
	stat = ExtractReleasingListFromAssignment(
		&p_info->new_assignment, &p_info->instruction.resources_to_release);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;

}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopRBInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info)
{
	XDEBUG_DEFINE_FUNC(BuildStopRBInstruction)
	XSTATUS							stat;

	/* Pointer matching to given job_handle */
	RCM_JOB							*p_job;

	XDEBUG_LOW_REPORT_2(0u, "Stopping RB job 0x%x Reason %d", job_handle, reason);

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	p_info->instruction.job = job_handle;

	/* 2. Update instruction sent to job's client (PSC) */

	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_END_RB;

	/* 3. Update instruction info */

    p_info->instruction.info.reason = reason;
	p_info->instruction.info.job[0] = job_handle;
	p_info->instruction.info.num_jobs = 1;

	/* 4. Update resources to release */

	/* Get resource assignment set */
	stat = JOB_GetCurrentAssignment(p_job,
		&(p_info->new_assignment) );
	XERR_AB(stat == X_OK);

	XDEBUG_HIGH_REPORT_1(0u, "Number of resources held by job %d",
        &p_info->instruction.resources_to_release.num_assignments);

	stat = ReleaseAllAssignment(&p_info->new_assignment);
	XERR_OK_AB(stat);

	if(reason == E_RCM_JOB_FAIL_REASON_DISK_STOP)
	{
		stat = KeepReleasedDiskSpace(&p_info->new_assignment);
		XERR_OK_AB(stat);
	}

	/* 5. Update flags used by RM */
	p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

	/* 6. Update the job's new assignment */
	stat = ExtractReleasingListFromAssignment(
		&p_info->new_assignment, &p_info->instruction.resources_to_release);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	PrintResourceSet(&p_info->instruction.resources_to_release);
#endif

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopLiveInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
					   _in_		   XBOOL						   force_snatch,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info)
{
	XDEBUG_DEFINE_FUNC(BuildStopLiveInstruction)
	XSTATUS							stat;

	/* Pointer matching to given job_handle */
	RCM_JOB							*p_job;
	RCM_JOB_PROPERTY_VALUE			prop_value;

	/* safe init*/
	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_NONE;
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	p_info->instruction.job = job_handle;

	/* 2. Update instruction sent to job's client (PSC) */
	/* If the live-job's priority <  then STOP_LIVE instruction is sent,
	otherwise END_LIVE instruction is sent.*/
    stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &prop_value);
	XERR_OK_AB(stat);

	if ( ((prop_value.value.ulongVal) & F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH) ||
		(force_snatch == XTRUE) )
	{
		p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_LIVE;
	}
	/* i.e. live viewing (not deferred.*/
	else
	{
		p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_END_LIVE;
	}

	XDEBUG_LOW_REPORT_3(0u, "Stopping Live job 0x%x Reason %d Instruction is 0x%x", job_handle, reason, p_info->instruction.instruction);
	/* 3. Update instruction info */

    p_info->instruction.info.reason = reason;
	p_info->instruction.info.job[0] = job_handle;
	p_info->instruction.info.num_jobs = 1;

	/* 4. Update resources to release */

	/* Get resource assignment set */
	stat = JOB_GetCurrentAssignment(p_job,
		&(p_info->new_assignment) );
	XERR_AB(stat == X_OK);

	stat = ReleaseAllAssignment(&p_info->new_assignment);
	XERR_OK_AB(stat);

	XDEBUG_HIGH_REPORT_1(0u, "Number of resources held by job %d",
		&p_info->instruction.resources_to_release.num_assignments);

	/* 5. Update flags used by RM */
	p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

	/* 6. Update the job's new assignment */
	stat = ExtractReleasingListFromAssignment(
		&p_info->new_assignment, &p_info->instruction.resources_to_release);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	PrintResourceSet(&p_info->instruction.resources_to_release);
#endif

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
/*===========================================================================*/

PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopStreamInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON             reason,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info)
{
    XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildStopContentStreamInstruction)
    XSTATUS                         stat;

    /* Pointer matching to given job_handle */
    RCM_JOB                         *p_job;

    /* safe init*/
    p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_NONE;
    stat = JOBS_GetJobByHandle(job_handle, &p_job);
    XERR_GO(stat == X_OK);

    /* Build instruction to send to PSC */

    /* 1. Update job that lost in conflict */
    p_info->instruction.job = job_handle;

    p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_CONTENT_STREAM;

    XDEBUG_LOW_REPORT_3(0u, "Stopping Live job 0x%x Reason %d Instruction is 0x%x", job_handle, reason, p_info->instruction.instruction);
    /* 3. Update instruction info */

    p_info->instruction.info.reason = reason;
    p_info->instruction.info.job[0] = job_handle;
    p_info->instruction.info.num_jobs = 1;

    /* 4. Update resources to release */

    /* Get resource assignment set */
    stat = JOB_GetCurrentAssignment(p_job,
        &(p_info->new_assignment) );
    XERR_AB(stat == X_OK);

    stat = ReleaseAllAssignment(&p_info->new_assignment);
    XERR_OK_AB(stat);

    XDEBUG_HIGH_REPORT_1(0u, "Number of resources held by job %d",
        &p_info->instruction.resources_to_release.num_assignments);

    /* 5. Update flags used by RM */
    p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

    /* 6. Update the job's new assignment */
    stat = ExtractReleasingListFromAssignment(
        &p_info->new_assignment, &p_info->instruction.resources_to_release);
    XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    PrintResourceSet(&p_info->instruction.resources_to_release);
#endif

    XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
    return stat;
}
#endif

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
/*===========================================================================*/

PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopContentStreamInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info)
{
	XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildStopContentStreamInstruction)
	XSTATUS							stat;

	/* Pointer matching to given job_handle */
	RCM_JOB							*p_job;

	/* safe init*/
	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_NONE;
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	p_info->instruction.job = job_handle;

	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_CONTENT_STREAM;

	XDEBUG_LOW_REPORT_3(0u, "Stopping Live job 0x%x Reason %d Instruction is 0x%x", job_handle, reason, p_info->instruction.instruction);
	/* 3. Update instruction info */

    p_info->instruction.info.reason = reason;
	p_info->instruction.info.job[0] = job_handle;
	p_info->instruction.info.num_jobs = 1;

	/* 4. Update resources to release */

	/* Get resource assignment set */
	stat = JOB_GetCurrentAssignment(p_job,
		&(p_info->new_assignment) );
	XERR_AB(stat == X_OK);

	stat = ReleaseAllAssignment(&p_info->new_assignment);
	XERR_OK_AB(stat);

	XDEBUG_HIGH_REPORT_1(0u, "Number of resources held by job %d",
		&p_info->instruction.resources_to_release.num_assignments);

	/* 5. Update flags used by RM */
	p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

	/* 6. Update the job's new assignment */
	stat = ExtractReleasingListFromAssignment(
		&p_info->new_assignment, &p_info->instruction.resources_to_release);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	PrintResourceSet(&p_info->instruction.resources_to_release);
#endif

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}
#endif
/*===========================================================================*/

PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildChannelChangeInstruction(
                       _in_        XRCM_JOB_HANDLE                 job_handle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *p_info)
{
	XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildChannelChangeInstruction)
	XSTATUS							stat;

	/* Pointer matching to given job_handle */
	RCM_JOB							*p_job;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	p_info->instruction.job = job_handle;

	/* 2. Update instruction sent to job's client (PSC) */

	p_info->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_REPLACE_LIVE;

	/* 3. Update instruction info */

    p_info->instruction.info.reason = reason;
	p_info->instruction.info.job[0] = job_handle;
	p_info->instruction.info.num_jobs = 1;

	/* 4. Update resources to release */

	/* Get resource assignment set */
	stat = JOB_GetCurrentAssignment(p_job,
		&(p_info->new_assignment) );
	XERR_AB(stat == X_OK);

	stat = ReleaseAllAssignment(&p_info->new_assignment);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_3(0u, "Stopping Live job 0x%x Reason %d Instruction is 0x%x ", job_handle, reason, p_info->instruction.instruction);

	XDEBUG_HIGH_REPORT_1(0u, "Number of resources held by job %d",
        &p_info->instruction.resources_to_release.num_assignments);

	/* 5. Update flags used by RM */
	p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

	/* 6. Update the job's new assignment */
	stat = ExtractReleasingListFromAssignment(
		&p_info->new_assignment, &p_info->instruction.resources_to_release);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	PrintResourceSet(&p_info->instruction.resources_to_release);
#endif

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildWinInstruction(
		_in_		XRCM_JOB_HANDLE					    winner,
		_in_		XBOOL							    is_in_assign,
		_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_new_assignment,
		_in_		JR_CONFIG_REQUIREMENT_ID		    new_configuration_id,
		_out_		RM_COMMIT_RESOLUTION_JOB_INFO	    *p_info)
{
	XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildWinInstruction)

	/* Update the job handle in the instruction */
	p_info->instruction.job = winner;

	/* Update flags */
	p_info->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_CONFLICT_WINNER;
	if (is_in_assign == XTRUE)
	{
		p_info->commit_options |= F_RM_COMMIT_RESOLUTION_FLAGS_ASSIGN_CONTEXT;
	}

	/* Update new assignment */
	p_info->new_assignment = *p_new_assignment;

	/* Update new config id */
	p_info->specific.winning_job_active_config_id = new_configuration_id;

	XDEBUG_ASSERT( (p_new_assignment->num_assignments > 0) );

	XDEBUG_LOW_REPORT_3(0u, "Built winning instruction for job 0x%x is_in_assign %d new config id %d",
		winner, is_in_assign, new_configuration_id);

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RESOLVE_INSTRUCT_BuildStopDAInstruction(
                       _in_        XRCM_JOB_HANDLE                 jobHandle,
                       _in_        RCM_JOB_FAIL_REASON			   reason,
                       _out_       RM_COMMIT_RESOLUTION_JOB_INFO   *pInfo)
{
	XDEBUG_DEFINE_FUNC(RESOLVE_INSTRUCT_BuildStopDAInstruction)
	XSTATUS							stat;

	/* Pointer matching to given job_handle */
	RCM_JOB							*pJob;

	/* safe init*/
	pInfo->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_NONE;
	stat = JOBS_GetJobByHandle(jobHandle, &pJob);
	XERR_GO(stat == X_OK);

	/* Build instruction to send to PSC */

	/* 1. Update job that lost in conflict */
	pInfo->instruction.job = jobHandle;

	/* 2. Update instruction sent to job's client (PSC) */
	pInfo->instruction.instruction = F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_DA;

	XDEBUG_LOW_REPORT_3(0u, "Stopping Data Acquisition job 0x%x Reason %d Instruction is 0x%x", jobHandle, reason, pInfo->instruction.instruction);
	/* 3. Update instruction info */

    pInfo->instruction.info.reason = reason;
	pInfo->instruction.info.job[0] = jobHandle;
	pInfo->instruction.info.num_jobs = 1;

	/* 4. Update resources to release */

	/* Get resource assignment set */
	stat = JOB_GetCurrentAssignment(pJob,
		&(pInfo->new_assignment) );
	XERR_AB(stat == X_OK);

	stat = ReleaseAllAssignment(&pInfo->new_assignment);
	XERR_OK_AB(stat);

	XDEBUG_HIGH_REPORT_1(0u, "Number of resources held by job %d",
		&pInfo->instruction.resources_to_release.num_assignments);

	/* 5. Update flags used by RM */
	pInfo->commit_options = F_RM_COMMIT_RESOLUTION_FLAGS_NONE;

	/* 6. Update the job's new assignment */
	stat = ExtractReleasingListFromAssignment(
		&pInfo->new_assignment, &pInfo->instruction.resources_to_release);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	PrintResourceSet(&pInfo->instruction.resources_to_release);
#endif

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC void PrintResourceSet(
		_in_		RCM_RESOURCE_USES_ASSIGNMENT_SET   *p_resource_set)
{
    XDEBUG_DEFINE_FUNC(PrintResourceSet)

	XDEBUG_LOW_REPORT_0(0u, "printing resources set");
	RESOURCES_SET_Print(p_resource_set);

	return;
}
#endif

PRVFUNC XSTATUS ReleaseAllAssignment(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment)
{
	XDEBUG_DEFINE_FUNC(ReleaseAllAssignment)

	XSTATUS							stat = X_OK;
	XSTATUS							res_itr_stat = X_ERROR;
	XSTATUS							use_itr_stat = X_ERROR;

	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
    RESOURCES_ITERATOR				res_itr;
	USES_ITERATOR					use_itr;

	res_itr_stat = RESOURCES_SET_GetResourcesIterator(p_assignment, &res_itr);
	XERR_OK_AB(res_itr_stat);

	while ( (p_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{
		use_itr_stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
		XERR_OK_AB(use_itr_stat);

		while ( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			if(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
			{
				/* removing all uses in pending mode, including disk
				space */
				stat = RESOURCE_RemoveUse(p_resource, p_use);
				XERR_OK_AB(stat);

				/* use was removed so p_use already points to the new one
				so no need to increment it */
			}
			else
			{
				if(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
				{
					/* Setting releasing for uses in assigned mode.*/
					p_use->state = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;
				}

				/* move to next use */
				++p_use;
			}
		}

		/* Iterator must be closed after iteration over all uses */
		if( use_itr_stat == X_OK )
		{
			USES_ITERATOR_Close(use_itr);
		}

		if(p_resource->use_assignments == 0)
		{
			/* if no uses remained for resource remove it as well */
			stat = RESOURCES_SET_RemoveResource(p_assignment, p_resource);
			XERR_OK_AB(stat);
		}
		else
		{
			++p_resource;
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_assignment->num_assignments = 0;
	}

	if( res_itr_stat == X_OK )
	{
		RESOURCES_ITERATOR_Close(res_itr);
	}

	return stat;
}

PRVFUNC XSTATUS KeepReleasedDiskSpace(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment)
{
	XDEBUG_DEFINE_FUNC(KeepReleasedDiskSpace)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	RCM_RESOURCE_IDENTIFIER			res_id;

	res_id.host_id = RCM_HOST_ID_ILLEGAL;
	res_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	res_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;

	stat = RESOURCES_SET_FindResource(p_assignment, &res_id, &p_resource);
	XERR_OK_AB(stat);

	if(p_resource)
	{
		stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_DISK_SPACE, &p_use);
		XERR_OK_AB(stat);

		if(p_use)
		{
			p_use->state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PRVFUNC XSTATUS KeepReleasedDiskReserved(
	_in_out_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_assignment)
{
	XDEBUG_DEFINE_FUNC(KeepReleasedDiskReserved)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	RCM_RESOURCE_IDENTIFIER			res_id;

	res_id.host_id = RCM_HOST_ID_ILLEGAL;
	res_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	res_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;

	stat = RESOURCES_SET_FindResource(p_assignment, &res_id, &p_resource);
	XERR_OK_AB(stat);

	if(p_resource)
	{
		stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_DISK_RESERVATION, &p_use);
		XERR_OK_AB(stat);

		if(p_use)
		{
			p_use->state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}
#endif

PRVFUNC XSTATUS ExtractReleasingListFromAssignment(
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET  *p_assignment,
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET  *p_releasing)
{
	XDEBUG_DEFINE_FUNC(KeepReleasedDiskSpace)

	XSTATUS							stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_src_resource;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_dst_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	int								res_idx;
	int								use_idx;

	/* return value init */
	p_releasing->num_assignments = 0;

	for(res_idx = 0 ; res_idx < p_assignment->num_assignments ; ++res_idx)
	{
		p_src_resource = &p_assignment->resource_assignments[res_idx];
		p_dst_resource = XNULL;

		for(use_idx = 0 ; use_idx < p_src_resource->num_uses ; ++use_idx)
		{
			p_use = &p_src_resource->use_assignments[use_idx];

			if(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_RELEASING)
			{
				if(!p_dst_resource)
				{
					stat = RESOURCES_SET_AddResource(p_releasing,
						&p_src_resource->resource_identifier, &p_dst_resource);
					XERR_OK_AB(stat);
				}

				XDEBUG_ASSERT(p_dst_resource);
				stat = RESOURCE_AddUse(p_dst_resource, p_use, XNULL);
				XERR_OK_AB(stat);
			}
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_releasing->num_assignments = 0;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XBOOL	HasSpecificResource(
					_in_	RCM_JOB				*p_job,
					_in_	RCM_RESOURCE_TYPE	resource_type,
					_in_	RCM_USE_TYPE		use_type)
/*!<
  \Description: Returns XTRUE if the given job has fixed disk in assigned state.
  XFALSE otherwise.
  \Parameters:
      \- p_job : The given job.
	  \- resource_type : The type of the resource.
	  \- use_type : The use type of the resource.
  \Returns: X_OK when no problem occurs, otherwise X_ERROR;
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HasSpecificResource)

	XSTATUS							stat = X_OK;
	JOB_ASSOCIATION_WITH_RESOURCE	res_association;
	XBOOL							result = XFALSE;

	/* Set data to check if the job still holds a fixed disk. */
	res_association.resource_type = resource_type;
	res_association.use_type = use_type;
	res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	res_association.num_states = 1;

	stat = JOB_IsAssociatedWithResource(
		p_job, &res_association, &result, XNULL, XNULL);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		result = XFALSE;
	}

	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	HasTuner(
					_in_	RCM_JOB				*p_job,
					_out_	XBOOL				*p_has_tuner)
/*!<
  \Description: Checks if the job has tuner in ASSIGNED or PENDING STATE
  \Parameters:
      \- p_job : The given job.
	  \- p_has_tuner : True if the job logically holds tuner.
  \Returns: X_OK when no problem occurs, otherwise X_ERROR;
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HasTuner)

	XSTATUS								stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_USE_ASSIGNMENT					*p_use;

	/* Safe init */
	*p_has_tuner = XFALSE;

	stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
	XERR_OK_AB(stat);

	resource_id.host_id = RCM_SINGLE_HOST;
	resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_TUNER;

	stat = RESOURCES_SET_FindResource(&assignment_set, &resource_id, &p_resource);
	XERR_OK_AB(stat);

	if ( p_resource )
	{
		stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_TUNER_TRIVIAL, &p_use );
		XERR_OK_AB(stat);

		if ( p_use )
		{
			if ( (p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) ||
				(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_PENDING) )
			{
				*p_has_tuner = XTRUE;
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*/

PRVFUNC	XSTATUS	IsSecondJobInB2B(
					_in_	XRCM_JOB_HANDLE		job,
					_out_	XBOOL				*p_is_second)
/*!<
  \Description: Checks if the job is the second event in B2B on the same service.
  \Parameters:
      \- p_job : The given job.
	  \- p_is_second : True if the job is the second event in B2B on the
	  same service scenario.
  \Returns: X_OK when no problem occurs, otherwise X_ERROR;
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsSecondJobInB2B)

	XSTATUS					stat = X_OK;
	XSTATUS					enable_stat = X_ERROR;
	XBOOL					is_same = XFALSE;
	RCM_JOB					*p_job;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XULONG					job_start_time = 0;
	XULONG					other_start_time = 0;
	OBC						obc = XNULL;
	OBC_READ_ITERATOR		itr = XNULL;
	VIEW_REFERENCE			*p_view_ref = XNULL;
	XRCM_JOB_HANDLE			other_job;
	int						num_returned = 0;
	XBOOL					is_dirty = XFALSE;

	/* data for the view on all tuner (logical) holders */
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;


	/* view data setting */
	tuner_trivial.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
	tuner_trivial.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
	tuner_trivial.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	tuner_trivial.num_uses = 1;
	tuner_trivial.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;

	/* Safe init */
	*p_is_second = XFALSE;

	/* Get references */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

    stat = VIEWS_MANAGER_GetViewReference(E_RESOURCE_USE_HOLDERS_VIEW_ID, &p_view_ref);
	XERR_OK_AB(stat);

    enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &tuner_trivial);
	XERR_OK_AB(enable_stat);

	stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	XERR_OK_AB(stat);
	do
	{
		stat = OBC_Iterator_GetNext(itr, 1, &other_job, &num_returned, &is_dirty);
	    XERR_OK_AB(stat);

		if( (num_returned > 0) && (other_job != job) )
	    {
			stat = JOBS_IsSameService(job, other_job, &is_same);
			XERR_OK_AB(stat);

			if ( is_same == XTRUE )
			{
				stat = JOBS_GetJobByHandle(job, &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_value);
				XERR_OK_AB(stat);
				job_start_time = prop_value.value.ulongVal;

				stat = JOBS_GetJobByHandle(other_job, &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_value);
				XERR_OK_AB(stat);
				other_start_time = prop_value.value.ulongVal;

				XDEBUG_LOW_REPORT_4(0u, "cancelled job 0x%x start time %d other job 0x%x   start time %d",
					job, job_start_time, other_job,  other_start_time);

				if (job_start_time > other_start_time)
				{
					*p_is_second = XTRUE;

					XDEBUG_LOW_REPORT_1(0u, "job 0x%x job, is the second in B2B with live conflict scenario.", job);
				}
			}
			else
			{
				XDEBUG_WARNING_2(0u, "job 0x%x and other job 0x%x are not on same service",job, other_job);
			}
		}
		else
		{
			XDEBUG_LOW_REPORT_0(0u, "No active recordings");
		}
	}while ( (num_returned > 0) && (is_dirty == XFALSE) );

	XDEBUG_EXIT_POINT;

	if (itr != XNULL)
	{
        OBC_View_ReleaseIterator(itr);
	}

	if(enable_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}

    if (p_view_ref != XNULL)
	{
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

