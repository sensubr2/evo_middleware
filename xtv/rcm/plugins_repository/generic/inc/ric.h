#ifndef __RIC_H__
#define __RIC_H__

/*This file for the main resource immediate conflict*/

#include "rcm_common.h"
#include "rcm_proj_defs.h"
#include "conflict_private.h"
#include "xtv1_037.h"
#include "views_manager.h"
#include "rm_api.h"
#include "ria.h"

typedef enum _E_RIC_STATE
{
    E_RIC_STATE_UNDEF               = 0,

	/* The conflict can be referenced by external resolver, and the conflict
	   situation still exists */
    E_RIC_STATE_REFERENCED_EXISTS,

	/* The conflict can be referenced by external resolver, the conflict
	   situation still exists and the monitored job is not protected anymore. */
    E_RIC_STATE_REFERENCED_MONITORED,

	/* The conflict can NOT be referenced by external resolver, the conflict
	   is still monitored by RCM in case the conflict situation will end.
	   The conflict situation still exists and the monitored job is not protected anymore. */
    E_RIC_STATE_MONITORED,

	/* The conflcit can be referenced by external resolver, the user cancelled the live
	   so it is not protected by RCM any more.*/
    E_RIC_STATE_REFERENCED_RESOLVED,

	/* The conflict is not valid anymore */
    E_RIC_STATE_TERMINATED,

    E_RIC_STATE_LAST
} E_RIC_STATE;

/* Possible inputs fro tuner conflict state machine */
typedef enum _E_RIC_INP
{
    E_RIC_INP_NULL                      = 0,
    E_RIC_INP_NO_CONFLICT,
    E_RIC_INP_CONFLICT_DETECTED,
    E_RIC_INP_LIVE_TERM,
    E_RIC_INP_CONFLICT_SITUATION_ENDED,
    E_RIC_INP_LIVE_CANCELLED,
    E_RIC_INP_RELEASE_HANDLE,
    E_RIC_INP_LAST
} E_RIC_INP;

typedef enum _E_RIC_ACTION
{
    E_RIC_ACTION_UNDEF                                                  = 0,
    E_RIC_ACTION_SEND_RESOLVED_NOTIFICATION,
    E_RIC_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED,
    E_RIC_ACTION_UNBOOST_REPROTECT_MONITORED,
    E_RIC_ACTION_REPROTECT_MONITORED_JOB,
    E_RIC_ACTION_LAST
} E_RIC_ACTION;


typedef struct _ResImmConfResolution_t
{
    SESSION_RESOLUTION_INSTRUCTION  res_instruction_list[MAX_JOBS_IN_RIC_RESOLUTION];
    XBOOL                           is_occupied;
} ResImmConfResolution_t;

typedef struct _ResImmConfInst_t
{
    XRCM_JOB_HANDLE         job_in_assign;
    RCM_JOB_TYPE            job_in_assign_type;
    ImmAlgorithmContext*    p_imm_algo_context;
    XRCM_JOB_HANDLE         old_live_job_hndl;
    XBOOL                   same_service_with_live;
    XRCM_JOB_HANDLE         prev_live_in_channel_change;
    CONFLICT_INFO           external_info;
    XBOOL                   res_denied;
    MONITORED_JOB_SET       monitored_job_set;
    PROP_USE_HANDLE         rec_job_prop_handle[2];
    int                     current_use_handle;
    OBC                     obc;
	
	/* Bit mask that indicates which view is opened.*/
	OPEN_VIEWS				open_views;
    VIEW_REFERENCE*         p_affecting_jobs_view_ref;
    VIEW_REFERENCE*         p_dependent_jobs_view_ref;
    VIEW_REFERENCE*         p_active_recordings_view_ref;

    XRCM_QUERY_HANDLE       query_handle;
    E_RIC_STATE             state;
    RCM_RESOURCE_TYPE       req_resource_type;
	RCM_JOB_HANDLE_SET		tune_option_jobs;
	XRCM_JOB_HANDLE 		tune_option_buff[XRCM_MAX_TUNE_OPTIONS];

    ResImmConfResolution_t  resolution_list[MAX_CONF_SESSIONS];
} ResImmConfInst_t;

typedef struct _ResImmConf_t
{
    /* Base class */
    CONFLICT            abstract_conflict;

    ResImmConfInst_t    ric_info;
} ResImmConf_t;

typedef enum _F_RIC_QUERY_DATA
{
	F_RIC_QUERY_DATA_UNDEF	= 0x0,
	F_REC_RIC_AFFECTING		= 0x1,
	F_REC_RIC_DEPENDENT		= 0x2
}F_RIC_QUERY_DATA;

typedef struct _RIC_VIEW_DATA
{
	/* the correct section of property for a specific conflict. */
	PROP_USE_HANDLE prop_handle;
	/* the info_flag is wither F_TUNER_IMM_CONF_QUERY_DATA_AFFECTING or
	   F_TUNER_IMM_CONF_QUERY_DATA_DEPENDENT.*/
	XUCHAR			info_flag;
}RIC_VIEW_DATA;

/* Data for FF view. Indicates whether to include the dummy -monitored job or
   the current monitored job.*/
typedef struct  _RIC_FF_VIEW_DATA
{
	XBOOL				is_dummy_exists;
	XBOOL				consider_eit;
	MONITORED_JOB_SET	ff_view_data_monitored_job_set;
	XULONG				time_of_ff;
	XULONG				start_time;
	XLOCATOR			decoder_id;
}RIC_FF_VIEW_DATA;

PUBFUNC void    RIC_Init(_out_ CONFLICT_VIRTUAL_TABLE* p_res_imm_conf_vt);
PUBFUNC XBOOL   RIC_ParticipatingJobFilter(_in_ OBC_OBJECT obj, _in_ void* p_data);

PUBFUNC XSTATUS RIC_RunFastForwardAlgorithm( 
										_in_ MONITORED_JOB_SET  *p_monitored_job_set,
										_in_ PROP_USE_HANDLE    rec_job_prop_handle,
										_in_ OBC				conf_obc,
										_in_ XBOOL dummy_job_needed,
										_in_ XLOCATOR 	*p_dummy_job_decoder_locator,
										_in_ int monitored_period,
										_out_ XBOOL  *p_is_job_conflicted);
PUBFUNC XSTATUS RIC_GetRelevantJobsInFF(
										_in_ MONITORED_JOB_SET	*p_monitored_job_set,
										_in_ OBC				conf_obc,
										_in_ XBOOL dummy_job_relevant,
										_in_ XLOCATOR 	*p_dummy_job_decoder_locator,
										_out_ VIEW_REFERENCE          **p_view_ref_addr,
										_out_ OBC_READ_ITERATOR       *p_itr);
PUBFUNC XSTATUS RIC_ClearAffectingDependentFlagsOfRecoringJobs(
										_in_ OBC				conf_obc,
										_in_ PROP_USE_HANDLE    rec_job_prop_handle);

PUBFUNC XSTATUS RIC_IsTunerLogicallyHolding(
										_in_ XRCM_JOB_HANDLE job_handle,
										_out_ XBOOL            *p_is_logically_holding);
PUBFUNC XBOOL RIC_IsNotLogicallyHoldingTuner(
										_in_ XRCM_JOB_HANDLE job_handle,
										_in_ void                   *p_data);
PUBFUNC XBOOL RIC_IsDependantWithMonitoredLive(
										_in_ XRCM_JOB_HANDLE job_handle,
										_in_ void*			p_data);
PUBFUNC XBOOL RIC_IsActiveRecSharingWithMonitoredLive(
										_in_ XRCM_JOB_HANDLE job_handle,
										_in_ void 						   *p_data);
PUBFUNC XBOOL RIC_IsChannelViewable(_in_ XRCM_JOB_HANDLE tuneOptionJob);


#endif /*__RIC_H__*/
