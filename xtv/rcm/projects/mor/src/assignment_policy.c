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
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "disk_resource_instance.h"
#include "disk_resource_factory.h"
#include "disk_imm_conf.h"
#include "conflict_policy.h"
#include "resource_uses.h"
#include "tuner_resource_instance.h"
#include "rcm_if.h"
#include "rcm_proj_funcs.h"
#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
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

#ifdef XTVSER_CLIENT_MAX_LINEAR_SR
#define CLIENT_MAX_LINEAR_SR  XTVSER_CLIENT_MAX_LINEAR_SR
#else
#define CLIENT_MAX_LINEAR_SR  (2)
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/
#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
XRCM_JOB_HANDLE gs_job_hndl_list[MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT];
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS AP_INTL_IsMaxSrRestrictionWithoutLive(_in_ XRCM_JOB_HANDLE new_job_handle,
                                                      _out_ XBOOL *p_is_violated,
                                                      _out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info);

#ifdef XTVSER_FEATURE_CSER_ENABLE
PRVFUNC XSTATUS AP_INTL_Get_Reserved_Job_Type(XRCM_JOB_HANDLE job_handle, RCM_RESERVED_JOB_TYPE * p_reserved_job_type);
PRVFUNC int AP_INTL_QSORT_Comparator(_in_ const void*	p_lhs_elem, _in_ const void*	p_rhs_elem);
#endif

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
PRVFUNC int AP_INTL_CompareJobs(_in_ const void* p_lhs_elem, _in_ const void* p_rhs_elem);
PRVFUNC XSTATUS AP_INTL_getJobType(XRCM_JOB_HANDLE job_handle, RCM_RESERVED_JOB_TYPE * p_reserved_job_type);
PRVFUNC XSTATUS AP_INTL_IsOperatorInitiatedRemoteBookingJob(RCM_JOB *p_job, XBOOL* p_is_oirb_job);
PRVFUNC XSTATUS AP_INTL_IsMaxOperatorInitiatedRemoteBookingRestriction (_in_  XRCM_JOB_HANDLE                 new_job_handle,
                                                                         _out_ XBOOL                           *p_is_violated,
                                                                         _out_ PRE_ASSIGN_RULE_VIOLATION       *p_conf_info);

#endif

PRVFUNC XSTATUS IsChannelChangeClash (
				_in_		XRCM_JOB_HANDLE						new_job,
				_out_		XBOOL								*is_violated,
				_out_		PRE_ASSIGN_RULE_VIOLATION			*p_conf_info);

PRVFUNC XSTATUS SecondRecordingRestriction (
	_in_    XRCM_JOB_HANDLE				new_job,
	_out_   XBOOL						*is_violated,
	_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

PRVFUNC XSTATUS IsMaxSRRestriction (
				_in_	XRCM_JOB_HANDLE					new_job_handle,
				_out_	XBOOL							*is_violated,
				_out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info);

PRVFUNC	XSTATUS	IsLiveViewingExists(
				_out_		XBOOL					*p_is_exits);

PRVFUNC XSTATUS FindOtherLiveWithTuner(
				_in_		XRCM_JOB_HANDLE			live_job,
				_out_		XRCM_JOB_HANDLE			*p_other);

PRVFUNC XSTATUS CheckSecondRecordingRestriction(
	_in_		XRCM_JOB_HANDLE	job_handle,
	_in_out_	XRCM_JOB_HANDLE	sharing_groups[],
	_out_		XBOOL			*p_is_second_recording);

PRVFUNC XSTATUS IsAnyPvodLogicallyHoldingTuner(
	_out_		XBOOL			*p_isTunerAssignedToPvod);

PRVFUNC XSTATUS TunerForPushFilterInstances(
	_in_		XRCM_JOB_HANDLE					job_handle,
	_in_out_    RM_RESOURCE_ASSIGNMENT_SET     *p_possible_assignment);

PRVFUNC XBOOL AssignedJobsFilter(
	_in_    OBC_OBJECT              obj,
	_in_	void					*p_data,
	_in_    void                    *p_resources);

#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING

PRVFUNC XSTATUS AP_INTL_IsSecondRecWithoutRB (_in_ XRCM_JOB_HANDLE new_job_handle,
                                    _out_  XBOOL           *is_violated,
                                    _out_  PRE_ASSIGN_RULE_VIOLATION *p_conf_info);
#endif /*XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING*/

PRVFUNC XSTATUS AP_INTL_CheckSecondRecRestrictionByJob(
	_in_		XRCM_JOB_HANDLE	job_handle,
	_in_out_	XRCM_JOB_HANDLE	sharing_groups[],
	_out_		XRCM_JOB_HANDLE	*second_rec_job_hndl,
	_out_		XBOOL			*p_is_second_recording);

#if defined(FEATURE_CONTEXT_SUPPORT) || (defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES))
PRVFUNC XSTATUS AP_INTL_GetCurrentLiveAndRecordingJobs(_in_ XRCM_JOB_HANDLE        new_job_handle,
                                                       _in_ XBOOL                  include_rb_in_rec,
                                                       _out_ MONITORED_JOB_SET*    p_live_job_set,
                                                       _out_ XRCM_JOB_HANDLE*      p_rec_job_list,
                                                       _out_ int*                  p_no_of_rec_jobs);
#endif /* defined(FEATURE_CONTEXT_SUPPORT) || (defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES)) */

#ifdef FEATURE_CONTEXT_SUPPORT
PRVFUNC XSTATUS AP_INTL_IsExistingLiveSharedWithRecording(_in_ XRCM_JOB_HANDLE        new_job_handle,
                                                          _in_ MONITORED_JOB_SET*     p_live_job_set,
                                                          _in_ XRCM_JOB_HANDLE*       p_rec_job_list,
                                                          _in_ int                    no_of_rec_jobs,
                                                          _out_ XBOOL*                p_is_shared);
PRVFUNC XSTATUS AP_INTL_IsChannelChange(_in_ XRCM_JOB_HANDLE        new_job_handle,
                                        _in_ MONITORED_JOB_SET*     p_live_job_set,
                                        _out_ XBOOL*                p_is_channel_change);
PRVFUNC XSTATUS AP_INTL_CalculateTunerUsedForRec(_in_ XRCM_JOB_HANDLE*       p_rec_job_list,
                                                 _in_ int                    no_of_rec_jobs,
                                                 _in_ MONITORED_JOB_SET*     p_live_job_set,
                                                 _out_ XLONG*                p_no_of_tuners_used_in_fe);

PRVFUNC XSTATUS AP_INTL_CalculateTunerUsedForLive(_in_ MONITORED_JOB_SET*     p_live_job_set,
                                                  _out_ XLONG*                p_no_of_tuners_used_in_fe);

PRVFUNC XSTATUS AP_INTL_IsMaxSRRestrictionForContext(_in_ XRCM_JOB_HANDLE                new_job_handle,
                                           _out_ XBOOL*                        is_violated,
                                           _out_ PRE_ASSIGN_RULE_VIOLATION*    p_conf_info);
#else
PRVFUNC XSTATUS IsMaxSRRestriction (
				_in_	XRCM_JOB_HANDLE					new_job_handle,
				_out_	XBOOL							*is_violated,
				_out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info);
#endif

#if defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES)
PRVFUNC XSTATUS AP_INTL_GetReleasingRecordJobs(_in_ XRCM_JOB_HANDLE     new_job_handle,
                                               _out_ XRCM_JOB_HANDLE*   p_rec_job_list,
                                               _out_ int*               p_no_of_rec_jobs);
PRVFUNC XSTATUS AP_INTL_CalculateNumRecServices(_in_ XRCM_JOB_HANDLE    new_job_handle,
                                                _in_ XRCM_JOB_HANDLE*   p_rec_job_list,
                                                _in_ int                no_of_rec_jobs,
                                                _out_ XLONG*            p_no_of_rec_services);
PRVFUNC XSTATUS AP_INTL_PreAssignHook_IsMaxRecServicesLimit(
                        _in_    XRCM_JOB_HANDLE                 new_job_handle,
                        _out_   XBOOL                          *p_is_violated,
                        _out_   PRE_ASSIGN_RULE_VIOLATION      *p_conf_info);
PRVFUNC XSTATUS AP_INTL_PostAssignHook_IsMaxRecServicesLimit(
                        _in_    XRCM_JOB_HANDLE                 new_job_handle,
                        _in_    RM_CONFIGURATION_ASSIGNMENT    *p_assignment,
                        _out_   XBOOL                          *p_is_violated);
#endif

#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
PRVFUNC XSTATUS AP_INTL_IsMaxPVODRestriction(_in_  XRCM_JOB_HANDLE               new_job_handle,
				_out_	XBOOL							*is_violated,
				_out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info);
#endif /*FEATURE_DEDICATED_TUNER_FOR_XPUSH*/


#ifdef XTVSER_FEATURE_TBR_WITH_LIVE

PRVFUNC  XSTATUS	IsRecRBJobViolated(
						  _in_		XRCM_JOB_HANDLE		new_job_handle,
						  _out_		XBOOL				*p_is_violated);
/*!<
  \Description: Checks if there is an active recording/RB on same service as new_job.
  The assumption is that the given job is a recording job.

  \Parameters:
	  \- job : Handle to RCM job.
         \- p_is_violated : True when there is a violation of the constraint
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/

PRVFUNC	 XSTATUS	IsLPViolated(_in_ XRCM_JOB_HANDLE	new_job_handle, _out_ XBOOL *p_is_violated);
/*!<
  \Description: Checks if there is a Live Pause  in the system.
  If so , then check the new job and live pause job are in same service. if yes mark for violation.

  \Parameters:
      \- new_job_handle : job handle of the new job to be checked for violation
      \- p_is_violated :  to be set to true if in case the constraint is violated
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/

PRVFUNC	 XSTATUS	IsTBRExists(_out_  XRCM_JOB_HANDLE  *p_tbr_job_handle);
/*!<
  \Description: Checks if there is an tbr job  in the system and rreturns the TBR job handle..

  \Parameters:
      \- p_tbr_job_handle : RCM job handle of the tbr job that exists
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS	GetLiveViewingHandles( _out_ XRCM_JOB_HANDLE *p_live_job_handle, _out_  XUSHORT *p_count) ;
/*!<
  \Description: Gets the job handles of viewing live  in the system. A viewing
  live is live job that its priority is E_JOB_PRIORITY_EPG_SCREENS and its IS_TERM property
  is XFALSE.

  \Parameters:
      \- p_live_job_handle : Handle of the rcm live job
      \- count : count of the live viewing that exists in the system
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/

PRVFUNC	 XSTATUS	IsRBExists(_out_  XRCM_JOB_HANDLE  *p_rb_job_handle);
/*!<
  \Description: Checks if there is an rb job  in the system and rreturns the RB job handle.

  \Parameters:
      \- p_rb_job_handle : RCM job handle of the rb job that exists
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/

#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */

#ifdef XTVSER_FEATURE_CSER_ENABLE

PRVFUNC XSTATUS AP_INTL_IsCSERJob(RCM_JOB *p_job, XBOOL* p_is_cser_booking);
PRVFUNC XSTATUS AP_INTL_IsSecondCSERRecording(
												_in_	XRCM_JOB_HANDLE				new_job,
												_out_	XBOOL								*is_violated,
												_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info);

#endif /*XTVSER_FEATURE_CSER_ENABLE*/

#ifdef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
PRVFUNC XSTATUS AP_INTL_IsB2BRecTunerRestrictionRBExcluded (
												_in_		XRCM_JOB_HANDLE new_job,
                                             	_out_    	XBOOL *is_violated,
											 	_out_    	PRE_ASSIGN_RULE_VIOLATION *p_conf_info);
#endif

#ifdef XTVSER_FEATURE_FCZ
PRVFUNC XSTATUS AP_INTL_IsMaxLiveRestriction (
												_in_		XRCM_JOB_HANDLE new_job,
                                             	_out_    	XBOOL *is_violated,
											 	_out_    	PRE_ASSIGN_RULE_VIOLATION *p_conf_info);
#endif

PRVFUNC XSTATUS AP_INTL_IsMaxSRRestriction(_in_ XRCM_JOB_HANDLE                new_job_handle,
                                           _out_ XBOOL*                        is_violated,
                                           _out_ PRE_ASSIGN_RULE_VIOLATION*    p_conf_info);

PRVFUNC XSTATUS AP_INTL_IsMaxSRRestriction(_in_ XRCM_JOB_HANDLE                new_job_handle,
                                           _out_ XBOOL*                        is_violated,
                                           _out_ PRE_ASSIGN_RULE_VIOLATION*    p_conf_info)
{
    XSTATUS stat                     = X_OK;
    XBOOL is_tuner_reserved_for_live = XFALSE;

    stat = RCM_PROJ_IsTunerReservedForLive(&is_tuner_reserved_for_live);

    if(stat != X_OK)
    {
        stat = X_OK;
        is_tuner_reserved_for_live = XFALSE;
    }

    if(is_tuner_reserved_for_live)
    {
        return AP_INTL_IsMaxSrRestrictionWithoutLive(new_job_handle, is_violated, p_conf_info);
    }
#ifdef FEATURE_CONTEXT_SUPPORT
    return AP_INTL_IsMaxSRRestrictionForContext(new_job_handle, is_violated, p_conf_info);
#else
    return IsMaxSRRestriction(new_job_handle, is_violated, p_conf_info);
#endif
}

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* The definition is after the functions prototypes because the array of
function must know the function's names.*/

/* Holds pointer to functions that implement the pre assign hooks. */
static	AP_PRE_ASSIGN_HOOK AP_PreAssignHooks[] =
{
    AP_INTL_IsMaxSRRestriction,

#if defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES)
    AP_INTL_PreAssignHook_IsMaxRecServicesLimit,
#endif

#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
	AP_INTL_IsMaxPVODRestriction,
#endif

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
    AP_INTL_IsMaxOperatorInitiatedRemoteBookingRestriction,
#endif

#ifdef XTVSER_FEATURE_TBR_WITH_LIVE
	IsTBRSharingLiveRestriction,
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */

	SecondRecordingRestriction,
	IsChannelChangeClash

#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING
	,AP_INTL_IsSecondRecWithoutRB
#endif /*XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING*/

#ifdef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
	, AP_INTL_IsB2BRecTunerRestrictionRBExcluded
#endif

#ifdef XTVSER_FEATURE_FCZ
	,AP_INTL_IsMaxLiveRestriction
#endif

};

#if defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES)
/* Holds pointer to functions that implement the post assign hooks. */
static AP_POST_ASSIGN_HOOK AP_PostAssignHooks[] =
{
    AP_INTL_PostAssignHook_IsMaxRecServicesLimit,
};
#endif /* defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES) */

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

PRVFUNC XSTATUS AP_INTL_GetTunerPriorityByRecordState(XRCM_JOB_HANDLE req_job_hndl, RCM_RESOURCE_IDENTIFIER* p_resource_identifier, int* p_priority)
{
	XDEBUG_DEFINE_FUNC(AP_FilterAndSortInstances)

	XSTATUS						stat = X_OK;
	int							j;
    RCM_JOB                         *p_requesting_job;
    XRCM_JOB_HANDLE                 logic_holding_jobs[MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE];
    int                             num_logic_holding = 0;
    int                             ids_num = 2;
    void                            *views_data[2];
    RCM_VIEW_ID                     views_ids[] = { E_RCM_DEFAULT_VIEW_ID, E_RCM_VIEW_LOGICALLY_HOLDING_RESOURCE_ID };
    int                             tail_size;
    RCM_ASSOCIATE_WITH_RESOURCE_DATA    data;
    RCM_JOB*                p_job;
    RCM_JOB_TYPE            req_job_type;

    *p_priority = 0;
    
    data.resource_id = *p_resource_identifier;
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
        ids_num                                 /* chain size */,
        views_ids                               /* ids list */,
        views_data                              /* views' data */,
        XFALSE                                  /* tail size only */,
        MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE /* handles list size */,
        logic_holding_jobs                      /* handles list */,
        &num_logic_holding                      /* actual returned number */,
        &tail_size                              /* tail view size */);
    XERR_OK_AB(stat);
    
    /* ensuring tail wasn't larger than allocated buffer */
    XERR_AB(tail_size <= MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE);
    
    XDEBUG_LOW_REPORT_2(0u,"AP_INTL_GetTunerPriorityByRecordState=> Tuner instance %d Number of logically holding jobs %d\n", p_resource_identifier->instance_id, num_logic_holding);
    
    XDEBUG_ASSERT(num_logic_holding <= MAX_JOBS_LOGICALLY_HOLDING_SPECIFIC_RESOURCE);
    
    for(j = 0; j < num_logic_holding; j++)
    {
        stat = JOBS_GetJobByHandle(logic_holding_jobs[j], &p_job);
        XERR_OK_AB(stat);
        
        stat = JOB_GetType(p_job, &req_job_type);
        XERR_OK_AB(stat);
        
        if(req_job_type == E_RCM_JOB_TYPE_RECORDING)
        {
            XBOOL is_same_service;
            stat = JOBS_IsSameService( req_job_hndl, logic_holding_jobs[j], &is_same_service );

            if(is_same_service == XTRUE)
            {
                RCM_JOB_PROPERTY_VALUE  rec_prop_val;
                XUCHAR current_job_rec_state = E_RECORD_STATE_UNDEF;
                
                stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
                XERR_OK_AB(stat);
                
                current_job_rec_state = rec_prop_val.value.ucharVal;

                switch(current_job_rec_state)
                {
                    case E_RECORD_STATE_SGT:
                        *p_priority = 0;
                        break;
                    case E_RECORD_STATE_EGT:
                        *p_priority = 1;
                        break;
                    case E_RECORD_STATE_BODY:
                        *p_priority = 2;
                        break;
                    default:
                        *p_priority = 0;
                        break;
                }
            }
            
            XDEBUG_LOW_REPORT_2(0u,"AP_INTL_GetTunerPriorityByRecordState=> InstanceId[%d], Priority[%d]\n", p_resource_identifier->instance_id, *p_priority);
            break;
        }
    }
	XDEBUG_EXIT_POINT;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS AP_FilterAndSortInstances(
		_in_		XRCM_JOB_HANDLE					req_job_handle,
		_in_		RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_request,
        _in_out_    RM_RESOURCE_ASSIGNMENT_SET		*p_possible_assignment)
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

		/* if E_PLG_CONFIG_FLAG_3RD_TUNER_FOR_PUSH is on, and the resource-type is tuner, and there is at least one tuner
		available - filter the tuner-instances again, now according to 3RD_TUNER_FOR_PUSH requirements
		(according to these requirements, one tuner out of three should always be available for push-recordings). */
		if ((p_current_resource[0].resource.resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER) &&
			(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_3RD_TUNER_FOR_PUSH)) && (filtered_indedx>0))
		{
			/* Note that after the next filtering - the number of possible instances can be 0 or 1 */
			stat = TunerForPushFilterInstances(req_job_handle, p_possible_assignment);
			XERR_AB(stat==X_OK);
		}
		else {
			/*update num of resources in the filtered assignment*/
			p_possible_assignment->num_resources = filtered_indedx;
		}

        {
            int j;
            RCM_JOB*                p_job;
            RCM_JOB_TYPE            req_job_type;
            int                     tuner_priority[MAX_TUNERS] = {0};
            
            stat = JOBS_GetJobByHandle(req_job_handle, &p_job);
            XERR_OK_AB(stat);
            
            stat = JOB_GetType(p_job, &req_job_type);
            XERR_OK_AB(stat);
            
            if(req_job_type == E_RCM_JOB_TYPE_LIVE || req_job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
            {
                /*SGT = 0,
                  EGT = 1,
                  BODY = 2
                  */
                int priority = 0;
                XDEBUG_LOW_REPORT_2(0u,"AP_FilterAndSortInstances=> Req Job Type [%d], Filtered Instances Count[%d]\n", req_job_type, filtered_indedx);

                if(filtered_indedx > 1)
                {
                    for(i = 0; i < filtered_indedx; i++)
                    {
                        AP_INTL_GetTunerPriorityByRecordState (req_job_handle, &p_current_resource[i].resource.resource_identifier, &tuner_priority[i]);
                        XDEBUG_LOW_REPORT_2(0u,"AP_FilterAndSortInstances=> Instance[%d], Priority[%d]\n", p_current_resource[i].resource.resource_identifier.instance_id, tuner_priority[i]);

                        if(priority < tuner_priority[i])
                        {
                            priority = tuner_priority[i]; 
                        }
                    }

                    for(i = 0; i < filtered_indedx; i++)
                    {
                        XDEBUG_LOW_REPORT_3(0u,"AP_FilterAndSortInstances=> Priority[%d] TunerPriority[%d] => %d\n", priority, i, tuner_priority[i]);
                    }
                    
                    for(i = 0; i < filtered_indedx; i++)
                    {
                        if(priority == tuner_priority[i])
                        {
                            XDEBUG_LOW_REPORT_2(0u,"AP_FilterAndSortInstances=> Selected Instance[%d], Priority[%d]\n", p_current_resource[i].resource.resource_identifier.instance_id, priority);
                            
                            p_current_resource[0] = p_current_resource[i];
                            p_possible_assignment->num_resources = 1;

                            break;
                        }
                    }
                }
            }
        }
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

#if defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES)
    *p_hooks = AP_PostAssignHooks;
    *num_of_hooks = sizeof(AP_PostAssignHooks) / sizeof(AP_PostAssignHooks[0]);
    XDEBUG_ASSERT(*num_of_hooks <= MAX_POST_ASSIGN_HOOKS);
#else
    *p_hooks = XNULL;
    *num_of_hooks = 0;
#endif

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
	RCM_JOB			*lp_job = XNULL;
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

/*============================PRIVATE FUNCTIONS=================================*/

PRVFUNC XSTATUS AP_INTL_CheckSecondRecRestrictionByJob(
	_in_		XRCM_JOB_HANDLE	job_handle,
	_in_out_	XRCM_JOB_HANDLE	sharing_groups[],
	_out_		XRCM_JOB_HANDLE	*second_rec_job_hndl,
	_out_		XBOOL			*p_is_second_recording)
{

	/*!<
	  \Description:checks the current recording can share the tuner among the recordings in the
	  sharing groups

	  \Parameters:
		  \- new_job : Handle of the new job.
		  \- is_violated : True if the constraint is violated.
		  \- p_conf_info : contains information about the conflict.
	  \Returns: X_OK when no problems occured, X_ERROR otherwise.
	\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(AP_INTL_CheckSecondRecRestrictionByJob)

	RCM_JOB	*p_job;
	XBOOL is_manual	= XFALSE;
	XSTATUS stat		= X_OK;
	int		i;

	/* return value init */
	*p_is_second_recording = XFALSE;
	*second_rec_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;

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
			*second_rec_job_hndl = sharing_groups[i];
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
		*second_rec_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
	}

	return stat;
}


#ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING

/*the below assignment prehook is added to make sure*/
PRVFUNC XSTATUS AP_INTL_IsSecondRecWithoutRB (_in_	XRCM_JOB_HANDLE new_job,
                                             _out_    XBOOL *is_violated,
											 _out_    PRE_ASSIGN_RULE_VIOLATION *p_conf_info)
{
	/*!<
	  \Description: this prehook is added to make sure when there is no
	  live and RB , in a B2B recordings on the same service only a single tuner
	  is used for all the recordings in the same service

	  \Parameters:
		  \- new_job : Handle of the new job.
		  \- is_violated : True if the constraint is violated.
		  \- p_conf_info : contains information about the conflict.
	  \Returns: X_OK when no problems occured, X_ERROR otherwise.
	\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(AP_INTL_IsSecondRecWithoutRB)

	XSTATUS stat = X_OK;
	int 	i;

	/* variables for decision */
	XBOOL rb_exists = XFALSE;
	XBOOL is_second_recording_on_channel = XFALSE;
	XBOOL is_new_in_holders = XFALSE;
	/* variable to decide on iteration control */
	XBOOL keep_on = XTRUE;

	/* variables to be used while iterating jobs in view */
	XBOOL			local_is_second_rec;
	XBOOL			is_dirty;
	int 			num_returned;
	XRCM_JOB_HANDLE current_job;
	RCM_JOB 		*p_job;
	RCM_JOB_TYPE	current_type;

	/* an array to collect representatives from each tuner to check sharing possibility */
	XRCM_JOB_HANDLE sharing_groups[MAX_SHARING_GROUPS];

	/* data for the view on all tuner (logical) holders */
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;
	/* references to OBC and view access */
	OBC 				obc;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr;
	/* status variables for OBC access cleanup, init to error */
	XSTATUS enable_stat = X_ERROR;
	XSTATUS itr_stat = X_ERROR;
	XRCM_JOB_HANDLE	previous_rec_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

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
			XRCM_JOB_HANDLE	local_previous_rec_job_hndl;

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
				stat = AP_INTL_CheckSecondRecRestrictionByJob(
					current_job, sharing_groups, &local_previous_rec_job_hndl, &local_is_second_rec);
				XERR_OK_AB(stat);

				if(local_is_second_rec == XTRUE)
				{
					is_second_recording_on_channel = XTRUE;
					previous_rec_job_hndl = local_previous_rec_job_hndl;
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
		RCM_JOB_PROPERTY_VALUE  rec_prop_val={0};
		XUCHAR requesting_job_rec_state = E_RECORD_STATE_UNDEF;
		XUCHAR previous_recording_job_rec_state = E_RECORD_STATE_UNDEF;
		RCM_JOB_TYPE new_job_type;
		
		stat = JOBS_GetJobByHandle(new_job, &p_job);
		XERR_OK_AB(stat);
		stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);


		stat = JOB_GetType(p_job, &new_job_type);


		XDEBUG_LOW_REPORT_1(0u, "JOB_GetProp returns :%d ", stat );
		
		XERR_OK_AB(stat);

		requesting_job_rec_state = rec_prop_val.value.ucharVal;

		if(previous_rec_job_hndl != XRCM_JOB_HANDLE_ILLEGAL)
		{
			stat = JOBS_GetJobByHandle(previous_rec_job_hndl, &p_job);
			XERR_OK_AB(stat);
			stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
			XERR_OK_AB(stat);

			previous_recording_job_rec_state = rec_prop_val.value.ucharVal;
		}
		/*first two conditions are applicable when the prehoook is called from coordinator context,
		third conditon is applicable when it is called from tuner immediate context(note: third condition could be removed
		because in is_max_sr restriction we are considering the pending jobs also so that rule will be vilated )*/
		/*just to explain why 3rd condition is added
		|--e1----|-----e2--|
		|---e3---|-----e4--| in this scenario from tic context while assigning e2 it should be violated so as to send
		stop instrucion for e1 to use the same tuner used by e1, assume the priority in the algorithm is in the order e1,e3,e4,e2*/


	
		XDEBUG_LOW_REPORT_4 (
					0u, 
					"requesting_job_rec_state:%d previous_recording_job_rec_state:%d req_job:%d new_job_type:%x", 
					requesting_job_rec_state,
					previous_recording_job_rec_state,
					new_job,
					new_job_type );

		if((stat==X_OK)&&(new_job_type!=E_RCM_JOB_TYPE_STREAMING))
		{		
			if((requesting_job_rec_state == E_RECORD_STATE_SGT) ||
				(requesting_job_rec_state == E_RECORD_STATE_PRE_TUNE) ||
				(requesting_job_rec_state == E_RECORD_STATE_BODY &&
				previous_recording_job_rec_state >= E_RECORD_STATE_EGT))
			{
				*is_violated = XTRUE;
				XDEBUG_LOW_REPORT_1 (0u, "job_handle:%d is violating rule E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_STANDBY", new_job );
				p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_STANDBY;
			}
		}			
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

#endif /*XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING*/


#ifdef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING

/*the below assignment prehook is added to make sure*/
PRVFUNC XSTATUS AP_INTL_IsB2BRecTunerRestrictionRBExcluded (
												_in_		XRCM_JOB_HANDLE new_job,
                                             	_out_    	XBOOL *is_violated,
											 	_out_    	PRE_ASSIGN_RULE_VIOLATION *p_conf_info)
{
	/*!<
	  \Description: this prehook is added to make sure when there is no
	  live and RB , in a B2B recordings on the same service only a single tuner
	  is used for all the recordings in the same service

	  \Parameters:
		  \- new_job : Handle of the new job.
		  \- is_violated : True if the constraint is violated.
		  \- p_conf_info : contains information about the conflict.
	  \Returns: X_OK when no problems occured, X_ERROR otherwise.
	\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(AP_INTL_IsB2BRecTunerRestrictionRBExcluded)

	XSTATUS stat = X_OK;
	int 	i;

	/* variables for decision */
	XBOOL rb_exists = XFALSE;
	XBOOL is_second_recording_on_channel = XFALSE;
	XBOOL is_new_in_holders = XFALSE;
	/* variable to decide on iteration control */
	XBOOL keep_on = XTRUE;

	/* variables to be used while iterating jobs in view */
	XBOOL			local_is_second_rec;
	XBOOL			is_dirty;
	int 			num_returned;
	XRCM_JOB_HANDLE current_job;
	RCM_JOB 		*p_job;
	RCM_JOB_TYPE	current_type;

	/* an array to collect representatives from each tuner to check sharing possibility */
	XRCM_JOB_HANDLE sharing_groups[MAX_SHARING_GROUPS];

	/* data for the view on all tuner (logical) holders */
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;
	/* references to OBC and view access */
	OBC 				obc;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr;
	/* status variables for OBC access cleanup, init to error */
	XSTATUS enable_stat = X_ERROR;
	XSTATUS itr_stat = X_ERROR;
	XRCM_JOB_HANDLE	previous_rec_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;

	XDEBUG_LOW_REPORT_1 (0u, "new_job:0x%08x", new_job );

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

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

		XDEBUG_LOW_REPORT_2 (0u, "current_job:0x%08x stat:%d", current_job, stat );
		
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
			XRCM_JOB_HANDLE	local_previous_rec_job_hndl;

			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);
			XDEBUG_ASSERT(p_job);

			stat = JOB_GetType(p_job, &current_type);

			XDEBUG_LOW_REPORT_3 (0u, "new_job:0x%08x current_type:%d stat:%d", new_job, current_type, stat );
			
			XERR_OK_AB(stat);

			if(current_type == E_RCM_JOB_TYPE_RECORDING)
			{
				
				/* Only recording jobs are 'interesting' */
				stat = AP_INTL_CheckSecondRecRestrictionByJob(
					current_job, sharing_groups, &local_previous_rec_job_hndl, &local_is_second_rec);
				XERR_OK_AB(stat);

				XDEBUG_LOW_REPORT_3(
							0u, 
							"new_job:0x%08x stat:%d local_is_second_rec:%d",
							new_job,
							stat,
							local_is_second_rec );

				if(local_is_second_rec == XTRUE)
				{
					is_second_recording_on_channel = XTRUE;
					previous_rec_job_hndl = local_previous_rec_job_hndl;
				}

				if(current_job == new_job)
				{
					is_new_in_holders = XTRUE;
				}
			}
		}/* endif current_job is valid */
	}/* end while keep_on == XTRUE */

	if(is_second_recording_on_channel == XTRUE)
	{
		RCM_JOB_PROPERTY_VALUE  rec_prop_val={0};
		XUCHAR requesting_job_rec_state = E_RECORD_STATE_UNDEF;
		XUCHAR previous_recording_job_rec_state = E_RECORD_STATE_UNDEF;
		RCM_JOB_TYPE new_job_type;

		stat = JOBS_GetJobByHandle(new_job, &p_job);
		XERR_OK_AB(stat);
		stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);


		stat = JOB_GetType(p_job, &new_job_type);


		XDEBUG_LOW_REPORT_1(0u, "JOB_GetProp returns :%d ", stat );
		
		XERR_OK_AB(stat);

		requesting_job_rec_state = rec_prop_val.value.ucharVal;

		if(previous_rec_job_hndl != XRCM_JOB_HANDLE_ILLEGAL)
		{
			stat = JOBS_GetJobByHandle(previous_rec_job_hndl, &p_job);
			XERR_OK_AB(stat);
			stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
			XERR_OK_AB(stat);

			previous_recording_job_rec_state = rec_prop_val.value.ucharVal;
		}
		/*first two conditions are applicable when the prehoook is called from coordinator context,
		third conditon is applicable when it is called from tuner immediate context(note: third condition could be removed
		because in is_max_sr restriction we are considering the pending jobs also so that rule will be vilated )*/
		/*just to explain why 3rd condition is added
		|--e1----|-----e2--|
		|---e3---|-----e4--| in this scenario from tic context while assigning e2 it should be violated so as to send
		stop instrucion for e1 to use the same tuner used by e1, assume the priority in the algorithm is in the order e1,e3,e4,e2*/


	
		XDEBUG_LOW_REPORT_4 (
					0u, 
					"requesting_job_rec_state:%d previous_recording_job_rec_state:%d req_job:%d new_job_type:%x", 
					requesting_job_rec_state,
					previous_recording_job_rec_state,
					new_job,
					new_job_type );

		if((stat==X_OK)&&(new_job_type!=E_RCM_JOB_TYPE_STREAMING))
		{		
			if((requesting_job_rec_state == E_RECORD_STATE_SGT) ||
				(requesting_job_rec_state == E_RECORD_STATE_PRE_TUNE) ||
				(requesting_job_rec_state == E_RECORD_STATE_BODY &&
				previous_recording_job_rec_state >= E_RECORD_STATE_EGT))
			{
				*is_violated = XTRUE;
				XDEBUG_LOW_REPORT_1 (0u, "job_handle:%d is violating rule E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_STANDBY", new_job );
				p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_STANDBY;
			}
		}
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
#endif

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
	OBC_READ_ITERATOR	itr = XNULL;
	/* status variables for OBC access cleanup, init to error */
	XSTATUS	enable_stat = X_ERROR;
	XSTATUS	itr_stat = X_ERROR;
	JOB_REQUIREMENT    job_resources_requirement;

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
	stat = JOBS_GetJobByHandle(new_job , &p_job);

/* commented below code to allow PT bookings for violation check */
#if 0/*def XTVSER_FEATURE_CSER_ENABLE*/
	{
		XBOOL is_cser_booking;

		stat = AP_INTL_IsCSERJob (p_job, &is_cser_booking);
		XERR_OK_AB(stat);

		if(is_cser_booking == XTRUE)
		{
			/* no restriction violated */
			return stat;
		}
	}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

	/*Get the requirement of the job.*/
	stat = JOB_GetRequirement(p_job, &job_resources_requirement);
	XERR_AB(stat==X_OK);
	/*the below condition is added for ehdd , because of the 1486273, and it is concluded that
	when the requirement of the job is not tuner then we do not need to check this policy so
	simply return*/

    switch(job_resources_requirement.configs[0].config_id)
	{
		case E_JR_CONFIG_REQUIREMENT_ID_TUNER:
        case E_JR_CONFIG_REQUIREMENT_ID_TUNER_DISK_OC:
              break;

        default:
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
/* commented below code to allow PT bookings for violation check */
#if 0/*def XTVSER_FEATURE_CSER_ENABLE*/
				{
					XBOOL is_cser_booking;

					stat = AP_INTL_IsCSERJob (p_job, &is_cser_booking);
					XERR_OK_AB(stat);

					if(is_cser_booking == XTRUE)
					{
						continue;
					}
				}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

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

/* don't raise second recording violation if requested job recording state is EGT & above */
#ifdef XTVSER_FEATURE_CSER_ENABLE
    if((XFALSE == rb_exists) && (XTRUE == is_second_recording_on_channel))
    {
        RCM_JOB_PROPERTY_VALUE rec_prop_val;
        XUCHAR requesting_job_rec_state = E_RECORD_STATE_UNDEF;

        stat = JOBS_GetJobByHandle(new_job, &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
        XERR_OK_AB(stat);

        requesting_job_rec_state = rec_prop_val.value.ucharVal;

        if(E_RECORD_STATE_EGT > requesting_job_rec_state)/* avoid violating for states EGT & above */
        {
            *is_violated = XTRUE;
            p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE;
        }
    }
#else /* !XTVSER_FEATURE_CSER_ENABLE */
	if(rb_exists == XFALSE && is_second_recording_on_channel == XTRUE)
	{
		*is_violated = XTRUE;
		p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE;
		/* RCM_PATCHES : The set of the conflicted jobs is not updated, since
		nobody is interested in it. */
	}
#endif /* XTVSER_FEATURE_CSER_ENABLE */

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

#ifdef XTVSER_FEATURE_TBR_WITH_LIVE
/*-----------------------------------------------------------------------------*/
PUBFUNC XSTATUS IsTBRSharingLiveRestriction (
				_in_	XRCM_JOB_HANDLE					new_job_handle,
				_out_	XBOOL							*p_is_violated,
				_out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(IsTBRSharingLiveRestriction)

	XSTATUS 						stat 	= X_OK;
	RCM_JOB							*p_new_job  = NULL;;
	RCM_JOB_TYPE					new_job_type;
	XRCM_JOB_HANDLE   				ref_job_handle[MAX_LIVE_JOBS];
	XRCM_JOB_HANDLE				rb_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE				tbr_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL							same_service_as_live = XFALSE;
	XBOOL							is_reminder = XFALSE;
	XBOOL							is_new_job_tbr = XFALSE;
	RCM_JOB_PROPERTY_VALUE			prop_val;
	XUSHORT						ref_count = 0;
	XUSHORT						i = 0;

	/* Safe init */
	*p_is_violated = XFALSE;

	if(NULL != p_conf_info)
	{
		p_conf_info->num_of_jobs = 0;
		p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;
	}


	stat = JOBS_GetJobByHandle(new_job_handle, &p_new_job);
	XERR_OK_AB(stat);


	stat = JOB_GetType(p_new_job, &new_job_type);
	XERR_OK_AB(stat);


	XDEBUG_LOW_REPORT_2(0u, "new_job_handle = 0x%x job_type = %d\n",new_job_handle,new_job_type);

	if((E_RCM_JOB_TYPE_RECORDING == new_job_type) ||(E_RCM_JOB_TYPE_REVIEW_BUFFER == new_job_type) )
	{

		if(E_RCM_JOB_TYPE_RECORDING == new_job_type)
		{
		       stat = JOB_GetPropBool(p_new_job, E_REC_PROP_IS_REMINDER, PROP_USE_ILLEGAL, &is_reminder);
			XERR_OK_AB(stat);
		}
		if (XFALSE == is_reminder)
		{
			/* Check if the new job is on the same service as live */
			stat = GetLiveViewingHandles(ref_job_handle,&ref_count);
			XERR_AB(stat==X_OK);

			if(E_RCM_JOB_TYPE_RECORDING == new_job_type)
			{
				stat = JOB_GetPropBool(p_new_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_new_job_tbr);
				XERR_OK_AB(stat);
				if(XTRUE == is_new_job_tbr)
					stat = IsLPViolated(new_job_handle,p_is_violated);
				if(XTRUE == *p_is_violated)
				{
					if(NULL != p_conf_info)
					{
						p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_TBR_RB;
					}
					return stat;
				}
			}
			/* If there is no live which can happen in case of simulation , where live resources can be revoked ,
			RB will still exist , so there is a need to check for rb existence*/
			if(0 == ref_count)
			{
				XDEBUG_LOW_REPORT_0(0u,"No live viewing exists , checking for RB\n");
				stat = IsRBExists(&rb_job_handle);
				XERR_AB(stat == X_OK);
				if(XRCM_JOB_HANDLE_ILLEGAL != rb_job_handle)
				{
					ref_job_handle[0] = rb_job_handle;
					ref_count = 1;
				}
			}

			for(i=0;i<ref_count;i++)
			{
				stat = JOBS_IsSameService(new_job_handle, ref_job_handle[i], &same_service_as_live);
				XERR_OK_AB(stat);
				if(XTRUE == same_service_as_live)
				{
					stat = IsRecRBJobViolated(new_job_handle,p_is_violated);
					XERR_OK_AB(stat);
					if(XTRUE == *p_is_violated)
						return stat;
				}
				else
				{
					return stat;
				}
			}
		}
	}
	else if(E_RCM_JOB_TYPE_LIVE == new_job_type)
	{

	       stat = JOB_GetProp(p_new_job, E_LIVE_PROP_LIVE_PLAY_TYPE, PROP_USE_ILLEGAL, &prop_val);
              XERR_OK_AB(stat);

              if(E_RCM_LIVE_PLAY_TYPE_PAUSE_LIVE == (E_RCM_LIVE_PLAY_TYPE)prop_val.value.ulongVal)
              {
			stat = IsTBRExists(&tbr_job_handle);
			XERR_AB(stat == X_OK);

			if(XRCM_JOB_HANDLE_ILLEGAL != tbr_job_handle)
			{
					stat = JOBS_IsSameService(new_job_handle, tbr_job_handle, &same_service_as_live);
					XERR_OK_AB(stat);

					if(XTRUE == same_service_as_live)
					{
						*p_is_violated = XTRUE;
						if(NULL != p_conf_info)
						{
							p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_TBR_RB;
						}
						XDEBUG_LOW_REPORT_2(0u,"Requesting live and existing TBR violate the TBR rule\n",new_job_handle,tbr_job_handle);
						return stat;
					}

			}
            	}

	}

	XDEBUG_EXIT_POINT;
	return stat;


}

#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */


#if defined(FEATURE_CONTEXT_SUPPORT) || (defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES))
PRVFUNC XSTATUS AP_INTL_GetCurrentLiveAndRecordingJobs(_in_ XRCM_JOB_HANDLE        new_job_handle,
                                                       _in_ XBOOL                  include_rb_in_rec,
                                                       _out_ MONITORED_JOB_SET*    p_live_job_set,
                                                       _out_ XRCM_JOB_HANDLE*      p_rec_job_list,
                                                       _out_ int*                  p_no_of_rec_jobs)
{
    XSTATUS                         stat = X_OK;
    RCM_RESOURCE_USES_ASSIGNMENT    tuner_trivial;
    VIEW_REFERENCE*                 p_view_ref = XNULL;
    OBC_READ_ITERATOR               itr = XNULL;
    XSTATUS                         enable_stat = X_ERROR;
    XRCM_JOB_HANDLE                 current_job = XRCM_JOB_HANDLE_ILLEGAL;
    XBOOL                           is_dirty = XFALSE;
    int                             num_returned = 0;
    RCM_JOB*                        p_job;
    RCM_JOB_TYPE                    current_job_type;
    OBC                             obc;
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
    XBOOL                           is_PVOD = XFALSE;
    int                             num_of_sr;
#endif
    XDEBUG_DEFINE_FUNC(AP_INTL_GetCurrentLiveAndRecordingJobs)

    * p_no_of_rec_jobs = 0;
    p_live_job_set->num_jobs = 0;
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
    /* Get number of SR to be supported */
    stat = RCM_PROJ_GetNumOfSR(&num_of_sr);
    XERR_OK_AB(stat);
#endif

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

    /* consider only the jobs that are in assigned state */
    //stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter, &itr);
    stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
    XERR_OK_AB(stat);

    do
    {
        stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
        XERR_OK_AB(stat);

        /*this is added because when we create the 2nd context jobs in assigned
      state, it is asked assign the resource for the already assigned jobs
      so need to reject that job*/
        if(current_job == new_job_handle)
        {
            XDEBUG_LOW_REPORT_0(0u, "new_job already assigned, returning PARAM_ERROR");
            XERR_CHECK_RAISE_S(XFALSE, stat, XSTATUS_PARAM_ERROR);
        }

        if(num_returned > 0)
        {
            stat = JOBS_GetJobByHandle(current_job, &p_job);
            XERR_OK_AB(stat);

            stat = JOB_GetType(p_job, &current_job_type);
            XERR_OK_AB(stat);

            XDEBUG_HIGH_REPORT_2(0u, "job 0x%lx, type %d", current_job, current_job_type);

            switch(current_job_type)
            {
                case E_RCM_JOB_TYPE_LIVE:
                    {
                        p_live_job_set->jobs[p_live_job_set->num_jobs] = current_job;
                        ++p_live_job_set->num_jobs;
                    }
                    break;

                case E_RCM_JOB_TYPE_RECORDING:
                    {
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
                        is_PVOD = RECORDING_JOB_IsPVOD(p_job);
                        if(((is_PVOD == XTRUE) && (num_of_sr == CLIENT_MAX_LINEAR_SR)) ||
                           ((is_PVOD == XFALSE) && (num_of_sr >= CLIENT_MAX_LINEAR_SR)))
#endif
                        {
                            p_rec_job_list[*p_no_of_rec_jobs] = current_job;
                            ++(*p_no_of_rec_jobs);
                        }
                    }
                    break;

                case E_RCM_JOB_TYPE_REVIEW_BUFFER:
                    {
                        if (include_rb_in_rec == XTRUE)
                        {
                            p_rec_job_list[*p_no_of_rec_jobs] = current_job;
                            ++(*p_no_of_rec_jobs);
                        }
                    }
                    break;

                default:
                    break;
            }
        }
    } while((num_returned > 0) && (is_dirty == XFALSE));

    XDEBUG_EXIT_POINT;

    if(itr != XNULL)
    {
        OBC_View_ReleaseIterator(itr);
    }

    if(enable_stat == X_OK)
    {
        enable_stat = OBC_View_Disable(p_view_ref->view);
        stat = (enable_stat != X_OK) ? enable_stat : stat;
    }

    if(p_view_ref != XNULL)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    return stat;
}
#endif /* defined(FEATURE_CONTEXT_SUPPORT) || (defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES)) */

#ifdef FEATURE_CONTEXT_SUPPORT
PRVFUNC XSTATUS AP_INTL_CalculateTunerUsedForLive(_in_ MONITORED_JOB_SET*     p_live_job_set,
                                                  _out_ XLONG*                p_no_of_tuners_used_in_fe)
{
    XSTATUS         stat = X_OK;
    int             i;
    XFRONTEND_TYPE  live_job_fe_type;
    RCM_JOB*        p_job;

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
    RCM_JOB_TYPE    job_type = E_RCM_JOB_TYPE_UNDEF;
    XULONG context_id = E_RCM_CONTEXTID_UNDEF;
#endif

    XDEBUG_DEFINE_FUNC(AP_INTL_CalculateTunerUsedForLive)

    for(i = 0; i < p_live_job_set->num_jobs; i++)
    {
        stat = JOBS_GetJobByHandle(p_live_job_set->jobs[i], &p_job);
        XERR_OK_AB(stat);

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);
        
        if(job_type == E_RCM_JOB_TYPE_LIVE)
        {
            stat = JOBS_GetContextId(p_live_job_set->jobs[i], &context_id);
            
            if((stat==X_OK) && (E_RCM_CONTEXTID_PIP == context_id))
            {
                continue;
            }
            stat = X_OK;    // some jobs may not have context id. We don't want to get into error state for those jobs. 
                            // so status is reset to X_OK.
        }
#endif /* FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING */

        stat = JOB_GetFrontEndType(p_job, &live_job_fe_type);
        XERR_OK_AB(stat);

        XDEBUG_HIGH_REPORT_2(0u, "existing live[0x%x] need a new tuner with frontend type %d",
                             p_live_job_set->jobs[i], live_job_fe_type);
        ++p_no_of_tuners_used_in_fe[live_job_fe_type];
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS AP_INTL_CalculateTunerUsedForRec(_in_ XRCM_JOB_HANDLE*       p_rec_job_list,
                                                 _in_ int                    no_of_rec_jobs,
                                                 _in_ MONITORED_JOB_SET*     p_live_job_set,
                                                 _out_ XLONG*                p_no_of_tuners_used_in_fe)
{
    XSTATUS         stat = X_OK;
    XFRONTEND_TYPE  current_job_fe_type;
    int             i;
    XBOOL           can_share;
    RCM_JOB*        p_job;
    XDEBUG_DEFINE_FUNC(AP_INTL_CalculateTunerUsedForRec)

    for(i = 0; i < no_of_rec_jobs; i++)
    {
        int j;
        can_share = XFALSE;

        stat = JOBS_GetJobByHandle(p_rec_job_list[i], &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetFrontEndType(p_job, &current_job_fe_type);
        XERR_OK_AB(stat);

#ifdef XTVSER_LDAI_TUNER_SHARING
        if (RECORDING_JOB_IsBDL(p_job) == XTRUE)
        {
            XDEBUG_LOW_REPORT_1(0u, "BDL rec[0x%lx] is ignored in MaxSR check", p_rec_job_list[i]);
            continue;
        }
#endif /* XTVSER_LDAI_TUNER_SHARING */

        /*2.a Check if the recording shares with any live*/
        for(j = 0; (j < p_live_job_set->num_jobs) && (can_share == XFALSE); j++)
        {
            stat = TUNER_INSTANCE_CanShareInstance(p_live_job_set->jobs[j], p_rec_job_list[i], &can_share);
            XERR_OK_AB(stat);
        }

        /*2.b If recording not shared with Live then increment the tuner usage*/
        if(can_share == XFALSE)
        {
            XDEBUG_HIGH_REPORT_2(0u, "existing rec[0x%x] with frontend type %d not shared with any existing live",
                                 p_rec_job_list[i], current_job_fe_type);
            ++p_no_of_tuners_used_in_fe[current_job_fe_type];
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS AP_INTL_IsChannelChange(_in_ XRCM_JOB_HANDLE        new_job_handle,
                                        _in_ MONITORED_JOB_SET*     p_live_job_set,
                                        _out_ XBOOL*                p_is_channel_change)
{
    XSTATUS stat = X_OK;
    int     i;

    XDEBUG_DEFINE_FUNC(AP_INTL_IsChannelChange)

    * p_is_channel_change = XFALSE;

    for(i = 0; i < p_live_job_set->num_jobs; i++)
    {
        XBOOL   is_same_dest;

        stat = JOBS_IsSameAssociatedDisplay(p_live_job_set->jobs[i], new_job_handle, &is_same_dest);
        XERR_OK_AB(stat);

        if(is_same_dest == XTRUE)
        {
            *p_is_channel_change = XTRUE;
            break;
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS AP_INTL_IsExistingLiveSharedWithRecording(_in_ XRCM_JOB_HANDLE        new_job_handle,
                                                          _in_ MONITORED_JOB_SET*     p_live_job_set,
                                                          _in_ XRCM_JOB_HANDLE*       p_rec_job_list,
                                                          _in_ int                    no_of_rec_jobs,
                                                          _out_ XBOOL*                p_is_shared)
{
    XSTATUS stat = X_OK;
    int     live_loop;
    int     rec_loop;
    XBOOL   is_same_dest;

    XDEBUG_DEFINE_FUNC(AP_INTL_IsExistingLiveSharedWithRecording)

    * p_is_shared = XFALSE;

    for(live_loop = 0; live_loop < p_live_job_set->num_jobs; live_loop++)
    {
        stat = JOBS_IsSameAssociatedDisplay(p_live_job_set->jobs[live_loop], new_job_handle, &is_same_dest);
        XERR_OK_AB(stat);

        if(is_same_dest == XTRUE)
        {
            for(rec_loop = 0; rec_loop < no_of_rec_jobs; rec_loop++)
            {
                stat = TUNER_INSTANCE_CanShareInstance(p_live_job_set->jobs[live_loop],
                                                       p_rec_job_list[rec_loop],
                                                       p_is_shared);
                XERR_OK_AB(stat);

                if(*p_is_shared == XTRUE)
                {
                    break;
                }
            }
        }

        if(*p_is_shared == XTRUE)
        {
            break;
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*
Algorithm:
1. Collect all ongoing recording jobs.
2. Collect all live jobs.
3. Count no of tuners used for live in each fe.
4. Count no of tuners used for recording jobs in each fe as mentioned below
	4.1. If the recording job shared with any live job then tuner usage is not counted else it is counted
5. Get the type of new job
	5.1. New job is recording
		5.1.1. Check if new job shares with any of the live jobs
			5.1.1.1. If yes do not increment tuner usage
			5.1.1.2. If no do increment tuner usage
	5.2. New job is live
		Check if it shares with ongoing recording jobs
			if yes
				Check the shared recording already shared with other live
					if yes
						then new job not shared with recording job
			if not shared with ongoing recording jobs
				check is it channel change
					if yes
						check old live jobs shared with the ongoing recordings
							if shared then increment tuner usage

				if it is not channel change then increment tuner usage

Above alogirithm is not implemented at first, as problem comes the code is changed
and atleast to understand I commented it.

A better approach is to add new api in tuner_resource to check all the tuner instances whether the new job shared with the
logically holding jobs.
Then by knowing the no of tuners the SR violation is easily do calculate.
*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AP_INTL_IsMaxSRRestrictionForContext(_in_ XRCM_JOB_HANDLE                new_job_handle,
                                           _out_ XBOOL*                        is_violated,
                                           _out_ PRE_ASSIGN_RULE_VIOLATION*    p_conf_info)
/*!<
  \Description: Checks if the current job's resource allocation goes on to succeed
   would fail max sr rule
  sr restriction
  \Parameters:
      \- new_job_handle : Handle of the new job.
      \- is_violated : True if the system is in channel change.
      \- p_conf_info : Contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
						_out_	PRE_ASSIGN_RULE_VIOLATION			*p_conf_info)
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(AP_INTL_IsMaxSRRestrictionForContext) XSTATUS  stat = X_OK;

    RCM_JOB*                                                p_job;
    RCM_JOB_TYPE                                            new_job_type;
    int                                                     num_of_sr;
    int                                                     num_of_sr_for_fe;
    int                                                     num_of_enabled_tuners;
    XRCM_JOB_HANDLE                                         rec_job_list[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
    MONITORED_JOB_SET                                       live_job_set;
    int                                                     no_of_rec_jobs = 0;
    XFRONTEND_TYPE                                          new_job_fe_type;
    XLONG                                                   num_of_tuners_used_in_fe[XLAST_FRONTEND] = { 0 };
    XLONG                                                   num_of_tuners_used = 0;
    XLONG                                                   i = 0;
    JOB_REQUIREMENT                                         job_requirement;
    RCM_RESOURCE_USES_ASSIGNMENT*                           p_resource = XNULL;
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
    XBOOL                                                   is_PVOD = XFALSE;
#endif

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
    XULONG context_id = E_RCM_CONTEXTID_UNDEF;
#endif

    RCM_RESOURCE_IDENTIFIER                                 any_tuner_id =
    {
        F_RCM_RESOURCE_TYPE_TUNER,
        RCM_HOST_ID_ILLEGAL,
        RCM_RESOURCE_INSTANCE_ID_ILLEGAL
    };

    /* Safe init */
    *is_violated = XFALSE;
    p_conf_info->num_of_jobs = 0;
    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

    stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = JOB_GetType(p_job, &new_job_type);
    XERR_OK_AB(stat);

#ifdef FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING
    stat = JOBS_GetContextId(new_job_handle, &context_id);

    if((stat==X_OK) && (new_job_type == E_RCM_JOB_TYPE_LIVE) && (E_RCM_CONTEXTID_PIP == context_id))
    {
        XDEBUG_LOW_REPORT_0(0u,"AP_INTL_IsMaxSRRestrictionForContext: skipping check since new job is PIP LIVE");
        return stat;
    }
    stat = X_OK;            // some jobs may not have context id. We don't want to get into error state for those jobs. 
                            // so status is reset to X_OK.
#endif /* FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING */

    if(new_job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER || new_job_type == E_RCM_JOB_TYPE_CDL)
    {
        XDEBUG_LOW_REPORT_1(0u,"AP_INTL_IsMaxSRRestrictionForContext: skipping check for new_job_type %d",
                            new_job_type);
        return stat;
    }

    /* Get number of SR to be supported */
    stat = RCM_PROJ_GetNumOfSR(&num_of_sr);
    XERR_OK_AB(stat);
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
    if ((new_job_type == E_RCM_JOB_TYPE_RECORDING) && (num_of_sr > CLIENT_MAX_LINEAR_SR ))
    {
        is_PVOD = RECORDING_JOB_IsPVOD(p_job);
        XDEBUG_LOW_REPORT_1 (0u," AP_INTL_IsMaxSRRestrictionForContext : is_PVOD : %d ",is_PVOD);
        if(is_PVOD == XTRUE)
            return (stat);
    }
#endif

    /* Get number of tuners enabled */
    stat = RCM_PROJ_GetNumEnabledTuners(&num_of_enabled_tuners);
    XERR_OK_AB(stat);

    XDEBUG_HIGH_REPORT_2(0u, "num_of_enabled_tuners:%d, num_of_sr:%d",
                         num_of_enabled_tuners, num_of_sr);

    if(!(num_of_enabled_tuners > num_of_sr))
    {
        XDEBUG_LOW_REPORT_2(0u, "no of enabled tuners %d <= no of SR %d",
                            num_of_enabled_tuners, num_of_sr);
        return (stat);
    }

    stat = JOB_GetRequirement(p_job, &job_requirement);
    XERR_OK_AB(stat);

    if(job_requirement.num_configs > 0)
    {
        XDEBUG_ASSERT(job_requirement.num_configs == 1);

        /* Check if tuner is part of the job's requirement */
        p_resource = XNULL;
        stat = RESOURCES_SET_FindResource(&(job_requirement.configs[0].resources), &any_tuner_id, &p_resource);
        XERR_OK_AB(stat);
    }

    if(p_resource == NULL)
    {
        XDEBUG_LOW_REPORT_1(0u, "No tuner resource required for new job 0x%lx", new_job_handle);
        return (stat);
    }
    else if(p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL
        &&  (
                p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED
        ||  p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING
        ))
    {
        XDEBUG_LOW_REPORT_1(0u, "Requesting job[0x%08X] already holds tuner", new_job_handle);
        return (stat);
    }

    XDEBUG_LOW_REPORT_2(0u, "ENTER: new_job_handle 0x%lx, new_job_type %d",
                        new_job_handle, new_job_type);

    live_job_set.num_jobs = 0;

    stat = JOB_GetFrontEndType(p_job, &new_job_fe_type);
    XERR_OK_AB(stat);

    stat = AP_INTL_GetCurrentLiveAndRecordingJobs(new_job_handle,
                                                  XFALSE /* do not include RB in REC list */,
                                                  &live_job_set,
                                                  &rec_job_list[0], &no_of_rec_jobs);
    XERR_CHECK_RAISE_S((stat != XSTATUS_PARAM_ERROR), stat, X_OK);

    XDEBUG_LOW_REPORT_2(0u, "nLiveJobs[%d], nRecJobs[%d]", live_job_set.num_jobs, no_of_rec_jobs);

    /*1. Count no of live tuners used in each fe */
    stat = AP_INTL_CalculateTunerUsedForLive(&live_job_set, &num_of_tuners_used_in_fe[0]);
    XERR_OK_AB(stat);

    /*2. Count no of recording tuners not shared with existing live*/
    stat = AP_INTL_CalculateTunerUsedForRec(&rec_job_list[0],
                                            no_of_rec_jobs,
                                            &live_job_set,
                                            &num_of_tuners_used_in_fe[0]);
    XERR_OK_AB(stat);

    switch(new_job_type)
    {
        case E_RCM_JOB_TYPE_RECORDING:
            {
                XBOOL   can_share = XFALSE;
                int     live_loop;

#ifdef XTVSER_LDAI_TUNER_SHARING
                if (RECORDING_JOB_IsBDL(p_job) == XTRUE)
                {
                    XDEBUG_LOW_REPORT_1(0u, "New BDL rec[0x%lx] is ignored in MaxSR check",
                                        new_job_handle);
                }
                else
#endif /* XTVSER_LDAI_TUNER_SHARING */
                {
                    for(live_loop = 0; live_loop < live_job_set.num_jobs && (can_share == XFALSE); live_loop++)
                    {
                        stat = TUNER_INSTANCE_CanShareInstance(new_job_handle,
                                                               live_job_set.jobs[live_loop],
                                                               &can_share);
                        XERR_OK_AB(stat);
                    }

                    XDEBUG_LOW_REPORT_2(0u, "new rec job[0x%lx]%s shared with existing live",
                                        new_job_handle, (can_share ? " " : " NOT"));

                    if(can_share == XFALSE)
                    {
                        ++num_of_tuners_used_in_fe[new_job_fe_type];
                    }
                }
            }
            break;

        case E_RCM_JOB_TYPE_LIVE:
            {
                XBOOL   can_share = XFALSE;
                int     rec_loop;

                for(rec_loop = 0; rec_loop < no_of_rec_jobs && (can_share == XFALSE); rec_loop++)
                {
                    stat = TUNER_INSTANCE_CanShareInstance(new_job_handle, rec_job_list[rec_loop], &can_share);
                    XERR_OK_AB(stat);

                    if(can_share == XTRUE)
                    {
                       int     live_loop;
                       XBOOL   rec_shared_with_other_live = XFALSE;

                       for(live_loop = 0; live_loop < live_job_set.num_jobs && (rec_shared_with_other_live == XFALSE); live_loop++)
                       {
                           stat = TUNER_INSTANCE_CanShareInstance(rec_job_list[rec_loop], live_job_set.jobs[live_loop], &rec_shared_with_other_live);
                           XERR_OK_AB(stat);
                       }

                       if(rec_shared_with_other_live == XTRUE)
                       {
                           XDEBUG_LOW_REPORT_0(0u, "new live job shared with existing rec which already shared with other live");
                           can_share = XFALSE;
                           break;
                       }
                    }
                }

                if(can_share == XFALSE)
                {
                    XBOOL   is_channel_change;

                    XDEBUG_LOW_REPORT_1(0u, "new live job[0x%x] not shared with existing rec", new_job_handle);

                    stat = AP_INTL_IsChannelChange(new_job_handle, &live_job_set, &is_channel_change);
                    XERR_OK_AB(stat);

                    if(is_channel_change == XTRUE)
                    {
                        XBOOL   is_shared;

                        XDEBUG_LOW_REPORT_1(0u, "new live job[0x%lx] is for channel change", new_job_handle);

                        stat = AP_INTL_IsExistingLiveSharedWithRecording(new_job_handle,
                                                                         &live_job_set,
                                                                         &rec_job_list[0],
                                                                         no_of_rec_jobs,
                                                                         &is_shared);
                        XERR_OK_AB(stat);

                        if(is_shared == XTRUE)
                        {
                            XDEBUG_LOW_REPORT_1(0u,
                                                "new live job[0x%lx] is for channel change and old live shared with rec",
                                                new_job_handle);
                            ++num_of_tuners_used_in_fe[new_job_fe_type];
                        }
                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_1(0u,
                                            "new live job[0x%lx] not shared with rec either sec live or standby",
                                            new_job_handle);
                        ++num_of_tuners_used_in_fe[new_job_fe_type];
                    }
                }
            }
            break;

        default:
            break;
    }

    for(i = 0; i < XLAST_FRONTEND; i++)
    {
        num_of_tuners_used += num_of_tuners_used_in_fe[i];
    }

    stat = RCM_PROJ_GetNumOfSROnFrontendType(new_job_fe_type, &num_of_sr_for_fe);
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_4(0u,
                        "total tuner used[%d], new job fe tuner used[%d], max_sr[%d], new_job_fe_sr[%d]",
                        num_of_tuners_used,
                        num_of_tuners_used_in_fe[new_job_fe_type],
                        num_of_sr,
                        num_of_sr_for_fe);

    if(((num_of_tuners_used > num_of_sr) || (num_of_tuners_used_in_fe[new_job_fe_type] > num_of_sr_for_fe)))
    {
        *is_violated = XTRUE;
        p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_SR;
        XDEBUG_LOW_REPORT_1(0u, "IsMaxSR violated rule id[%d]", E_AP_CONFLICT_SPECIAL_RULE_MAX_SR);
    }

    XDEBUG_EXIT_POINT;

    stat = (stat == XSTATUS_PARAM_ERROR) ? X_OK : stat;

    XDEBUG_LOW_REPORT_1(0u, "EXIT: stat[%d]", stat);

    return stat;
}
#else
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsMaxSRRestriction (
				_in_	XRCM_JOB_HANDLE					new_job_handle,
				_out_	XBOOL							*is_violated,
				_out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info)
/*!<
  \Description: Checks if the current job's resource allocation goes on to succeed
   would fail max sr rule
  sr restriction
  \Parameters:
      \- new_job_handle : Handle of the new job.
      \- is_violated : True if the system is in channel change.
      \- p_conf_info : Contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
						_out_	PRE_ASSIGN_RULE_VIOLATION			*p_conf_info)
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsMaxSRRestriction)
	XSTATUS 						stat = X_OK;
	/* status variables for OBC access cleanup, init to error */
	XSTATUS							enable_stat = X_ERROR;
	RCM_JOB							*p_job;
	OBC								obc;
	RCM_JOB_TYPE					new_job_type;
    VIEW_REFERENCE					*p_view_ref = XNULL;
	OBC_READ_ITERATOR				itr = XNULL;
	XBOOL							is_dirty = XFALSE;
	int								num_returned = 0;
	XRCM_JOB_HANDLE					current_job = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB_TYPE					current_job_type;
	int 							num_of_sr;
#ifdef ENABLE_LP64_SUPPORT
	uintptr_t					num_of_sr_for_fe;
#else
	int				    			num_of_sr_for_fe;
#endif
	int 							num_of_enabled_tuners;
	XRCM_JOB_HANDLE					log_holding_arr[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
	XRCM_JOB_HANDLE					live_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	int								num_holding_rec =0;
	XFRONTEND_TYPE  				new_job_fe_type;
	XFRONTEND_TYPE  				current_job_fe_type;
	XFRONTEND_TYPE  				live_job_fe_type;
	XLONG 							num_of_tuners_used_in_fe[XLAST_FRONTEND];
	XLONG							num_of_tuners_used;
	XLONG							i = 0;
	XBOOL							can_share = XFALSE;
	XBOOL							live_share_tuner = XFALSE;
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
	XBOOL							is_PVOD = XFALSE;
#endif
	/* data for the view on all tuner (logical) holders */
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;

	JOB_REQUIREMENT						job_requirement;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource =  XNULL;
	RCM_RESOURCE_IDENTIFIER	any_tuner_id = {
	F_RCM_RESOURCE_TYPE_TUNER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL};

	/* Safe init */
	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &new_job_type);
	XERR_OK_AB(stat);

	if(new_job_type==E_RCM_JOB_TYPE_STREAMING)
	{
		/* As per the requirement restriction on STB use cases will be satisified with MAX SR check */
		/* Number of STREAMING jobs will be handled using another prehook. As of now, it is not requred since HNSM module restricts it */
		return stat;
	}

	stat = JOB_GetRequirement(p_job, &job_requirement);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_3 (0u, "job_type:%d num_configs:%d config_id:%d", new_job_type, job_requirement.num_configs, job_requirement.configs[0].config_id );

	if(job_requirement.num_configs > 0)
	{
		XDEBUG_ASSERT(job_requirement.num_configs == 1);

		/* Check if tuner is part of the job's requirement */
		p_resource = XNULL;
		stat = RESOURCES_SET_FindResource(&(job_requirement.configs[0].resources),
			&any_tuner_id, &p_resource);
		XERR_OK_AB(stat);
	}

	if (p_resource == NULL)
	{
		XDEBUG_LOW_REPORT_1(0u,"No tuner resource required for job 0x%x ", new_job_handle);
		return (stat);
	}
	else if ( p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL &&\
		( p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED ||\
			p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING ))
	{
		XDEBUG_LOW_REPORT_1(0u,"Requesting job[0x%08X] already holds tuner", new_job_handle);
		return (stat);
	}

	/* Get number of SR to be supported */
	stat = RCM_PROJ_GetNumOfSR ( &num_of_sr );
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1 (0u, "num_of_sr:%d", num_of_sr);

#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
	if ((new_job_type == E_RCM_JOB_TYPE_RECORDING) && (num_of_sr > CLIENT_MAX_LINEAR_SR ))
	{
		is_PVOD = RECORDING_JOB_IsPVOD(p_job);
		XDEBUG_LOW_REPORT_1 (0u," IsMaxSRRestriction : is_PVOD : %d ",is_PVOD);
		if(is_PVOD == XTRUE)
			return (stat);
	}
#endif

	/* Get number of tuners enabled */
	stat = RCM_PROJ_GetNumEnabledTuners ( &num_of_enabled_tuners );
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1 (0u, "num_of_enabled_tuners:%d", num_of_enabled_tuners );

	/* Only when number of enabled tuners is greater than number of SR to support this prehook should be validated */
	/* It is not possible to have num_of_enabled_tuners < num_of_sr*/
	/* In case both are equal then SR rule need not be checked */
	if ( num_of_enabled_tuners >  num_of_sr )
	{
		if ( (new_job_type != E_RCM_JOB_TYPE_REVIEW_BUFFER) &&\
			(new_job_type != E_RCM_JOB_TYPE_CDL) )
		{
			stat = JOB_GetFrontEndType ( p_job, &new_job_fe_type );
			XERR_OK_AB(stat);

			num_of_tuners_used = 0;

			for ( ; i<XLAST_FRONTEND; i++ )
				num_of_tuners_used_in_fe[i] = 0;

			/* Get all the jobs that are assigned with tuner */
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

			/* consider only the jobs that are in assigned state */
			stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter,  &itr);
			XERR_OK_AB(stat);

			do
			{
				stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
				XERR_OK_AB(stat);
				/*this is added because when we create the 2nd context jobs in assigned
				state, it is asked assign the resource for the already assigned jobs
				so need to reject that job*/
                XJMP_GO(current_job != new_job_handle);
				if(num_returned > 0)
				{
					stat = JOBS_GetJobByHandle(current_job, &p_job);
					XERR_OK_AB(stat);

					stat = JOB_GetType(p_job, &current_job_type);
					XERR_OK_AB(stat);

					switch(current_job_type)
					{
						case E_RCM_JOB_TYPE_LIVE:
						{
							live_job_handle = current_job;
						}
						break;

						case E_RCM_JOB_TYPE_RECORDING:
						{
							log_holding_arr[num_holding_rec] = current_job;
							++num_holding_rec;
						}
						break;
                        default:
                         break;
					}
				}
			}
			while ( (num_returned > 0) && (is_dirty == XFALSE) );

			/* Calculate number of tuners currently used in each fe */
			if ( live_job_handle !=  XRCM_JOB_HANDLE_ILLEGAL )
			{
				stat = JOBS_GetJobByHandle(live_job_handle, &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetFrontEndType ( p_job, &live_job_fe_type);
				XERR_OK_AB(stat);

				++num_of_tuners_used_in_fe[live_job_fe_type];
			}

			i = 0;
			/* For each recording job check if it can share the tuner with live, if not increment that particular tuner usage */
			while ( i < num_holding_rec )
			{
				stat = JOBS_GetJobByHandle(log_holding_arr[i], &p_job);
				XERR_OK_AB(stat);

				stat = JOB_GetFrontEndType ( p_job, &current_job_fe_type);
				XERR_OK_AB(stat);

				can_share = XFALSE;
				if ( live_job_handle != XRCM_JOB_HANDLE_ILLEGAL )
				{
					stat= TUNER_INSTANCE_CanShareInstance ( live_job_handle, log_holding_arr[i], &can_share );
					XERR_OK_AB(stat);
				}
				/* In case of NO current Live and requesting Live Tune is to a recordign service (Ex: StandBy), requesting Live should become live_job_handle to validate can_share to TRUE*/
                else if( new_job_type == E_RCM_JOB_TYPE_LIVE )
                {
                    XDEBUG_LOW_REPORT_0(0u,"IsMaxSRRestriction: (Setting live_job_handle = new_job_handle)");
                    stat= TUNER_INSTANCE_CanShareInstance ( new_job_handle, log_holding_arr[i], &can_share );
                }

				if ( can_share == XFALSE )
				{
#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
                    is_PVOD = RECORDING_JOB_IsPVOD(p_job);
                    if(((is_PVOD == XTRUE) && (num_of_sr == CLIENT_MAX_LINEAR_SR)) ||
                       ((is_PVOD == XFALSE) && (num_of_sr >= CLIENT_MAX_LINEAR_SR)))
#endif
					{
						++num_of_tuners_used_in_fe[current_job_fe_type];
					}
				}
				else
					live_share_tuner = XTRUE;

				i++;
			}

			/* Check if the new job can share with the live job */
			can_share = XFALSE;
			if ( live_job_handle != XRCM_JOB_HANDLE_ILLEGAL && new_job_type != E_RCM_JOB_TYPE_LIVE)
			{
				stat= TUNER_INSTANCE_CanShareInstance ( live_job_handle, new_job_handle, &can_share );
				XERR_OK_AB(stat);
			}

			/* if new job can't share with live job then check if there is a free tuner and if free tuner is assigned results in failure of the SR rule */
			if ( can_share == XFALSE )
			{
				for ( i=0 ; i<XLAST_FRONTEND; i++ )
				{
					if ( num_of_tuners_used_in_fe[i] != 0 )
					{
						num_of_tuners_used += num_of_tuners_used_in_fe[i];
					}
				}

				/* if the new job is live and current live doesn't share its tuner with any recording then decrement the tuner usage */
				/* When there is no recording in current live and new job is also live then the pre hook should succeed as it is channel change */
				if ( (live_job_handle != XRCM_JOB_HANDLE_ILLEGAL)&&(new_job_type == E_RCM_JOB_TYPE_LIVE) && (live_share_tuner == XFALSE ) )
				{
					--num_of_tuners_used;
					--num_of_tuners_used_in_fe[live_job_fe_type];
				}

				XDEBUG_LOW_REPORT_2(0u, "Number of tuners used %d num_of_enabled_tuners %d",
									num_of_tuners_used, num_of_enabled_tuners);

				/* Now we have number of tuners used in each FE and total tuner usage */

				/* If the new job allocation succeeds check if the max sr rule fails */
				++num_of_tuners_used;
				++num_of_tuners_used_in_fe[new_job_fe_type];

				stat = RCM_PROJ_GetNumOfSROnFrontendType (new_job_fe_type, &num_of_sr_for_fe );
				XERR_OK_AB(stat);

				/* The below condition validates if the allocated tuner follows max fe SR rule */
				/* If it fails then it would be resolved as usual */
				if ( num_of_tuners_used_in_fe[new_job_fe_type] <= num_of_sr_for_fe )
				{
					/* This condition validates for max sr rule */
					if ( num_of_tuners_used > num_of_sr )
					{
						*is_violated = XTRUE;
						p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_SR;
						/* RCM_PATCHES : The set of the conflicted jobs is not updated, since
						nobody is interested in it. */
					}
				}
                else
                {
                    *is_violated = XTRUE;
                    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_SR;
                    /* RCM_PATCHES : The set of the conflicted jobs is not updated, since
                    nobody is interested in it. */
                }
			}
		}
	}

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
#endif

#if defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES)
PRVFUNC XSTATUS AP_INTL_GetReleasingRecordJobs(_in_ XRCM_JOB_HANDLE     new_job_handle,
                                               _out_ XRCM_JOB_HANDLE*   p_rec_job_list,
                                               _out_ int*               p_no_of_rec_jobs)
{
    XSTATUS                         stat = X_OK;
    RCM_RESOURCE_USES_ASSIGNMENT    tuner_trivial;
    VIEW_REFERENCE*                 p_view_ref = XNULL;
    OBC_READ_ITERATOR               itr = XNULL;
    XSTATUS                         enable_stat = X_ERROR;
    XRCM_JOB_HANDLE                 current_job = XRCM_JOB_HANDLE_ILLEGAL;
    XBOOL                           is_dirty = XFALSE;
    int                             num_returned = 0;
    RCM_JOB*                        p_job;
    RCM_JOB_TYPE                    current_job_type;
    OBC                             obc;

    XDEBUG_DEFINE_FUNC(AP_INTL_GetReleasingRecordJobs)

    /* NOTE: *p_no_of_rec_jobs expected to be initialised by caller */

    tuner_trivial.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
    tuner_trivial.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
    tuner_trivial.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
    tuner_trivial.num_uses = 1;
    tuner_trivial.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;

    stat = RCM_CONTEXT_GetCurrentOBC(&obc);
    XERR_OK_AB(stat);

    stat = VIEWS_MANAGER_GetViewReference(E_RESOURCE_USE_RELEASERS_VIEW_ID, &p_view_ref);
    XERR_OK_AB(stat);

    enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &tuner_trivial);
    stat = enable_stat;
    XERR_OK_AB(stat);

    /* consider only the jobs that are in assigned state */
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

            stat = JOB_GetType(p_job, &current_job_type);
            XERR_OK_AB(stat);

            /* We do not expect RELEASING job to be requesting assignment so log an ERROR if it happens */
            if (current_job == new_job_handle)
            {
                XDEBUG_ERROR_2(0u, "new_job [0x%lx] of type %d is also in releasing list",
                               current_job, current_job_type);
            }

            XDEBUG_HIGH_REPORT_2(0u, "job 0x%lx, type %d", current_job, current_job_type);

            switch(current_job_type)
            {
                case E_RCM_JOB_TYPE_RECORDING:
                case E_RCM_JOB_TYPE_REVIEW_BUFFER:
                    {
                        p_rec_job_list[*p_no_of_rec_jobs] = current_job;
                        ++(*p_no_of_rec_jobs);
                    }
                    break;

                default:
                    break;
            }
        }
    } while((num_returned > 0) && (is_dirty == XFALSE));


XDEBUG_EXIT_POINT;
    if(itr != XNULL)
    {
        OBC_View_ReleaseIterator(itr);
    }

    if(enable_stat == X_OK)
    {
        enable_stat = OBC_View_Disable(p_view_ref->view);
        stat = (enable_stat != X_OK) ? enable_stat : stat;
    }

    if(p_view_ref != XNULL)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    return stat;
}

PRVFUNC XSTATUS AP_INTL_CalculateNumRecServices(_in_ XRCM_JOB_HANDLE    new_job_handle,
                                                _in_ XRCM_JOB_HANDLE*   p_rec_job_list,
                                                _in_ int                no_of_rec_jobs,
                                                _out_ XLONG*            p_no_of_rec_services)
{
    XSTATUS         stat = X_OK;
    int             i;
    XBOOL           can_share;
    RCM_JOB*        p_job;
    RCM_JOB*        p_new_job;
    RCM_JOB_TYPE    new_job_type;

    XDEBUG_DEFINE_FUNC(AP_INTL_CalculateNumRecServices)

    *p_no_of_rec_services = 0;

    stat = JOBS_GetJobByHandle(new_job_handle, &p_new_job);
    XERR_OK_AB(stat);

    stat = JOB_GetType(p_new_job, &new_job_type);
    XERR_OK_AB(stat);

    if (new_job_type == E_RCM_JOB_TYPE_RECORDING ||
        new_job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
    {
        (*p_no_of_rec_services)++;
        XDEBUG_LOW_REPORT_2(0u, "Counting new rec job 0x%lx, *p_no_of_rec_services is %d",
                            new_job_handle, *p_no_of_rec_services);
    }

    for(i = 0; i < no_of_rec_jobs; i++)
    {
        int j;
        can_share = XFALSE;

        stat = JOBS_GetJobByHandle(p_rec_job_list[i], &p_job);
        XERR_OK_AB(stat);

        /* This rule counts overall maximum recordings mainly to ensure we do not try to use more than available
           recording devices so frontend not considered */

        /* Check if any already counted recording are same service */
        for(j = 0; (j < i) && (can_share == XFALSE); j++)
        {
            stat = JOBS_IsSameService(p_rec_job_list[j], p_rec_job_list[i], &can_share);
            XERR_OK_AB(stat);

            if (can_share == XTRUE)
            {
                XDEBUG_LOW_REPORT_2(0u, "rec[0x%lx] same service as already counted rec[0x%lx]",
                                    p_rec_job_list[i], p_rec_job_list[j]);
            }
        }

        /* Check if already counted new job is same service */
        if ((new_job_type == E_RCM_JOB_TYPE_RECORDING ||
             new_job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
            && (can_share == XFALSE))
        {
            stat = JOBS_IsSameService(new_job_handle, p_rec_job_list[i], &can_share);
            XERR_OK_AB(stat);

            if (can_share == XTRUE)
            {
                XDEBUG_LOW_REPORT_2(0u, "rec[0x%lx] same service as already counted new rec[0x%lx]",
                                    p_rec_job_list[i], new_job_handle);
            }
        }

        /* If recording not shared with Live then increment the tuner usage */
        if(can_share == XFALSE)
        {
            (*p_no_of_rec_services)++;
            XDEBUG_LOW_REPORT_2(0u, "After counting rec[0x%lx], *p_no_of_rec_services is %ld",
                                 p_rec_job_list[i], *p_no_of_rec_services);
        }
    }

XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS AP_INTL_PreAssignHook_IsMaxRecServicesLimit(
                        _in_    XRCM_JOB_HANDLE                 new_job_handle,
                        _out_   XBOOL                          *p_is_violated,
                        _out_   PRE_ASSIGN_RULE_VIOLATION      *p_conf_info)
/*!<
  \Description: Checks if performing the new job will require more than the number of available
                recording devices set (tschannel,remux,rasp,demux_output) specified by the config
                define XTVSER_CONFIG_MAX_RECORDING_SERVICES considering HOLDING jobs of TUNER.
                If we are crossing the limit, then we return *p_is_violated to XTRUE which makes
                assigner FAIL the assignment.
                NOTE: There is a post-assign hook AP_INTL_PostAssignHook_IsMaxRecServicesLimit
                which checks the same by considering HOLDING and RELEASING jobs.
                On platforms with no specific restriciton, XTVSER_CONFIG_MAX_RECORDING_SERVICES
                will not be defined and in that case we just skip this check.
  \Parameters:
      \- new_job_handle : Handle of the new job.
      \- p_is_violated  : True if the XTVSER_CONFIG_MAX_RECORDING_SERVICES limit is crossed
      \- p_conf_info    : Contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(AP_INTL_PreAssignHook_IsMaxRecServicesLimit)

    XSTATUS                         stat = X_OK;
    RCM_JOB                        *p_job;
    XRCM_JOB_HANDLE                 rec_job_list[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
    MONITORED_JOB_SET               live_job_set;
    int                             no_of_rec_jobs = 0;
    XLONG                           no_of_rec_services = 0;
    JOB_REQUIREMENT                 job_requirement;
    RCM_RESOURCE_USES_ASSIGNMENT   *p_resource = XNULL;

    RCM_RESOURCE_IDENTIFIER         any_tuner_id =
    {
        F_RCM_RESOURCE_TYPE_TUNER,
        RCM_HOST_ID_ILLEGAL,
        RCM_RESOURCE_INSTANCE_ID_ILLEGAL
    };

    *p_is_violated = XFALSE;

    stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = JOB_GetRequirement(p_job, &job_requirement);
    XERR_OK_AB(stat);

    if (job_requirement.num_configs > 0)
    {
        XDEBUG_ASSERT(job_requirement.num_configs == 1);

        /* Check if tuner is part of the job's requirement */
        stat = RESOURCES_SET_FindResource(&(job_requirement.configs[0].resources),
                                          &any_tuner_id, &p_resource);
        XERR_OK_AB(stat);
    }

    if (p_resource == NULL)
    {
        XDEBUG_LOW_REPORT_1(0u, "No tuner resource required for new job 0x%lx", new_job_handle);
        return (stat);
    }
    else if (p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL
             &&  (p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED
                 || p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
            )
    {
        XDEBUG_LOW_REPORT_1(0u, "Requesting job[0x%08X] already holds tuner", new_job_handle);
        return (stat);
    }

    stat = AP_INTL_GetCurrentLiveAndRecordingJobs(new_job_handle,
                                                  XTRUE /* include RB in REC list */,
                                                  &live_job_set,
                                                  &rec_job_list[0], &no_of_rec_jobs);
    XERR_CHECK_RAISE_S((stat != XSTATUS_PARAM_ERROR), stat, X_OK);

    XDEBUG_LOW_REPORT_2(0u, "nLiveJobs[%d], nRecAndRBJobs[%d]", live_job_set.num_jobs, no_of_rec_jobs);

    stat = AP_INTL_CalculateNumRecServices(new_job_handle, &rec_job_list[0],
                                           no_of_rec_jobs, &no_of_rec_services);
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_2(0u, "no_of_rec_services[%ld], max_allowed[%ld]",
                        no_of_rec_services, XTVSER_CONFIG_MAX_RECORDING_SERVICES);

    if (no_of_rec_services > XTVSER_CONFIG_MAX_RECORDING_SERVICES)
    {
        *p_is_violated = XTRUE;
        p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_SR;
        XDEBUG_LOW_REPORT_1(0u, "IsMaxSR PreAssignHook violated rule id[%d]", E_AP_CONFLICT_SPECIAL_RULE_MAX_SR);
    }

XDEBUG_EXIT_POINT;
    stat = (stat == XSTATUS_PARAM_ERROR) ? X_OK : stat;
    XDEBUG_LOW_REPORT_1(0u, "EXIT: stat[%d]", stat);
    return stat;
}

PRVFUNC XSTATUS AP_INTL_PostAssignHook_IsMaxRecServicesLimit(
                        _in_    XRCM_JOB_HANDLE                 new_job_handle,
                        _in_    RM_CONFIGURATION_ASSIGNMENT    *p_assignment,
                        _out_   XBOOL                          *p_is_violated)
/*!<
  \Description: Checks if performing the new job will require more than the number of available
                recording devices set (tschannel,remux,rasp,demux_output) specified by the config
                define XTVSER_CONFIG_MAX_RECORDING_SERVICES considering both HOLDING and RELEASING
                jobs of TUNER Resource.
                If we are crossing the limit, then we return *p_is_violated to XTRUE which makes
                assigner move the job to PENDING until RELEASING jobs get RELEASED.
                NOTE: There is a pre-assign hook AP_INTL_PreAssignHook_IsMaxRecServicesLimit
                which checks the same without considering RELEASING jobs.
                On platforms with no specific restriciton, XTVSER_CONFIG_MAX_RECORDING_SERVICES
                will not be defined and in that case we just skip this check.
  \Parameters:
      \- new_job_handle : Handle of the new job.
      \- p_assignment   : assignment decided by the assigner algorithm
      \- p_is_violated  : True if the XTVSER_CONFIG_MAX_RECORDING_SERVICES limit is crossed
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(AP_INTL_PostAssignHook_IsMaxRecServicesLimit)

    XSTATUS                         stat = X_OK;
    RCM_JOB                        *p_job;
    XRCM_JOB_HANDLE                 rec_job_list[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
    MONITORED_JOB_SET               live_job_set;
    int                             no_of_rec_jobs = 0;
    XLONG                           no_of_rec_services = 0;
    JOB_REQUIREMENT                 job_requirement;
    RCM_RESOURCE_USES_ASSIGNMENT   *p_resource = XNULL;

    RCM_RESOURCE_IDENTIFIER         any_tuner_id =
    {
        F_RCM_RESOURCE_TYPE_TUNER,
        RCM_HOST_ID_ILLEGAL,
        RCM_RESOURCE_INSTANCE_ID_ILLEGAL
    };

    *p_is_violated = XFALSE;

    stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = JOB_GetRequirement(p_job, &job_requirement);
    XERR_OK_AB(stat);

    if (job_requirement.num_configs > 0)
    {
        XDEBUG_ASSERT(job_requirement.num_configs == 1);

        /* Check if tuner is part of the job's requirement */
        stat = RESOURCES_SET_FindResource(&(job_requirement.configs[0].resources),
                                          &any_tuner_id, &p_resource);
        XERR_OK_AB(stat);
    }

    if (p_resource == NULL)
    {
        XDEBUG_LOW_REPORT_1(0u, "No tuner resource required for new job 0x%lx", new_job_handle);
        return (stat);
    }
    else if (p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL
             &&  (p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED
                 || p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
            )
    {
        XDEBUG_LOW_REPORT_1(0u, "Requesting job[0x%08X] already holds tuner", new_job_handle);
        return (stat);
    }

    stat = AP_INTL_GetCurrentLiveAndRecordingJobs(new_job_handle,
                                                  XTRUE /* include RB in REC list */,
                                                  &live_job_set,
                                                  &rec_job_list[0], &no_of_rec_jobs);
    XERR_CHECK_RAISE_S((stat != XSTATUS_PARAM_ERROR), stat, X_OK);

    XDEBUG_LOW_REPORT_2(0u, "nLiveJobs[%d], nRecAndRBJobs[%d]", live_job_set.num_jobs, no_of_rec_jobs);

    stat = AP_INTL_GetReleasingRecordJobs(new_job_handle, &rec_job_list[0],
                                          &no_of_rec_jobs);
    XERR_OK_AB(stat);
    XDEBUG_LOW_REPORT_1(0u, "Including RELEASING, nRecAndRBJobs[%d]", no_of_rec_jobs);

    stat = AP_INTL_CalculateNumRecServices(new_job_handle, &rec_job_list[0],
                                           no_of_rec_jobs, &no_of_rec_services);
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_2(0u, "no_of_rec_services[%ld], max_allowed[%ld]",
                        no_of_rec_services, XTVSER_CONFIG_MAX_RECORDING_SERVICES);

    if (no_of_rec_services > XTVSER_CONFIG_MAX_RECORDING_SERVICES)
    {
        *p_is_violated = XTRUE;
        XDEBUG_LOW_REPORT_1(0u, "IsMaxSR PostAssignHook violated, new job [0x%lx] will be PENDING",
                            new_job_handle);
    }

XDEBUG_EXIT_POINT;
    stat = (stat == XSTATUS_PARAM_ERROR) ? X_OK : stat;
    XDEBUG_LOW_REPORT_1(0u, "EXIT: stat[%d]", stat);
    return stat;
}
#endif /* defined(XTVSER_LDAI_TUNER_SHARING) && defined(XTVSER_CONFIG_MAX_RECORDING_SERVICES) */

#ifdef FEATURE_DEDICATED_TUNER_FOR_XPUSH
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AP_INTL_IsMaxPVODRestriction (_in_  XRCM_JOB_HANDLE                 new_job_handle,
                                              _out_ XBOOL                           *is_violated,
                                              _out_ PRE_ASSIGN_RULE_VIOLATION       *p_conf_info)
/*!<
  \Description: Checks if the current job's resource allocation goes on to succeed
   would fail max PVOD rule
  pvod restriction
  \Parameters:
      \- new_job_handle : Handle of the new job.
      \- is_violated : True if the system is in channel change.
      \- p_conf_info : Contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(AP_INTL_IsMaxPVODRestriction)
    XSTATUS                         stat = X_OK;
    /* status variables for OBC access cleanup, init to error */
    XSTATUS                         enable_stat = X_ERROR;
    RCM_JOB                         *p_job;
    OBC                             obc;
    RCM_JOB_TYPE                    new_job_type;
    VIEW_REFERENCE                  *p_view_ref = XNULL;
    OBC_READ_ITERATOR               itr = XNULL;
    XBOOL                           is_dirty = XFALSE;
    int                             num_returned = 0;
    int                             num_of_sr;
    XRCM_JOB_HANDLE                 current_job = XRCM_JOB_HANDLE_ILLEGAL;
    RCM_JOB_TYPE                    current_job_type;
    int                             num_of_pvod;
    int                             num_of_enabled_tuners;
    int                             num_holding_rec =0;
    XFRONTEND_TYPE                  new_job_fe_type;
    XBOOL                           is_PVOD = XFALSE;
    /* data for the view on all tuner (logical) holders */
    RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;

    /* Safe init */
    *is_violated = XFALSE;
    p_conf_info->num_of_jobs = 0;
    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

    stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = JOB_GetType(p_job, &new_job_type);
    XERR_OK_AB(stat);

    if((new_job_type==E_RCM_JOB_TYPE_LIVE) || (new_job_type==E_RCM_JOB_TYPE_REVIEW_BUFFER))
    {
        /* As per the requirement restriction on STB use cases applicable only when new job type is recording for this api */
        return stat;
    }

    /* Get number of SR to be supported */
    stat = RCM_PROJ_GetNumOfSR(&num_of_sr);
    XERR_OK_AB(stat);

    if ((new_job_type == E_RCM_JOB_TYPE_RECORDING) && (num_of_sr > CLIENT_MAX_LINEAR_SR ))
    {
        is_PVOD = RECORDING_JOB_IsPVOD(p_job);
        if(is_PVOD == XTRUE)
        {
            XDEBUG_LOW_REPORT_0(0u, " is_PVOD == XTRUE ");

            /* Get number of PVOD to be supported */
            num_of_pvod = XTVSER_DEDICATED_TUNER_FOR_XPUSH;
            XDEBUG_LOW_REPORT_1 (0u, "num_of_pvod:%d", num_of_pvod);

            /* Get number of tuners enabled */
            stat = RCM_PROJ_GetNumEnabledTuners ( &num_of_enabled_tuners );
            XERR_OK_AB(stat);

            XDEBUG_LOW_REPORT_1 (0u, "num_of_enabled_tuners:%d", num_of_enabled_tuners );

            /* Only when number of enabled tuners is greater than number of pvod to support this prehook should be validated */
            /* It is not possible to have num_of_enabled_tuners < num_of_pvod*/
            /* In case both are equal then SR rule need not be checked */
            if ( num_of_enabled_tuners >  num_of_pvod )
            {
                stat = JOB_GetFrontEndType ( p_job, &new_job_fe_type );
                XERR_OK_AB(stat);

                /* Get all the jobs that are assigned with tuner */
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

                /* consider only the jobs that are in assigned state */
                stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter,  &itr);
                XERR_OK_AB(stat);

                do
                {
                    stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
                    XERR_OK_AB(stat);
                    /*this is added because when we create the 2nd context jobs in assigned
                    state, it is asked assign the resource for the already assigned jobs
                    so need to reject that job*/
                    XJMP_GO(current_job != new_job_handle);
                    if(num_returned > 0)
                    {
                        stat = JOBS_GetJobByHandle(current_job, &p_job);
                        XERR_OK_AB(stat);

                        stat = JOB_GetType(p_job, &current_job_type);
                        XERR_OK_AB(stat);

                        switch(current_job_type)
                        {
                            case E_RCM_JOB_TYPE_RECORDING:
                            {
                                is_PVOD = RECORDING_JOB_IsPVOD(p_job);
                                if(is_PVOD == XTRUE)
                                {
                                    ++num_holding_rec;
                                }
                            }
                            break;
                            default:
                             break;
                        }
                    }
                }
                while ( (num_returned > 0) && (is_dirty == XFALSE) && (num_holding_rec < num_of_pvod) );

                if(num_holding_rec >= num_of_pvod )
                {
                    *is_violated = XTRUE;
                    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_PVOD;
                }
            }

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
        }
    }
    return stat;
}
#endif /* FEATURE_DEDICATED_TUNER_FOR_XPUSH */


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
					XBOOL is_same_destination;

					JOBS_IsSameAssociatedDisplay (live_job, current_job, &is_same_destination);

					if(is_same_destination == XTRUE)
					{
					*p_other = current_job;
					break;
				}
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
PRVFUNC XSTATUS IsAnyPvodLogicallyHoldingTuner(
	_out_		XBOOL			*p_isTunerAssignedToPvod)
	/*!<
	\Description: This function checks whether if any PVOD is currently holding a tuner.
	\Parameters:
	\- p_isTunerAssignedToPvod: XTRUE if at least one PVOD is currently holding a tuner. XFALSE - otherwise.
	\Returns: X_OK or X_ERROR.
	\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(IsAnyPvodLogicallyHoldingTuner)

	XSTATUS             stat = X_OK;
	XSTATUS             enable_stat = X_ERROR;
	OBC					obc = XNULL;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	XRCM_JOB_HANDLE     job_handle;
	int                 num_returned = 0;
	XBOOL               is_dirty;

	*p_isTunerAssignedToPvod = XFALSE;

	/* prepare a view of all active PVOD in ascending priority */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ACTIVE_PVOD_ID, &p_view_ref);
	XERR_OK_AB(stat);

	enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, XNULL);
	stat = enable_stat;
	XERR_OK_AB(stat);

	stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
	XERR_OK_GO(stat);

	stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
	XERR_OK_GO(stat);

	if (num_returned > 0)
	{
		*p_isTunerAssignedToPvod = XTRUE;
	}

	XDEBUG_EXIT_POINT;

	if (itr != XNULL) {
		stat = OBC_View_ReleaseIterator (itr);
	}

	if (enable_stat == X_OK) {
		stat = OBC_View_Disable(p_view_ref->view);
	}

	if (p_view_ref != XNULL) {
		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS TunerForPushFilterInstances(
	_in_		XRCM_JOB_HANDLE					job_handle,
	_in_out_    RM_RESOURCE_ASSIGNMENT_SET     *p_possible_assignment)
/*!<
\Description: This function checks if the best available tuner (first tuner in p_possible_assignment array) can be assigned to the job, according to
"3RD-tuner-for-push" requirements (The assumption is that p_possible_assignment array includes at least 1 possible instance).
See design doc in: http://doogle/worksitemp/link//V3/ILDMPRODUCTION1/C/D$149611/
\Parameters:
\- job_handle - the job that requires tuner assignment.
\- p_possible_assignment - list of tuner-instances that were found available for this job, by previous filtering.
(p_possible_assignment->num_resources is changed by this function).
\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(TunerForPushFilterInstances)

	XSTATUS								stat = X_OK;
	int									filtered_num = 0;
	RCM_JOB								*p_job;
	RCM_JOB_TYPE						job_type;
	XBOOL								isPvod = XFALSE;
	XBOOL								isTunerAssignedToPvod = XFALSE;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;

	XDEBUG_ASSERT(p_possible_assignment->num_resources > 0);

	XDEBUG_LOW_REPORT_2(0u, "Based on 3RD-tuner-for-push requirements, check if tuner %d is available for job 0x%x",
		p_possible_assignment->resource_assignment[0].resource.resource_identifier.instance_id, job_handle);

	/* If the job already logically holds this tuner, this tuner is available for it */
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetCurrentAssignment(p_job, &assignment);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_FindResource(&assignment,
		&(p_possible_assignment->resource_assignment[0].resource.resource_identifier), &p_resource);
	XERR_OK_AB(stat);

	if ((p_resource) && (p_resource->num_uses == 1) && (p_resource->use_assignments[0].resource_use.use_type ==
		E_RCM_USE_TYPE_TUNER_TRIVIAL) && ((p_resource->use_assignments[0].state ==
		E_RCM_USE_ASSIGNMENT_STATE_PENDING) || (p_resource->use_assignments[0].state ==
		E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)))
	{
		XDEBUG_LOW_REPORT_0(0u, "Job is already holding this tuner --> available");
		filtered_num = 1;
	}
	else {
		/* If one of the sharing method's bits in the assign-result is on, it means that this tuner is shared, and can be assigned */
		if (p_possible_assignment->resource_assignment[0].assign_result >= F_ASSIGN_METHOD_SHARING)
		{
			XDEBUG_LOW_REPORT_0(0u, "The tuner is shared --> available");
			filtered_num = 1;
		}
		else {
			/* If there is more than one tuner available - this tuner can be assigned
			(because there is still other free tuner for push - if needed) */
			if (p_possible_assignment->num_resources > 1)
			{
				XDEBUG_LOW_REPORT_0(0u, "There are currently more than one available tuner --> tuner is available");
				filtered_num = 1;
			}
			else {
				/* If the current job that requires resources is PVOD - the tuner can be assigned */
				stat = JOBS_GetJobByHandle(job_handle , &p_job);
				XERR_AB(stat==X_OK);

				stat = JOB_GetType(p_job, &job_type);
				XERR_OK_AB(stat);

				if ( job_type == E_RCM_JOB_TYPE_RECORDING )
				{
					isPvod = RECORDING_JOB_IsPVOD(p_job);
				}

				if (isPvod)
				{
					XDEBUG_LOW_REPORT_0(0u, "No other tuner is available, but the current job is PVOD --> tuner is available");
					filtered_num = 1;
				}
				else {
					/* check if there is currently an active pvod (using a tuner). if so - the tuner can be assigned */
					stat = IsAnyPvodLogicallyHoldingTuner(&isTunerAssignedToPvod);
					XERR_OK_AB(stat);

					if (isTunerAssignedToPvod) {
						XDEBUG_LOW_REPORT_0(0u, "Other tuner is currently assigned to some PVOD job --> tuner is available");
						filtered_num = 1;
					}
					else {
						XDEBUG_LOW_REPORT_0(0u, "Only one tuner is available but it should be saved for PVOD --> tuner is NOT available");
						filtered_num = 0;
					}
				}
			}
		}
	}

	p_possible_assignment->num_resources = filtered_num;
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
        XBOOL is_tuner_reserved_for_live = XFALSE;

        stat = RCM_PROJ_IsTunerReservedForLive(&is_tuner_reserved_for_live);
        if(stat != X_OK) {
            stat = X_OK;
            is_tuner_reserved_for_live = XFALSE;
        }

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
                    int   loop_state  = (int)p_res->use_assignments[use_idx].state;
                    XBOOL state_check = XFALSE;
#if defined (XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING) || defined (FEATURE_CONTEXT_SUPPORT) ||  defined (XTVSER_FEATURE_CSER_ENABLE)
                    /*for astro the problem faced was, in some cases in a system the jobs go to releasing and pending state,
                      in that case this assignment policy(max sr) should be violated for the new job to assign tuner resource,
                      this is the reason to consider pending jobs*/
                    /*for other projects to consider this fix, need to analyse*/
                    state_check = (loop_state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) || (loop_state == E_RCM_USE_ASSIGNMENT_STATE_PENDING);
#else
                    if(is_tuner_reserved_for_live){
                        state_check = (loop_state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) || (loop_state == E_RCM_USE_ASSIGNMENT_STATE_PENDING);
                    } else {
                        state_check = (loop_state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED);
                    }
#endif
                    if(state_check && (p_res->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER)) {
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

PRVFUNC XSTATUS AP_INTL_IsMaxSrRestrictionWithoutLive(_in_ XRCM_JOB_HANDLE new_job_handle,
                                                      _out_ XBOOL *p_is_violated,
                                                      _out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info)
{
    XDEBUG_DEFINE_FUNC(AP_INTL_IsMaxSrRestrictionWithoutLive)
    XSTATUS						stat = X_OK;
    /* status variables for OBC access cleanup, init to error */
    XSTATUS							enable_stat = X_ERROR;
    RCM_JOB							*p_job;
    OBC								obc;
    RCM_JOB_TYPE					new_job_type;
     VIEW_REFERENCE					*p_view_ref = XNULL;
    OBC_READ_ITERATOR 			itr = XNULL;
    XBOOL 						is_dirty = XFALSE;
    int								num_returned = 0;
    XRCM_JOB_HANDLE					current_job = XRCM_JOB_HANDLE_ILLEGAL;
    RCM_JOB_TYPE					current_job_type;
    int							num_of_sr;
    int								num_of_sr_for_fe;
    int							num_of_enabled_tuners;
    XRCM_JOB_HANDLE					log_holding_arr[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
    XRCM_JOB_HANDLE					live_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    int								num_holding_rec =0;
    XFRONTEND_TYPE 				new_job_fe_type;
    XFRONTEND_TYPE 				current_job_fe_type;
    XLONG 							num_of_tuners_used_in_fe[XLAST_FRONTEND];
    XLONG 						num_of_tuners_used;
    XLONG 						i = 0;
    XBOOL 						can_share = XFALSE;
    XBOOL 						live_share_tuner = XFALSE;
    /* data for the view on all tuner (logical) holders */
    RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;
	 XBOOL is_cser_job;

    JOB_REQUIREMENT						job_requirement;
    RCM_RESOURCE_USES_ASSIGNMENT		*p_resource =	XNULL;
    RCM_RESOURCE_IDENTIFIER any_tuner_id = {
    F_RCM_RESOURCE_TYPE_TUNER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL};
    XBOOL           is_tuner_reserved_for_live = XFALSE;

    /* Safe init */
    *p_is_violated = XFALSE;
    p_conf_info->num_of_jobs = 0;
    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

    stat = RCM_PROJ_IsTunerReservedForLive(&is_tuner_reserved_for_live);
    if(stat != X_OK) {
        stat = X_OK;
        is_tuner_reserved_for_live = XFALSE;
    }

    if(!is_tuner_reserved_for_live){
        return stat;
    }

    stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = JOB_GetType(p_job, &new_job_type);
    XERR_OK_AB(stat);

    if (new_job_type == E_RCM_JOB_TYPE_LIVE)
    {
        return stat;
    }

#ifdef XTVSER_FEATURE_CSER_ENABLE
	 stat = AP_INTL_IsCSERJob (p_job, &is_cser_job);
 	 XERR_OK_AB(stat);

	 if(is_cser_job == XTRUE)
	 {
		 return stat;
	 }
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
     {
        XBOOL is_oirb_job;
        stat = AP_INTL_IsOperatorInitiatedRemoteBookingJob (p_job, &is_oirb_job);
        XERR_OK_AB(stat);

        if(is_oirb_job == XTRUE)
        {
            return stat;
        }
     }
#endif /*XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING*/


    stat = JOB_GetRequirement(p_job, &job_requirement);
    XERR_OK_AB(stat);

    if(job_requirement.num_configs > 0)
    {
        XDEBUG_ASSERT(job_requirement.num_configs == 1);

        /* Check if tuner is part of the job's requirement */
        p_resource = XNULL;
        stat = RESOURCES_SET_FindResource(&(job_requirement.configs[0].resources), &any_tuner_id, &p_resource);
        XERR_OK_AB(stat);
    }

    if (p_resource == NULL)
    {
        XDEBUG_LOW_REPORT_1(0u, "No tuner resource required for job 0x%x \n", new_job_handle);
        return (stat);
    }
    else if ( p_resource->use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL &&\
        ( p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED ||\
            p_resource->use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING ))
    {
        XDEBUG_LOW_REPORT_1(0u, "Requesting job[0x%08X] already holds tuner\n", new_job_handle);
        return (stat);
    }

	 XDEBUG_LOW_REPORT_0(0u, "[ENTER]\n");

    /* Get number of SR to be supported */
    stat = RCM_PROJ_GetNumOfSR ( &num_of_sr );
    XERR_OK_AB(stat);

    /* Get number of tuners enabled */
    stat = RCM_PROJ_GetNumEnabledTuners ( &num_of_enabled_tuners );
    XERR_OK_AB(stat);

    /* Only when number of enabled tuners is greater than number of SR to support this prehook should be validated */
    /* It is not possible to have num_of_enabled_tuners < num_of_sr*/
    /* In case both are equal then SR rule need not be checked */
    if ( num_of_enabled_tuners >	num_of_sr )
    {
        stat = JOB_GetType(p_job, &new_job_type);
        XERR_OK_AB(stat);

        if (new_job_type == E_RCM_JOB_TYPE_RECORDING)
        {
            stat = JOB_GetFrontEndType ( p_job, &new_job_fe_type );
            XERR_OK_AB(stat);

            num_of_tuners_used = 0;

            for ( ; i<XLAST_FRONTEND; i++ )
                num_of_tuners_used_in_fe[i] = 0;

            /* Get all the jobs that are assigned with tuner */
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

            /* consider only the jobs that are in assigned state */
            stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter,	&itr);
            XERR_OK_AB(stat);

            do
            {
                stat = OBC_Iterator_GetNext(itr, 1, &current_job, &num_returned, &is_dirty);
                XERR_OK_AB(stat);

                /*this is added because when we create the 2nd context jobs in assigned
                state, it is asked assign the resource for the already assigned jobs
                so need to reject that job*/

                XJMP_GO(current_job != new_job_handle);

                if(num_returned > 0)
                {
                    stat = JOBS_GetJobByHandle(current_job, &p_job);
                    XERR_OK_AB(stat);

                    stat = JOB_GetType(p_job, &current_job_type);
                    XERR_OK_AB(stat);

                    switch(current_job_type)
                    {
                        case E_RCM_JOB_TYPE_RECORDING:
                        {
#ifdef XTVSER_FEATURE_CSER_ENABLE
									XBOOL is_cser_booking;

									AP_INTL_IsCSERJob (p_job, &is_cser_booking);

									/*don't include the CSER booked event in the SR calculation*/
									if(is_cser_booking == XTRUE)
									{
										XDEBUG_LOW_REPORT_1(0u, "Skipped the CSER booked job[0x%08X]\n", current_job);
										break;
									}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
                             {
                                XBOOL is_oirb_job;
                                stat = AP_INTL_IsOperatorInitiatedRemoteBookingJob (p_job, &is_oirb_job);
                                XERR_OK_AB(stat);

                                if(is_oirb_job == XTRUE)
                                {
                                    XDEBUG_LOW_REPORT_1(0u, "Skipping Operator Initiated Remote Booking, job[0x%08X]\n", current_job);
                                    break;
                                }
                             }
#endif /* XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING */
                            log_holding_arr[num_holding_rec] = current_job;
                            ++num_holding_rec;

                            stat = JOB_GetFrontEndType ( p_job, &current_job_fe_type);
                            XERR_OK_AB(stat);

                            ++num_of_tuners_used_in_fe[current_job_fe_type];
                        }
                        break;

                        default:
                            break;
                    }
                }
            }
            while ( (num_returned > 0) && (is_dirty == XFALSE) );

            for ( i=0 ; i<XLAST_FRONTEND; i++ )
            {
                if ( num_of_tuners_used_in_fe[i] != 0 )
                {
                    num_of_tuners_used += num_of_tuners_used_in_fe[i];
                }
            }

            XDEBUG_LOW_REPORT_2(0u, "Number of tuners used %d num_of_enabled_tuners %d\n",
                                num_of_tuners_used, num_of_enabled_tuners);

            /* Now we have number of tuners used in each FE and total tuner usage */
            /* If the new job allocation succeeds check if the max sr rule fails */
            ++num_of_tuners_used;
            ++num_of_tuners_used_in_fe[new_job_fe_type];

            stat = RCM_PROJ_GetNumOfSROnFrontendType (new_job_fe_type, &num_of_sr_for_fe );
            XERR_OK_AB(stat);

            /* The below condition validates if the allocated tuner follows max fe SR rule */
            /* If it fails then it would be resolved as usual */
            if ( num_of_tuners_used_in_fe[new_job_fe_type] <= num_of_sr_for_fe )
            {
                /* This condition validates for max sr rule */
                if ( num_of_tuners_used > num_of_sr )
                {
                    *p_is_violated = XTRUE;
                    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_SR;
						  XDEBUG_LOW_REPORT_0(0u, "E_AP_CONFLICT_SPECIAL_RULE_MAX_SR Violated\n");
                    /* RCM_PATCHES : The set of the conflicted jobs is not updated, since
                    nobody is interested in it. */
                }
            }
            else
            {
                *p_is_violated = XTRUE;
                p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_SR;
					 XDEBUG_LOW_REPORT_0(0u, "E_AP_CONFLICT_SPECIAL_RULE_MAX_SR Violated\n");
                /* RCM_PATCHES : The set of the conflicted jobs is not updated, since
                nobody is interested in it. */
            }
        }
    }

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

	 XDEBUG_LOW_REPORT_1(0u, "[EXIT], status %d\n", stat);

    return stat;
}

#ifdef XTVSER_FEATURE_CSER_ENABLE

PRVFUNC XSTATUS AP_INTL_IsSecondCSERRecording(
												_in_	XRCM_JOB_HANDLE				new_job,
												_out_	XBOOL								*is_violated,
												_out_	PRE_ASSIGN_RULE_VIOLATION	*p_conf_info)
{
	XDEBUG_DEFINE_FUNC(AP_INTL_IsSecondCSERRecording)

	XSTATUS					stat = X_OK;
	int						i;
	XBOOL 					is_second_recording_on_channel = XFALSE;
	XBOOL 					is_new_in_holders = XFALSE;
	XBOOL 					keep_on = XTRUE;
	XBOOL 					local_is_second_rec;
	XBOOL 					is_dirty;
	int						num_returned;
	XRCM_JOB_HANDLE		current_job;
	RCM_JOB* 				p_job;
	XRCM_JOB_HANDLE		sharing_groups[MAX_SHARING_GROUPS];
	RCM_RESOURCE_USES_ASSIGNMENT tuner_trivial;
	OBC						obc;
	VIEW_REFERENCE*		p_view_ref = XNULL;
	OBC_READ_ITERATOR 	itr;
	XSTATUS					enable_stat = X_ERROR;
	XSTATUS					itr_stat = X_ERROR;
	XRCM_JOB_HANDLE		previous_rec_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB_PROPERTY_VALUE	prop_val;
	RCM_JOB_TYPE			req_job_type;
	XBOOL 					is_cser_job;

	*is_violated = XFALSE;
	p_conf_info->num_of_jobs = 0;
	p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &req_job_type);
	XERR_OK_AB(stat);

	if(req_job_type == E_RCM_JOB_TYPE_LIVE)
	{
		return stat;
	}

	if(req_job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

		if((prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) == 0)
		{
			return stat;
		}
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
			XRCM_JOB_HANDLE	local_previous_rec_job_hndl;
			RCM_JOB_PROPERTY_VALUE	prop_val;
			RCM_JOB_TYPE	req_job_type;

			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);
			XDEBUG_ASSERT(p_job);

			stat = JOB_GetType(p_job, &req_job_type);
			XERR_OK_AB(stat);

			if(req_job_type == E_RCM_JOB_TYPE_RECORDING)
			{
				stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
				XERR_OK_AB(stat);

				if((prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0)
			{
				stat = AP_INTL_CheckSecondRecRestrictionByJob(
																current_job,
																sharing_groups,
																&local_previous_rec_job_hndl,
																&local_is_second_rec);
				XERR_OK_AB(stat);

				if(local_is_second_rec == XTRUE)
				{
					is_second_recording_on_channel = XTRUE;
					previous_rec_job_hndl = local_previous_rec_job_hndl;
				}

				if(current_job == new_job)
				{
					is_new_in_holders = XTRUE;
					}
				}
			}
		}/* endif current_job is valid */
	}/* end while keep_on == XTRUE */

	if(is_second_recording_on_channel == XTRUE)
	{
		RCM_JOB_PROPERTY_VALUE	rec_prop_val;
		XUCHAR requesting_job_rec_state = E_RECORD_STATE_UNDEF;
		XUCHAR previous_recording_job_rec_state = E_RECORD_STATE_UNDEF;

		stat = JOBS_GetJobByHandle(new_job, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
		XERR_OK_AB(stat);

		requesting_job_rec_state = rec_prop_val.value.ucharVal;

		if(previous_rec_job_hndl != XRCM_JOB_HANDLE_ILLEGAL)
		{
			stat = JOBS_GetJobByHandle(previous_rec_job_hndl, &p_job);
			XERR_OK_AB(stat);
			stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &rec_prop_val);
			XERR_OK_AB(stat);

			previous_recording_job_rec_state = rec_prop_val.value.ucharVal;
		}
		/*first two conditions are applicable when the prehoook is called from coordinator context,
		third conditon is applicable when it is called from tuner immediate context(note: third condition could be removed
		because in is_max_sr restriction we are considering the pending jobs also so that rule will be vilated )*/
		/*just to explain why 3rd condition is added
		|--e1----|-----e2--|
		|---e3---|-----e4--| in this scenario from tic context while assigning e2 it should be violated so as to send
		stop instrucion for e1 to use the same tuner used by e1, assume the priority in the algorithm is in the order e1,e3,e4,e2*/
		if((requesting_job_rec_state == E_RECORD_STATE_SGT) ||
			(requesting_job_rec_state == E_RECORD_STATE_PRE_TUNE) ||
			(requesting_job_rec_state == E_RECORD_STATE_BODY &&
			previous_recording_job_rec_state >= E_RECORD_STATE_EGT))
		{
			*is_violated = XTRUE;
			p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_CSER;
		}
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

PRVFUNC XSTATUS AP_INTL_IsCSERJob(RCM_JOB *p_job, XBOOL* p_is_cser_job)
{
	XDEBUG_DEFINE_FUNC(AP_INTL_IsCSERJob)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_val;
	RCM_JOB_TYPE	req_job_type;

	*p_is_cser_job = XFALSE;

	stat = JOB_GetType(p_job, &req_job_type);
	XERR_OK_AB(stat);

	if(req_job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
		XERR_OK_AB(stat);

		if(prop_val.value.ulongVal == F_XBOOKING_TYPE_CSER)
		{
			XDEBUG_LOW_REPORT_0(0u, "job is cser booked");
			*p_is_cser_job = XTRUE;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

#endif /*XTVSER_FEATURE_CSER_ENABLE*/


#ifdef XTVSER_FEATURE_TBR_WITH_LIVE

PRVFUNC XSTATUS	IsLPViolated(_in_ XRCM_JOB_HANDLE	new_job_handle, _out_ XBOOL *p_is_violated)
{
	XDEBUG_DEFINE_FUNC(IsLPViolated)

	XSTATUS					stat = X_OK;
	XSTATUS					itr_stat = X_ERROR;
	XRCM_JOB_HANDLE			live_job;
	RCM_JOB					*p_job;
	OBC						obc;
    	VIEW_REFERENCE          *p_view_ref = XNULL;
	OBC_READ_ITERATOR		itr;
	XBOOL					is_dirty = XFALSE;
	int						num_returned = 0;
	RCM_JOB_PROPERTY_VALUE	prop_val;
	XBOOL							same_service_as_live = XFALSE;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	int res_idx = 0;
	int use_idx = 0;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_res;

	XDEBUG_ASSERT(p_is_violated);

	/* Safe init*/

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

                    stat = JOB_GetProp(p_job, E_LIVE_PROP_LIVE_PLAY_TYPE, PROP_USE_ILLEGAL, &prop_val);
                    XERR_OK_AB(stat);

                    if(E_RCM_LIVE_PLAY_TYPE_PAUSE_LIVE == (E_RCM_LIVE_PLAY_TYPE)prop_val.value.ulongVal)
                    {

				stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
				XERR_OK_AB(stat);

				/* iterate over all resource uses in assignment and check pending ones */
				/* loop for each resource in assignment */
				for(res_idx = 0 ; res_idx < job_assignment.num_assignments ; ++res_idx)
				{

					p_res = &(job_assignment.resource_assignments[res_idx]);
					if (p_res->resource_identifier.resource_type == F_RCM_RESOURCE_TYPE_TUNER)
					{

						/* loop for each use in resource */
						for(use_idx = 0 ; use_idx < p_res->num_uses ; ++use_idx)
						{
							XDEBUG_LOW_REPORT_2(0u,"live job 0x%x assignment state = %d\n",live_job,p_res->use_assignments[use_idx].state);
								/* check only uses not in releasing state */
							if(p_res->use_assignments[use_idx].state !=
								E_RCM_USE_ASSIGNMENT_STATE_RELEASING)
							{
				 				stat = JOBS_IsSameService(new_job_handle, live_job, &same_service_as_live);
								XERR_OK_AB(stat);
								if(XTRUE == same_service_as_live)
								{
									*p_is_violated = XTRUE;
									XDEBUG_LOW_REPORT_2(0u,"LP job 0x%x and TBR job 0x%x violate the TBR rule\n",live_job,new_job_handle);
									break;
								}
							}/* endif use is pending */
						}/* end loop for each use in resource */

					}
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

	return stat;

}
/*---------------------------------------------------------------------------*/
PRVFUNC	 XSTATUS	IsTBRExists(_out_  XRCM_JOB_HANDLE  *p_tbr_job_handle)
{
	XDEBUG_DEFINE_FUNC(IsTBRExists)

	XSTATUS					stat = X_OK;
   	VIEW_REFERENCE          	*p_view_ref = XNULL;
	OBC_READ_ITERATOR		itr = XNULL;
	XRCM_JOB_HANDLE		current_job = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					is_dirty = XFALSE;
	int						num_returned = 0;
	RCM_JOB					*p_job;
	OBC						obc;
	RCM_JOB_TYPE			job_type;
	XBOOL 					is_itr_job_tbr = XFALSE;


	XDEBUG_ASSERT(p_tbr_job_handle);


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
				if(E_RCM_JOB_TYPE_RECORDING == job_type)
				{
					stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_itr_job_tbr);
					XERR_OK_AB(stat);
					if(XTRUE == is_itr_job_tbr)
					{
						*p_tbr_job_handle = current_job;
						break;
					}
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

	return stat;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	IsRecRBJobViolated(
						  _in_		XRCM_JOB_HANDLE		new_job_handle,
						  _out_		XBOOL				*p_is_violated)
{
	XDEBUG_DEFINE_FUNC(IsRecRBJobViolated)

	XSTATUS					stat = X_OK;
   	VIEW_REFERENCE          	*p_view_ref = XNULL;
	OBC_READ_ITERATOR		itr = XNULL;
	XRCM_JOB_HANDLE		current_job = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					is_dirty = XFALSE;
	int						num_returned = 0;
	RCM_JOB					*p_job;
	OBC						obc;
	RCM_JOB_TYPE			job_type;
	XBOOL					is_new_job_tbr =XFALSE;
	XBOOL 					is_itr_job_tbr = XFALSE;
	XBOOL					is_same_service = XFALSE;

	*p_is_violated = XFALSE;

	stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if(E_RCM_JOB_TYPE_RECORDING == job_type)
	{
		stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_new_job_tbr);
		XERR_OK_AB(stat);
	}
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

		if((num_returned > 0 ) && (current_job != new_job_handle) )
		{
			stat = JOBS_GetJobByHandle(current_job, &p_job);
			XERR_OK_AB(stat);

			if(XTRUE == is_new_job_tbr)
			{
				stat = JOBS_IsSameService(new_job_handle, current_job, &is_same_service);
				XERR_OK_AB(stat);
				if(XTRUE == is_same_service)
				{
					*p_is_violated = XTRUE;
					XDEBUG_LOW_REPORT_3(0u, "Active Rec/RB job 0x%x and new job TBR 0x%x are %s on same service",current_job, new_job_handle, ((is_same_service == XTRUE)? "" : "NOT") );
					break;
				}
			}
			else
			{
				stat = JOB_GetType(p_job, &job_type);
				XERR_OK_AB(stat);

				if(E_RCM_JOB_TYPE_RECORDING == job_type)
				{
					stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MANUAL, PROP_USE_ILLEGAL, &is_itr_job_tbr);
					XERR_OK_AB(stat);
					if(XTRUE == is_itr_job_tbr)
					{
						stat = JOBS_IsSameService(new_job_handle, current_job, &is_same_service);
						XERR_OK_AB(stat);
						if(XTRUE == is_same_service)
						{
							*p_is_violated = XTRUE;
							XDEBUG_LOW_REPORT_3(0u, "TBR job 0x%x and new job EBR 0x%x are %s on same service",current_job, new_job_handle, ((is_same_service == XTRUE)? "" : "NOT") );
							break;
						}
					}
				}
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

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	GetLiveViewingHandles( _out_ XRCM_JOB_HANDLE *p_live_job_handle, _out_  XUSHORT *p_count)
{
	XDEBUG_DEFINE_FUNC(GetLiveViewingHandles)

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

	XDEBUG_ASSERT(p_live_job_handle);
	XDEBUG_ASSERT(p_count);


	/* Safe init*/
	*p_count = 0;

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
					*p_live_job_handle = live_job;
					p_live_job_handle++;
					(*p_count)++;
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
		*p_count = 0;
	}

	return stat;

}


/*---------------------------------------------------------------------------*/
PRVFUNC	 XSTATUS	IsRBExists(_out_  XRCM_JOB_HANDLE  *p_rb_job_handle)
{
	XDEBUG_DEFINE_FUNC(IsRBExists)

	XSTATUS					stat = X_OK;
   	VIEW_REFERENCE          	*p_view_ref = XNULL;
	OBC_READ_ITERATOR		itr = XNULL;
	XRCM_JOB_HANDLE		current_job = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					is_dirty = XFALSE;
	int						num_returned = 0;
	RCM_JOB					*p_job;
	OBC						obc;
	RCM_JOB_TYPE			job_type;

	XDEBUG_ASSERT(p_rb_job_handle);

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
				if(E_RCM_JOB_TYPE_REVIEW_BUFFER == job_type)
				{
					*p_rb_job_handle = current_job;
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

	return stat;

}


#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */

#ifdef XTVSER_FEATURE_FCZ
PRVFUNC XSTATUS AP_INTL_IsMaxLiveRestriction(_in_ XRCM_JOB_HANDLE new_job_handle,
                                                      _out_ XBOOL *p_is_violated,
                                                      _out_	PRE_ASSIGN_RULE_VIOLATION		*p_conf_info)
{
    XDEBUG_DEFINE_FUNC(AP_INTL_IsMaxLiveRestriction)
    XSTATUS						stat = X_OK;
 	RCM_JOB						*p_job;
	RCM_JOB						*p_current_job;
	RCM_JOB_TYPE				job_type;
	XRCM_JOB_HANDLE				current_job = XRCM_JOB_HANDLE_ILLEGAL;
	OBC							obc;
    VIEW_REFERENCE          	*p_view_ref = XNULL;
	OBC_READ_ITERATOR			itr;
	XSTATUS						itr_stat = X_ERROR;
	XBOOL						is_dirty = XFALSE;
	int							num_returned = 0;
	RCM_JOB_PROPERTY_VALUE		job_prop_val;
	E_RCM_LIVEJOB_TYPE			req_live_job_subtype = E_RCM_LIVEJOB_TYPE_UNDEF;
	E_RCM_LIVEJOB_TYPE			current_live_job_subtype = E_RCM_LIVEJOB_TYPE_UNDEF;

    /* Safe init */
    *p_is_violated = XFALSE;
    p_conf_info->num_of_jobs = 0;
    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

	stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
	XERR_OK_AB(stat);
	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type == E_RCM_JOB_TYPE_LIVE)
	{

		stat = JOB_GetProp(p_job, E_LIVE_PROP_LIVE_SUBTYPE, PROP_USE_ILLEGAL, &job_prop_val);
		XERR_OK_AB(stat);
		req_live_job_subtype = job_prop_val.value.ulongVal;
		XDEBUG_ASSERT(req_live_job_subtype != E_RCM_LIVEJOB_TYPE_UNDEF);

		XDEBUG_LOW_REPORT_2(0u,"Requesting Live Job [0x%x] subtype = %d",new_job_handle, req_live_job_subtype);
		/* Assignment policy check to be handled only for PIP and FCZ live jobs */
		if (req_live_job_subtype == E_RCM_LIVEJOB_TYPE_MAIN)
			return stat;

		stat = RCM_CONTEXT_GetCurrentOBC(&obc);
		XERR_OK_AB(stat);
		stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(stat);

		/* consider only the jobs that are in assigned state */
		itr_stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter,  &itr);
		stat = itr_stat;
		XERR_OK_AB(stat);

//		itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
//		XERR_OK_AB(stat);

		do {
			stat = OBC_Iterator_GetNext(
				itr, 1, &current_job, &num_returned, &is_dirty);
			XERR_OK_AB(stat);

			if(num_returned > 0)
			{
				stat = JOBS_GetJobByHandle(current_job, &p_current_job);
				XERR_OK_AB(stat);

				stat = JOB_GetProp(p_current_job, E_LIVE_PROP_LIVE_SUBTYPE, PROP_USE_ILLEGAL, &job_prop_val);
				XERR_OK_AB(stat);
				current_live_job_subtype = job_prop_val.value.ulongVal;
				XDEBUG_ASSERT(current_live_job_subtype != E_RCM_LIVEJOB_TYPE_UNDEF);

				switch(req_live_job_subtype)
				{
					case E_RCM_LIVEJOB_TYPE_PIP:
						if (current_live_job_subtype == E_RCM_LIVEJOB_TYPE_FCZ)
						{
							*p_is_violated = XTRUE;
							p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_PIP_FCZ;
							p_conf_info->num_of_jobs = 1;
							p_conf_info->jobs[0] = current_job;
							XDEBUG_LOW_REPORT_0(0u, "E_AP_CONFLICT_SPECIAL_RULE_PIP_FCZ Violated\n");
						}
						break;

					case E_RCM_LIVEJOB_TYPE_FCZ:
						if (current_live_job_subtype == E_RCM_LIVEJOB_TYPE_PIP)
						{
							*p_is_violated = XTRUE;
							p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_PIP_FCZ;
							p_conf_info->num_of_jobs = 0;
							XDEBUG_LOW_REPORT_0(0u, "Violated but NO CONFLICT\n");
						}
						break;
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

    if ( p_view_ref != XNULL ) {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }


	 XDEBUG_LOW_REPORT_1(0u, "[EXIT], status %d\n", stat);

	return stat;
}

#endif

#if (defined XTVSER_FEATURE_CSER_ENABLE) || (defined XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING)
#if (defined XTVSER_FEATURE_CSER_ENABLE)

PUBFUNC XSTATUS AP_SortJobs(_in_out_ XRCM_JOB_SET*  p_job_set)
/*!<
   \Description: Sorts given job set according to Tuner Conflict rules.
   Sort is in an descending order.
   \Parameters:
   \- p_job_set : Job set to sort.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AP_SortJobs)

	XSTATUS 			stat = X_OK;
	XRCM_JOB_HANDLE* p_temp_job_handle_list = &gs_job_hndl_list[0];
	XUSHORT temp_job_hndl_count = 0;
	int j,k;
	RCM_RESERVED_JOB_TYPE i;

	XDEBUG_ASSERT(p_job_set->actual_num_jobs >= 0);

	if(p_job_set->actual_num_jobs <= 0)
	{
		return stat;
	}

	qsort(p_job_set->p_jobs, p_job_set->actual_num_jobs, sizeof(XRCM_JOB_HANDLE), AP_INTL_QSORT_Comparator);

	for(i = 0; (i < E_RCM_RESERVED_JOB_TYPE_END) && (temp_job_hndl_count < p_job_set->actual_num_jobs); i++)
	{
		XUSHORT current_count = 0;
		XUSHORT reserved_count;
		stat = RCM_PROJ_Get_Reserved_Job_Count(i, &reserved_count);
		XERR_OK_AB(stat);

		for(k = 0; (k < p_job_set->actual_num_jobs) && (temp_job_hndl_count < p_job_set->actual_num_jobs); k++)
		{
			RCM_RESERVED_JOB_TYPE reserved_job_type;

			if (XRCM_JOB_HANDLE_ILLEGAL != p_job_set->p_jobs[k])
			{
				stat = AP_INTL_Get_Reserved_Job_Type(p_job_set->p_jobs[k], &reserved_job_type);
				XERR_OK_AB(stat);

				if(reserved_job_type == i)
				{
					current_count++;
					p_temp_job_handle_list[temp_job_hndl_count++] = p_job_set->p_jobs[k];
					p_job_set->p_jobs[k] = XRCM_JOB_HANDLE_ILLEGAL;
				}
			}

			if(current_count == reserved_count)
			{
				break;
			}
		}
	}

	for(j = 0; j < p_job_set->actual_num_jobs; j++)
	{
		if (XRCM_JOB_HANDLE_ILLEGAL != p_job_set->p_jobs[j])
		{
			p_temp_job_handle_list[temp_job_hndl_count++] = p_job_set->p_jobs[j];
		}
	}

	for(j = 0; j < p_job_set->actual_num_jobs; j++)
	{
		p_job_set->p_jobs[j] = p_temp_job_handle_list[j];
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		int i = stat;
	}
	
	return stat;
}

PRVFUNC XSTATUS AP_INTL_Get_Reserved_Job_Type(XRCM_JOB_HANDLE job_handle, RCM_RESERVED_JOB_TYPE * p_reserved_job_type)
{
	XDEBUG_DEFINE_FUNC(AP_INTL_Get_Job_Type)
	XSTATUS 			stat = X_OK;
	RCM_JOB 				*p_job;
	RCM_JOB_TYPE			job_type;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	*p_reserved_job_type = RCM_RESERVED_JOB_TYPE_ILLEGAL;

	switch(job_type)
	{
		case E_RCM_JOB_TYPE_LIVE:
		{
			*p_reserved_job_type = E_RCM_RESERVED_JOB_TYPE_LIVE;
		}
		break;

		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		{
			*p_reserved_job_type = E_RCM_RESERVED_JOB_TYPE_LIVE;
		}
		break;

		case E_RCM_JOB_TYPE_RECORDING:
		{
			RCM_JOB_PROPERTY_VALUE	prop_val;

			stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
			XERR_OK_AB(stat);
			
			if((prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0)
			{
				*p_reserved_job_type = E_RCM_RESERVED_JOB_TYPE_CSER;
			}
			else
			{
				*p_reserved_job_type = E_RCM_RESERVED_JOB_TYPE_REC;
			}
		}
		break;
		
		default:
			break;
	}

	XDEBUG_EXIT_POINT;
	if(stat != X_OK)
	{
		int i = stat;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int AP_INTL_QSORT_Comparator(	_in_ const void*	p_lhs_elem,
										_in_ const void*	p_rhs_elem)
/*!<
   \Description: Comparator wrapper used by qsort
   \Parameters:
   \- p_lhs_elem : See qsort
   \- p_rhs_elem : See qsort
   \Returns: result > 0 is p_lhs_elem is bigger then p_rhs_elem
   result < 0 if p_rhs_elem is bigger then p_lhs_elem
   result == 0 if p_rhs_elem == p_lhs_elem.
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AP_INTL_QSORT_Comparator) XSTATUS stat = X_OK;

	RCM_JOB			*p_lhs_job		= XNULL;
	RCM_JOB			*p_rhs_job		= XNULL;
	XRCM_JOB_HANDLE *p_lhs_handle	= (XRCM_JOB_HANDLE *) p_lhs_elem;
	XRCM_JOB_HANDLE *p_rhs_handle	= (XRCM_JOB_HANDLE *) p_rhs_elem;

	int				result = 0;

	stat = JOBS_GetJobByHandle(*p_lhs_handle, &p_lhs_job);
	XDEBUG_ASSERT(stat == X_OK);
	stat = JOBS_GetJobByHandle(*p_rhs_handle, &p_rhs_job);
	XDEBUG_ASSERT(stat == X_OK);

	stat = CP_CompareJobs(p_lhs_job, p_rhs_job, E_CP_COMPARISON_TYPE_TUNER_IMM, &result);
	XDEBUG_ASSERT(stat == X_OK);

	USE_STAT(stat)     /* avoid warning in non-debug version */

	/* Reverse result sign for Descending order sort */
	return(result * -1);
}

#else /* XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING */

PUBFUNC XSTATUS AP_SortJobs(_in_out_ XRCM_JOB_SET*  p_job_set)
/*!<
   \Description: Sorts given jobs set in descending order according to tuner conflict rules.
   \Parameters:
   \- p_job_set : Job set to sort.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(AP_SortJobs)

    XSTATUS                stat = X_OK;
    XRCM_JOB_HANDLE*       p_job_handle_list = &gs_job_hndl_list[0];
    XUSHORT                job_hndl_count = 0;
    int                    job_index,actual_num_jobs;
    RCM_RESERVED_JOB_TYPE  job_type;

    if(p_job_set->actual_num_jobs > 0)
    {
        actual_num_jobs = p_job_set->actual_num_jobs;
        qsort(p_job_set->p_jobs, actual_num_jobs , sizeof(XRCM_JOB_HANDLE), AP_INTL_CompareJobs);

        for(job_type = E_RCM_RESERVED_JOB_TYPE_LIVE; ( (job_type < E_RCM_RESERVED_JOB_TYPE_END)
                                                        && (job_hndl_count < actual_num_jobs)); job_type++ )
        {
            XUSHORT job_count = 0;
            XUSHORT reserved_job_count = 0;
            stat = RCM_PROJ_Get_Reserved_Job_Count(job_type, &reserved_job_count);
            XERR_OK_AB(stat);

            for(job_index = 0; (job_index < actual_num_jobs) && (job_hndl_count < actual_num_jobs); job_index++)
            {
                RCM_RESERVED_JOB_TYPE reserved_job_type = E_RCM_RESERVED_JOB_TYPE_END;

                if (XRCM_JOB_HANDLE_ILLEGAL != p_job_set->p_jobs[job_index])
                {
                    stat = AP_INTL_getJobType(p_job_set->p_jobs[job_index], &reserved_job_type);
                    XERR_OK_AB(stat);

                    if(reserved_job_type == job_type)
                    {
                        job_count++;
                        p_job_handle_list[job_hndl_count++] = p_job_set->p_jobs[job_index];
                        p_job_set->p_jobs[job_index] = XRCM_JOB_HANDLE_ILLEGAL;
                    }
                }
                if(job_count == reserved_job_count)
                {
                    break;
                }
            }
        }

        for(job_index = 0; (job_hndl_count < actual_num_jobs && job_index < actual_num_jobs); job_index++)
        {
            if (XRCM_JOB_HANDLE_ILLEGAL != p_job_set->p_jobs[job_index])
            {
                p_job_handle_list[job_hndl_count++] = p_job_set->p_jobs[job_index];
            }
        }

        for(job_index = 0; job_index < actual_num_jobs; job_index++)
        {
            p_job_set->p_jobs[job_index] = p_job_handle_list[job_index];
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
#endif /*XTVSER_FEATURE_CSER_ENABLE | XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING*/

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING

PRVFUNC XSTATUS AP_INTL_IsMaxOperatorInitiatedRemoteBookingRestriction (_in_  XRCM_JOB_HANDLE                 new_job_handle,
                                                                     _out_ XBOOL                           *p_is_violated,
                                                                     _out_ PRE_ASSIGN_RULE_VIOLATION       *p_conf_info)
/*!<
  \Description: Checks if the current job's resource allocation is not violated
   according to reserved tuner allocation for operator initiated remote booking.
  \Parameters:
      \- new_job_handle : Handle of the new job.
      \- is_violated : True if the system is in channel change.
      \- p_conf_info : Contains information about the conflict.
  \Returns: X_OK when no problems occured, X_ERROR otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(AP_INTL_IsMaxOperatorInitiatedRemoteBookingRestriction)
    XSTATUS                         stat = X_OK;
    XSTATUS                         enable_stat = X_ERROR;
    RCM_JOB                         *p_job;
    OBC                             obc;
    VIEW_REFERENCE                  *p_view_ref = XNULL;
    OBC_READ_ITERATOR               itr = XNULL;
    XBOOL                           is_dirty = XFALSE;
    int                             has_more_elements = 0;
    int                             num_of_sr;
    XRCM_JOB_HANDLE                 current_job = XRCM_JOB_HANDLE_ILLEGAL;
    int                             num_of_enabled_tuners;
    int                             num_holding_rec =0;
    RCM_RESOURCE_USES_ASSIGNMENT    tuner_trivial;
    XBOOL                           is_oirb_job;

    /* Safe init */
    *p_is_violated = XFALSE;
    p_conf_info->num_of_jobs = 0;
    p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_NONE;

    stat = JOBS_GetJobByHandle(new_job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = AP_INTL_IsOperatorInitiatedRemoteBookingJob (p_job, &is_oirb_job);
    XERR_OK_AB(stat);

    if(is_oirb_job != XTRUE)
    {
        return stat;
    }

    /* Get number of SR to be supported */
    stat = RCM_PROJ_GetNumOfSR(&num_of_sr);
    XERR_OK_AB(stat);

    /* Get number of tuners enabled */
    stat = RCM_PROJ_GetNumEnabledTuners ( &num_of_enabled_tuners );
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1 (0u, "No of enabled tuners:%d", num_of_enabled_tuners );

    if (num_of_enabled_tuners >  MAX_SR_OPERATOR_INITIATED_REMOTE_BOOKING)
    {
        /* Only when number of enabled tuners is greater than number of pvod to support this prehook should be validated */
        /* It is not possible to have num_of_enabled_tuners < num of operator initiated remote booking tuners */
        /* In case both are equal then SR rule need not be checked */
        /* Get all the jobs that are assigned with tuner */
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

        /* consider only the jobs that are in assigned state */
        stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view, XNULL, AssignedJobsFilter,  &itr);
        XERR_OK_AB(stat);

        do
        {
            stat = OBC_Iterator_GetNext(itr, 1, &current_job, &has_more_elements, &is_dirty);
            XERR_OK_AB(stat);
            /*this is added because when we create the 2nd context jobs in assigned
            state, it is asked assign the resource for the already assigned jobs
            so need to reject that job*/
            XJMP_GO(current_job != new_job_handle);

            if(has_more_elements > OBC_ITERATOR_NO_MORE_ELEMENTS)
            {
                stat = JOBS_GetJobByHandle(current_job, &p_job);
                XERR_OK_AB(stat);

                is_oirb_job = XFALSE;
                stat = AP_INTL_IsOperatorInitiatedRemoteBookingJob (p_job, &is_oirb_job);
                XERR_OK_AB(stat);

                if(is_oirb_job == XTRUE)
                {
                    ++num_holding_rec;
                }
            }
        }        while ( (has_more_elements > OBC_ITERATOR_NO_MORE_ELEMENTS)
            && (is_dirty == XFALSE) && (num_holding_rec < MAX_SR_OPERATOR_INITIATED_REMOTE_BOOKING) );
    }

    if(num_holding_rec >= MAX_SR_OPERATOR_INITIATED_REMOTE_BOOKING )
    {
        *p_is_violated = XTRUE;
        p_conf_info->rule_id = E_AP_CONFLICT_SPECIAL_RULE_MAX_OPERATOR_INITIATED_REMOTE_BOOKING;
    }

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

PRVFUNC XSTATUS AP_INTL_getJobType(XRCM_JOB_HANDLE job_handle, RCM_RESERVED_JOB_TYPE * p_reserved_job_type)
{
    XDEBUG_DEFINE_FUNC(AP_INTL_getJobType)
    XSTATUS       stat     = X_OK;
    RCM_JOB       *p_job   = NULL;
    RCM_JOB_TYPE  job_type = E_RCM_JOB_TYPE_UNDEF;

    stat = JOBS_GetJobByHandle(job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);

    *p_reserved_job_type = RCM_RESERVED_JOB_TYPE_ILLEGAL;

    switch(job_type)
    {
        case E_RCM_JOB_TYPE_LIVE:
        case E_RCM_JOB_TYPE_REVIEW_BUFFER:
        {
            *p_reserved_job_type = E_RCM_RESERVED_JOB_TYPE_LIVE;
        }
        break;
        case E_RCM_JOB_TYPE_RECORDING:
        {
            RCM_JOB_PROPERTY_VALUE prop_val;
            stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
            XERR_OK_AB(stat);

            if((prop_val.value.ulongVal & F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED) == F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED)
            {
                *p_reserved_job_type = E_RCM_RESERVED_JOB_TYPE_OIRB;
            }
            else
            {
                *p_reserved_job_type = E_RCM_RESERVED_JOB_TYPE_REC;
            }
        }
        break;

        default:
        break;
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int AP_INTL_CompareJobs(_in_ const void* p_lhs_elem, _in_ const void* p_rhs_elem)
/*!<
   \Description: Comparator wrapper used by qsort
   \Parameters:
   \- p_lhs_elem : Job handle to compare.
   \- p_rhs_elem : Job handle to compare with.
   \Returns: result > 0 is p_lhs_elem is bigger then p_rhs_elem
   result < 0 if p_rhs_elem is bigger then p_lhs_elem
   result == 0 if p_rhs_elem == p_lhs_elem.
 \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(AP_INTL_CompareJobs)

    XSTATUS         stat = X_OK;

    RCM_JOB         *p_lhs_job = XNULL;
    RCM_JOB         *p_rhs_job = XNULL;
    XRCM_JOB_HANDLE *p_lhs_handle = (XRCM_JOB_HANDLE *) p_lhs_elem;
    XRCM_JOB_HANDLE *p_rhs_handle = (XRCM_JOB_HANDLE *) p_rhs_elem;

    int result = 0;

    stat = JOBS_GetJobByHandle(*p_lhs_handle, &p_lhs_job);
    XDEBUG_ASSERT(stat == X_OK);
    stat = JOBS_GetJobByHandle(*p_rhs_handle, &p_rhs_job);
    XDEBUG_ASSERT(stat == X_OK);

    stat = CP_CompareJobs(p_lhs_job, p_rhs_job, E_CP_COMPARISON_TYPE_TUNER_IMM, &result);
    XDEBUG_ASSERT(stat == X_OK);

    USE_STAT(stat)     /* avoid warning in non-debug version */

    /* Reverse result sign for Descending order sort */
    return(result * -1);
}

PRVFUNC XSTATUS AP_INTL_IsOperatorInitiatedRemoteBookingJob(RCM_JOB *p_job, XBOOL* p_is_oirb_job)
{
    XDEBUG_DEFINE_FUNC(AP_INTL_IsCSERJob)

    XSTATUS                 stat = X_OK;
    RCM_JOB_PROPERTY_VALUE  prop_val = {0};
    RCM_JOB_TYPE            job_type = E_RCM_JOB_TYPE_UNDEF;
    *p_is_oirb_job = XFALSE;

    stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);

    if(job_type == E_RCM_JOB_TYPE_RECORDING)
    {
        stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
        XERR_OK_AB(stat);

        if((prop_val.value.ulongVal & F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED) == F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED)
        {
            XDEBUG_LOW_REPORT_0(0u, "job is operator initiated remote booking");
            *p_is_oirb_job = XTRUE;
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

#endif /* XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING */
