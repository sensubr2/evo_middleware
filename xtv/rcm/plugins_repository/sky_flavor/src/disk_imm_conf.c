/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of a Disk Immediate Conflict.
  Resolution algorithm complies with Disk Immediate Conflict guidelines set by
  XT-T314 and Current 2SR behavior (Phase 5).

  Supports conflict notifications for quotas only, ignores disk notifications.
  Builds instructions that that are later sent to PSC, both in automatic and
  asynchronous resolutions.
  Instructions include stopping an active recording (FG/BG/RB) and deleting
  stored recordings.
  Notifies EPGs of conflict, when an asynchronous conflict resolution is
  required,

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "disk_imm_conf.h"
#include "jobs_api.h"
#include "job.h"
#include "recording_job.h"
#include "rm_api.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "xtv1_037.h"
#include "conflict_session.h"
#include "conflict_query.h"
#include "resolve_instructions.h"
#include "array_list.h"
#include "conflict_private.h"
#include "cm_api.h"
#include "rcm_proj_defs.h"
#include "rcm.h"
#include "rcm_if.h"
#include "xtvser_common.h" /* For record state */
#include "contexts_manager.h"
#include "disk_resource_instance.h"
#include "resource_uses.h"
#include "cdl_private.h"
#include "xquota.h"
#include "plg_configurator_funcs.h"
#include "disk_resource_factory.h"
#include "assignment_policy.h"
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#include "transcode_job.h"
#endif


/*#include "pvr.h"  for translating dest_id to xclient_id. Causes compilation errors. */
#include "alarm.h" /* For timers */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Nurit - TEMP! */

#undef XDEBUG_TRACE2_0
#undef XDEBUG_TRACE2_1
#undef XDEBUG_TRACE2_2
#undef XDEBUG_TRACE2_3
#undef XDEBUG_TRACE2_4

#define XDEBUG_TRACE2_0 XDEBUG_TRACE1_0
#define XDEBUG_TRACE2_1 XDEBUG_TRACE1_1
#define XDEBUG_TRACE2_2 XDEBUG_TRACE1_2
#define XDEBUG_TRACE2_3 XDEBUG_TRACE1_3
#define XDEBUG_TRACE2_4 XDEBUG_TRACE1_4

/* Debug information */
XDEBUG_DEFINE_FILE("disk_imm_conf.c", RCM)
#define _FILE_NAME_		"disk_imm_conf"
#define DIC_DOWNCAST(p_conf)	((DISK_IMM_CONFLICT *)p_conf)

typedef struct _DIC_QUERY_FILTER_DATA {
	DISK_IMM_CONFLICT	*p_conflict;
	XULONG				epg_dest;
} DIC_QUERY_FILTER_DATA;

/* Disk Immediate messages definitions */
#define MSG_INFO_ALARM_TYPE			info.l[0]
#define MSG_INFO_CONFLICT_PTR		info.l[1]

/* Jobs offered for deletion in order to make way for an active FG or BG
recording as presented in XT-T314 are divided into 3 priority groups.
The highest is {Events being played, Review buffer file}.
The middle is {Events set to "Keep", Viewed PPV events, Events set to "Copy"}
The lowest is {Non-viewed PPV events, Non-viewed events, Viewed events}.
See GetJobPriorityGroup.
*/
typedef enum _PRIORITY_GROUP
{
	E_PRIORITY_GROUP_UNDEFINED = 0,

	E_PRIORITY_GROUP_HIGHEST,
	E_PRIORITY_GROUP_MIDDLE,
	E_PRIORITY_GROUP_LOWEST,

	E_PRIORITY_GROUP_LAST
} PRIORITY_GROUP;

/* Result of conflict resolution. Conflict is either resolved automatically or
Asynchronously */
typedef enum _DIC_RESOLUTION_RESULT
{
	E_DIC_RESOLUTION_RESULT_UNDEF = 0,

	/* Conflict is resolved automatically */
	E_DIC_RESOLUTION_RESULT_AUTO,

	/* Conflict is resolved asynchronously */
	E_DIC_RESOLUTION_RESULT_ASYNC,

	E_DIC_RESOLUTION_RESULT_LAST
} DIC_RESOLUTION_RESULT;

/* Wrapper to RM_COMMIT_RESOLUTION_JOB_INFO */
typedef	struct _RM_COMMIT_RESOLUTION_JOB_INFO_SET
{
	/* Buffer for resolutions to commit via the RM. EPG is expected to cancel
	only recordings is got through one of the conflict queries. */
	RM_COMMIT_RESOLUTION_JOB_INFO	jobs_resolutions[MAX_DISK_IMM_QUERY_SIZE];
	int								num_items; /* Actual size of jobs_resolutions */
} RM_COMMIT_RESOLUTION_JOB_INFO_SET;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Minimum number of minutes above threshold. If free disk space is under
this size all recordings are stopped automatically by RCM. */
#define MIN_THRESHOLD_IN_MINUTES	(3)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* RCM XCLIENT id */
extern XCLIENT_ID rcm_xclient_id;

/* Indicates the current system mode.
The coordinator updates this global.*/
extern XSYSTEM_MODE_BITMASK rcm_current_mode;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
extern XSTATUS XCATALOG_ConvertDestIdToDestLocator(XULONG, XLOCATOR*);

/* Disk Immediate Conflict callbacks */
PRVFUNC XSTATUS DIC_CONSTRUCT(
	_in_out_	CONFLICT					*p_conflict,
	_in_		CONFLICT_CONSTRUCTION_INFO	*p_info);
PRVFUNC XSTATUS DIC_DESTRUCT(_in_out_ CONFLICT *p_conflict);
PRVFUNC XSTATUS DIC_UPDATE(
						   _in_		CONFLICT				*p_conflict,
						   _in_out_	EXTENDED_CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS DIC_IS_OPEN(
							_in_	CONFLICT	*p_conflict,
							_out_	XBOOL		*p_is_open);
PRVFUNC XSTATUS DIC_GET_INFO(
							 _in_	CONFLICT			*p_conflict,
							 _out_	CONFLICT_INFO	*p_info);

PRVFUNC XSTATUS DIC_GET_STRING_INFO(
									_in_	CONFLICT	*p_conflict,
									_out_	char		*p_string_info);

PRVFUNC XSTATUS DIC_IS_RESOLVED(
	_in_		CONFLICT				*p_conflict,
	_out_		XBOOL					*p_is_valid);
PRVFUNC XSTATUS DIC_CAN_OPEN_SESSION(
									 _in_		CONFLICT	*p_conflict,
									 _in_		XCLIENT_ID	client,
									 _out_		XBOOL		*p_can_open);
PRVFUNC XSTATUS DIC_RELEASE_HANDLE(
								   _in_	CONFLICT	*p_conflict,
								   _in_	XCLIENT_ID	client,
								   _out_	XBOOL		*p_unregister);
PRVFUNC XSTATUS CommitExternalResolution (
		_in_		CONFLICT						*p_conflict,
		_in_		XRCM_SESSION_HANDLE				session_handle,
		_in_		XBOOL							only_if_resolved,
		_out_		XBOOL							*p_is_resolved);
PRVFUNC XSTATUS TestResolution(
		_in_ 		CONFLICT* 			p_conflict,
		_in_ 		XRCM_SESSION_HANDLE session_handle,
		_out_ 		XBOOL* 				p_is_resolved);
PRVFUNC XSTATUS GetResolutionBuffer (
  		_in_		CONFLICT						*p_conflict,
		_out_		RESOLUTION						*p_resolution);
PRVFUNC XSTATUS ReleaseResolutionBuffer (
		_in_		CONFLICT						*p_conflict,
		_out_		RESOLUTION						*p_resolution);
PRVFUNC XSTATUS IsConflictExist (
        _in_       DISK_IMM_CONFLICT                *p_conf,
        _in_       QUERY_RELEASE_OFFER              *p_release_offer,
        _in_       XBOOL                            only_if_active_rec,
        _out_      XBOOL                            *is_exist);
PRVFUNC XSTATUS QueryInit (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE					xrcm_query_type,
        _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
        _in_		XRCM_SESSION_HANDLE				session_handle,
        _in_		XRCM_QUERY_HANDLE       query_handle);
PRVFUNC XSTATUS QueryTerm (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle);
/* Auxiliary functions */
PRVFUNC XSTATUS Resolve (
						 _in_		DISK_IMM_CONFLICT				*p_conf,
						 _out_		RCM_JOB_FAIL_REASON_INFO		*p_fail_info);
PRVFUNC XSTATUS ResolveOnDisk (
						 _in_		DISK_IMM_CONFLICT				*p_conf,
						 _out_		RCM_JOB_FAIL_REASON_INFO		*p_fail_info);
PRVFUNC XSTATUS ResolveAuto(
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		XRCM_JOB_HANDLE					lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE					lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE					*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT			*p_result);
PRVFUNC XSTATUS ResolveWarn(
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		XRCM_JOB_HANDLE					lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE					lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE				*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT			*p_result);
PRVFUNC XSTATUS ResolveManual(
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		XRCM_JOB_HANDLE					lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE					lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE				*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT			*p_result);
PRVFUNC XSTATUS CommonResolve(
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		XRCM_JOB_HANDLE					lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE					lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE				*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT			*p_result);
PRVFUNC XSTATUS SendInstructionStopActiveRec(
		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		XRCM_JOB_HANDLE					job_to_stop);
PRVFUNC XSTATUS SendInstructionDeleteFromDisk(
		_in_		DISK_IMM_CONFLICT				*p_conf,
        _in_        XRCM_JOB_HANDLE                 job_to_del);
PRVFUNC XSTATUS NotifyEPGOpen(
  		_in_		DISK_IMM_CONFLICT				*p_dic,
		_in_		XCLIENT_ID						epg_client_id,
		_in_		XLOCATOR						*p_client_locator,
		_in_		E_XRCM_DISK_CONF_MODE			notification_type,
		_in_		XBOOL							bOverride);
PRVFUNC XSTATUS NotifyEPGResolved(
  		_in_		DISK_IMM_CONFLICT				*p_dic,
		_in_		XCLIENT_ID						epg_client_id,
		_in_		XLOCATOR						*p_client_locator);
PRVFUNC XSTATUS IsPlainViewed (
		_in_		RCM_JOB							*p_job,
		_out_		XBOOL							*is_plain_viewed);
PRVFUNC XSTATUS IsRecordingPlainViewed (
		_in_		RCM_JOB							*p_job,
		_out_		XBOOL							*is_plain_viewed);
PRVFUNC PRIORITY_GROUP GetJobPriorityGroup(
		_in_		RCM_JOB							*p_job);
PRVFUNC XSTATUS StopAllActiveRecordings(
		_in_		DISK_IMM_CONFLICT				*p_conflict);
PRVFUNC XSTATUS GetLowestPriorityRecordings(
		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_out_	VIEW_REFERENCE					**p_ref_addr,
		_in_		void							*p_view_data,
		_in_		RCM_VIEW_ID						view_id,
		_in_		RCM_VIEW_ID						parent_id,
		_in_		XBOOL							persist_view,
		_out_		XRCM_JOB_SET					*p_lp_jobs_set);
PRVFUNC XSTATUS NotifyConflict(
		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		XNOTIFY_TYPE					notify_status_type,
		_in_		E_XRCM_DISK_CONF_MODE			notification);
PRVFUNC XSTATUS CheckThresholdPassed (
		_in_		DISK_IMM_CONFLICT				*p_conf,
		_out_		XBOOL							*p_is_threshold_passed);
PRVFUNC XSTATUS CommitResolution(
		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		RM_COMMIT_RESOLUTION_JOB_INFO	*p_resolution);
PRVFUNC XSTATUS UserQuotaResolution (
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_out_		RCM_JOB_FAIL_REASON_INFO		*p_fail_info);
PRVFUNC XSTATUS NetworkQuotaResolution (
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_out_		RCM_JOB_FAIL_REASON_INFO		*p_fail_info);
PRVFUNC XSTATUS ResolveAccordingToDiskMode(
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_out_		XRCM_JOB_HANDLE					*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT			*p_result);
PRVFUNC XSTATUS BuildResolutionContext (
  		_in_		DISK_IMM_CONFLICT				*p_conf,
		_in_		XCLIENT_ID						epg_client_id,
		_in_		E_XRCM_DISK_CONF_MODE			notification_type,
		_in_		XULONG							epg_dest_id);
PRVFUNC XBOOL AssociateWithClient(
		_in_		XRCM_JOB_HANDLE					job_handle,
		_in_		void							*p_data);
PRVFUNC XSTATUS GetConflictCause (
        _in_        CONFLICT_CONSTRUCTION_INFO  *p_info,
        _out_       XBOOL                       *p_is_relevant,
        _out_       E_DIC_CREATION_CAUSE        *p_creationCause);
PRVFUNC XSTATUS IsUpdateRelevant(
        _in_        DISK_IMM_CONFLICT           *p_conf,
        _in_        CONFLICT_CONSTRUCTION_INFO  *p_info,
        _out_       XBOOL                       *p_is_relevant);
PRVFUNC XSTATUS IsThresholdNotifyRequired(
        _in_        XQUOTA_ID   quota_id,
        _out_       XBOOL*      p_isNotifyRequired);
PRVFUNC void InitLpJobs (
		_in_out_	DISK_IMM_CONFLICT				*p_conflict);
PRVFUNC XSTATUS InitConflict (_in_out_	DISK_IMM_CONFLICT           *p_dic,
							  _out_		RCM_JOB_FAIL_REASON_INFO	*p_fail_info);
PRVFUNC XSTATUS GetConflictInfo (_in_out_ DISK_IMM_CONFLICT           *p_dic,
        _in_        CONFLICT_CONSTRUCTION_INFO *p_info);

/* Timer functions */
PRVFUNC XSTATUS TimersSet(
		_in_		DISK_IMM_CONFLICT					*p_conf,
		_in_		DIC_ASYNC_RESOLUTION_CONTEXT_TIMERS	*p_timers);
PRVFUNC XSTATUS AlarmRelNotificationResponse(
		_in_		ALARM_REL						*p_timer);
PRVFUNC XSTATUS AlarmRelCloseResponse(
		_in_		ALARM_REL						*p_timer);
PRVFUNC XSTATUS DISK_IMM_ReceiveMsg(
		_in_		XMSG							*p_msg);
PRVFUNC XSTATUS TimerHandleConflictMsg(_in_ XMSG *p_msg);
PRVFUNC XSTATUS TimerHandleResponse(_in_ XMSG *p_msg);
PRVFUNC XSTATUS TimerHandleCleanup(_in_ XMSG *p_msg);
PRVFUNC XSTATUS TimerReleaseConflictHandles(_in_ DISK_IMM_CONFLICT *p_conf);

PRVFUNC XSTATUS HandleResourcesRelease(
	_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_released_set);

PRVFUNC XSTATUS GetSufficientSetToDelete(_in_ RCM_RESOURCE_INSTANCE_ID disk_instance_id,
										 _in_ XRCM_JOB_HANDLE	initiating_job,
										 _in_ OBC_READ_ITERATOR read_itr,
										 _in_out_ RCM_JOB_HANDLE_SET *p_sufficient_set_to_delete);
PRVFUNC XSTATUS GetSufficientJobSetToStop(_in_ OBC_READ_ITERATOR read_itr,
														_in_out_ RCM_JOB_HANDLE_SET *p_sufficient_job_set_to_stop);

PRVFUNC XSTATUS GetResolversToNotify(_in_ DISK_IMM_CONFLICT *p_conf,
									_out_ XCLIENT_ID *resolvers_list,
									_out_ int *p_resolvers_list_len);

PRVFUNC XBOOL IsJobExist(_in_ XRCM_JOB_HANDLE job_handle,
						 _out_ RCM_JOB        **p_job);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PRVFUNC XSTATUS ResolveConflictToTranscode(_in_ DISK_IMM_CONFLICT *p_conf,
                                        _out_ RCM_JOB_FAIL_REASON_INFO *p_fail_info);
PRVFUNC XSTATUS SendInstructionDeleteFromDiskToContinueTranscoding(
		_in_		DISK_IMM_CONFLICT			*p_conf,
        _in_        XRCM_JOB_HANDLE            *pjobs_to_delete,
        _in_        XUSHORT                     num_of_jobs);
#endif
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
PUBFUNC XSTATUS FreeDiskConfGlobalMemory(void);
#endif

#ifdef XTVSER_FEATURE_CSER_ENABLE
PRVFUNC XSTATUS ResolveConflictForCSER(_in_ DISK_IMM_CONFLICT *p_conf,
                                        _out_ RCM_JOB_FAIL_REASON_INFO *p_fail_info);
#endif /*XTVSER_FEATURE_CSER_ENABLE*/


/*===========================================================================*/
PUBFUNC void DISK_IMM_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt)
{
	XDEBUG_DEFINE_FUNC(DISK_IMM_InitVT)

	XDEBUG_ASSERT(p_vt);

	/* Safe init */
	memset(p_vt, 0, sizeof(*p_vt));

	/* constructor */
	p_vt->construct = DIC_CONSTRUCT;
	p_vt->destruct = DIC_DESTRUCT;
	/* update notification */
	p_vt->update = DIC_UPDATE;
	/* 37 implementation */
	p_vt->is_resolved = DIC_IS_RESOLVED;
	p_vt->get_info = DIC_GET_INFO;
	p_vt->get_string_info = DIC_GET_STRING_INFO;
	/* release conflict handle */
	p_vt->release_handle = DIC_RELEASE_HANDLE;

	/* Update valid VT functions */
	p_vt->query_init = QueryInit;
	p_vt->query_term = QueryTerm;
	p_vt->open_query = CONF_COMMON_OpenQuery;
	p_vt->close_query = CONF_COMMON_CloseQuery;
    p_vt->query_get_next_jobs = CONF_COMMON_QueryGetNextJobs;
	p_vt->query_get_prev_jobs = CONF_COMMON_QueryGetPrevJobs;
	p_vt->query_get_num_jobs = CONF_COMMON_QueryGetNumJobs;

	p_vt->can_open_session = DIC_CAN_OPEN_SESSION;
	p_vt->update_resolution = CONF_COMMON_UpdateResolution;
	p_vt->reset_resolution = CONF_COMMON_ResetResolution;
	p_vt->commit_resolution = CommitExternalResolution;
	p_vt->test_resolution = TestResolution;

	p_vt->get_resolution_buffer = GetResolutionBuffer;
	p_vt->release_resolution_buffer = ReleaseResolutionBuffer;
	p_vt->is_open = DIC_IS_OPEN;

	return;
}

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void DISK_IMM_Init(void)
	{
		/* Class initializations - initializations of objects that are common
		to all the objects of this class */

		/* Register message client */
		RCM_RegisterIoClient(DISK_IMM_ReceiveMsg);
}

/*===========================================================================*/
PUBFUNC XSTATUS DISK_IMM_IsRelevantForInstance(
                                _in_   CONFLICT                *p_conflict,
                                _in_   EXTENDED_CONFLICT_INFO  *p_info,
                                _out_  XBOOL                    *is_relevant)
{
    XDEBUG_DEFINE_FUNC(DISK_IMM_IsRelevantForInstance)

    XSTATUS                     stat = X_OK;
    DISK_IMM_CONFLICT           *p_conf = DIC_DOWNCAST(p_conflict);
	CONFLICT_CONSTRUCTION_INFO	conf_info;

	conf_info.construction_type = E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL;
	conf_info.construction_info.p_internal_info = p_info;

    stat = IsUpdateRelevant(p_conf, &conf_info, is_relevant);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
	}

/*===========================================================================*/
PRVFUNC XSTATUS DIC_CONSTRUCT(
	_in_out_	CONFLICT					*p_conflict,
	_in_		CONFLICT_CONSTRUCTION_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(DIC_CONSTRUCT)

    XSTATUS             stat = X_OK;
	DISK_IMM_CONFLICT	*p_dic = DIC_DOWNCAST(p_conflict);
    XBOOL               conflict_exist;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);

    /* safe init */
    p_dic->is_relevant = XFALSE;
    conflict_exist = XFALSE;

	p_dic->conf_info.prev_creation_cause = E_DIC_CREATION_CAUSE_UNDEF;
    /* check if info is relevant for conflict and get actual creation cause */
    stat = GetConflictCause(p_info,
                            &p_dic->is_relevant,
                            &p_dic->conf_info.creation_cause);
	XERR_OK_AB(stat);
	XDEBUG_LOW_REPORT_1(0u, " Is Relevant %d", p_dic->is_relevant);

    if ( ! p_dic->is_relevant ) {
        /* info not relevant for this conf type, instance will be destroyed */
        return X_OK;
    }

    /* Initialize conflict data */
    stat = InitConflict(p_dic, p_info->construction_info.p_internal_info->p_fail_reason);
    XERR_OK_AB(stat);

    /* set conflict cause relevant data */
    stat = GetConflictInfo(p_dic, p_info);
    XERR_OK_AB(stat);

		/* Check if conflict situation exists */
    stat = IsConflictExist(p_dic, XNULL, XTRUE, &conflict_exist);
		XERR_OK_AB(stat);
	XDEBUG_LOW_REPORT_1(0u, " Is conflict_exist %d", conflict_exist);

#ifdef XTVSER_FEATURE_CSER_ENABLE
	if(p_dic->conf_info.creation_cause == E_DIC_CREATION_CAUSE_RESOURCE_UPDATE &&
		p_dic->conf_info.quota_id == XQUOTA_ID_NETWORK)
	{
		conflict_exist = XTRUE;
	}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

    if (conflict_exist)
	{
		/* try resolving the conflict */
		stat = Resolve(p_dic, p_info->construction_info.p_internal_info->p_fail_reason);
		XERR_OK_AB(stat);
	}

    XDEBUG_HIGH_REPORT_0(0u, "Finished constructing");

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS DIC_DESTRUCT(
			_in_out_	CONFLICT		*p_conflict)
{
	XDEBUG_DEFINE_FUNC(DIC_DESTRUCT)

	XSTATUS stat = X_OK;
	DISK_IMM_CONFLICT	*p_dic = DIC_DOWNCAST(p_conflict);

	int i = 0; /* Loop variable */

	XDEBUG_ASSERT(p_conflict);

    if ( ! p_dic->is_relevant ){
        return X_OK;
    }

	/* Disable previously opened views if they are still open */
	for (i = 0; i < MAX_CLIENT_INSTANCES; ++ i)
	{
		if (p_dic->resolvers[i].is_used_context == XTRUE)
		{
			XDEBUG_LOW_REPORT_1(0u, "Disabling views for resolver id %d",
				p_dic->resolvers[i].client_id);

			/* disable the job to stop view */
			stat = OBC_View_Disable(
				p_dic->resolvers[i].p_job_to_stop_view_ref->view);
			XERR_OK_AB(stat);
			/* disable the job to delete view */
			stat = OBC_View_Disable(
				p_dic->resolvers[i].p_job_to_delete_view_ref->view);
			XERR_OK_AB(stat);

			/* release the reference */
			stat = VIEWS_MANAGER_ReleaseViewReference(
				p_dic->resolvers[i].p_job_to_stop_view_ref);
			XERR_OK_AB(stat);
			stat = VIEWS_MANAGER_ReleaseViewReference(
				p_dic->resolvers[i].p_job_to_delete_view_ref);
			XERR_OK_AB(stat);

	/* Revoke any open timers */
			ALARM_ClearREL(&(p_dic->resolvers[i].timers.session_timeout));
			ALARM_ClearREL(&(p_dic->resolvers[i].timers.cleanup_timeout));
		}
	} /* for loop over conflict contexts */

	XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DIC_UPDATE(
						   _in_		CONFLICT				*p_conflict,
						   _in_out_	EXTENDED_CONFLICT_INFO	*p_info)
{
/* Eitan: If update is relevant to conflict the conflict algorithm should run,
(Including updating the conflict reason! - This is used by the resolution
algorithm which behaves differently for different creation causes.
DIC needs to be updated e.g. for stopping all active recordings when threshold
is passed. If the update is irrelevant simply return X_OK. */

	XDEBUG_DEFINE_FUNC(DIC_UPDATE)

	XSTATUS stat = X_OK;
	DISK_IMM_CONFLICT	*p_dic = DIC_DOWNCAST(p_conflict);
    XBOOL                       is_relevant;
	CONFLICT_CONSTRUCTION_INFO	conf_info;
    XBOOL                       conflict_exist;

	conf_info.construction_type = E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL;
	conf_info.construction_info.p_internal_info = p_info;

	/* Initialize creation cause and get actual creation cause */
    stat = IsUpdateRelevant(p_dic, &conf_info, &is_relevant);
	XERR_OK_AB(stat);

    if ( !is_relevant )
	{
        /* update is irrelevant for this instance */
        return X_OK;
	}

	/* save last creation cause before updating it */
	p_dic->conf_info.prev_creation_cause = p_dic->conf_info.creation_cause;
	/* Update conflict information */
    stat = GetConflictCause(&conf_info,
                            &conflict_exist,
                            &p_dic->conf_info.creation_cause);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(conflict_exist == XTRUE);

    /* set conflict cause relevant data */
    stat = GetConflictInfo(p_dic, &conf_info);
    XERR_OK_AB(stat);

	/* Resolve conflict if information is relevant and conflict exists */
    stat = IsConflictExist(p_dic, XNULL, XTRUE, &conflict_exist);
	XERR_OK_AB(stat);

    if(conflict_exist)
	{
		stat = Resolve(p_dic, p_info->p_fail_reason);
		XERR_OK_AB(stat);
	}
	else
	{
		if (p_dic->disk_mode != E_XDEL_MODE_AUTO)
		{
			stat = NotifyConflict(p_dic, E_XRCM_NOTIFY_CONFLICT_RESOLVED, E_XRCM_DISK_CONF_MODE_UNDEF);
			XERR_AB (stat == X_OK);
		}
	}

	/* If context is assignment initialize the fail_info_reason */
	if (p_dic->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT)
	{
		if (p_info->p_fail_reason != XNULL) {
			p_info->p_fail_reason->reason = E_RCM_JOB_FAIL_REASON_DISK_CANT_START;
			p_info->p_fail_reason->num_jobs = 0;
		}
    }

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DIC_IS_OPEN(
							_in_	CONFLICT	*p_conflict,
							_out_	XBOOL		*p_is_open)
{
	XDEBUG_DEFINE_FUNC(DIC_IS_OPEN)

	XSTATUS stat = X_OK;
	DISK_IMM_CONFLICT	*p_dic = DIC_DOWNCAST(p_conflict);
	XBOOL				has_async_resolution = XFALSE;
	int					i = 0;
	XBOOL               isConflicted;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_is_open);

    /* safe init */
    *p_is_open = XFALSE;

    /* check if there is an async resolution session open with some EPG */
    if (p_dic->is_relevant)
	{
		for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
		{
			if ( (p_dic->resolvers[i].is_used_context == XTRUE) &&
				 (p_dic->resolvers[i].released_by_client == XFALSE) )
			{
				/* There is an async resolution going on */
				has_async_resolution = XTRUE;

				/* Assuming URCM client will release the client registration after resolve notification
				    is sent though session is opened still in RCM. */
				if (FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_UNIFIED_RCM))
				{
					stat = IsConflictExist(p_dic, XNULL, XTRUE, &isConflicted);
					XERR_OK_AB(stat);
					if (isConflicted == XFALSE)
					{
						if (p_dic->disk_mode != E_XDEL_MODE_AUTO)
						{
							stat = NotifyConflict(p_dic, E_XRCM_NOTIFY_CONFLICT_RESOLVED, E_XRCM_DISK_CONF_MODE_UNDEF);
							XERR_AB (stat == X_OK);
						}
					}
				} /* for URCM */

				break;
			}
		} /* for */

		XDEBUG_LOW_REPORT_1(0u, "has_async_resolution %d", has_async_resolution);
	} /* if (is_relevant) */

    /* do not destroy conflict while it is not resolved or still has an open
      session with the EPG */
    *p_is_open = has_async_resolution;

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS DIC_GET_INFO(
							 _in_	CONFLICT			*p_conflict,
							 _out_	CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(DIC_GET_INFO)

	DISK_IMM_CONFLICT	*p_dic;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_info);

	p_dic = DIC_DOWNCAST(p_conflict);

    p_info->conflict_type = E_XRCM_TYPE_DISK_IMMEDIATE;

#ifdef RCM_PATCHES
/* Eitan: Should get disk mode for resolution context.
In DualSky+ each EPG can be in a different mode. changes in API are needed in order
to support DualSky+ i.e. client_id is needed when calling XRCM_GetConflictInfo() */
	p_info->additional_info.disk_info.mode = p_dic->effective_disk_conf_mode;
#endif /* RCM_PATCHES */
	p_info->additional_info.disk_info.quota_id = p_dic->conf_info.quota_id;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS DIC_GET_STRING_INFO(
							 _in_	CONFLICT		*p_conflict,
							 _out_	char			*p_string_info)
{
	XDEBUG_DEFINE_FUNC(DIC_GET_STRING_INFO)

	XSTATUS				stat = X_OK;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_string_info);

	/* TBD: print clients */

	sprintf(p_string_info, "id: 0x%lx(DIC) | %d cycles", p_conflict->external_handle,
		(p_conflict->num_of_cycles)++);

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DIC_IS_RESOLVED(
	_in_		CONFLICT				*p_conflict,
	_out_		XBOOL					*p_is_resolved)
{
	XDEBUG_DEFINE_FUNC(DIC_IS_RESOLVED)

	XSTATUS stat = X_OK;
	DISK_IMM_CONFLICT	*p_dic;
    XBOOL               isConflicted;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_is_resolved);

	p_dic = DIC_DOWNCAST(p_conflict);

	*p_is_resolved = XFALSE;

    stat = IsConflictExist(p_dic, XNULL, XTRUE, &isConflicted);
		XERR_OK_AB(stat);

    *p_is_resolved = CAST2BOOL(!isConflicted);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DIC_CAN_OPEN_SESSION(
									 _in_		CONFLICT	*p_conflict,
									 _in_		XCLIENT_ID	client,
									 _out_		XBOOL		*p_can_open)
{
	XDEBUG_DEFINE_FUNC(DIC_CAN_OPEN_SESSION)

	XSTATUS stat = X_OK;

	int i = 0; /* Loop variable */

	DISK_IMM_CONFLICT *p_dic = DIC_DOWNCAST(p_conflict);

	XBOOL is_valid_client = XFALSE;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_can_open);

	/* Initialize return value */
	*p_can_open = XFALSE;

	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if (client == p_dic->resolvers[i].client_id)
		{
			if (p_dic->resolvers[i].released_by_client == XTRUE)
			{
				XDEBUG_LOW_REPORT_2(0u, "Conflict handle %d already released by client %d",
					p_dic->abstract_conflict.external_handle, client);
			}
			else
		{
			*p_can_open = XTRUE;
			}

			/* Mark client id as legal - found in conflict contexts */
			is_valid_client = XTRUE;
			break; /* Found client in contexts */
		}
	}

	/* Check for error */
	if (is_valid_client == XFALSE)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DIC_RELEASE_HANDLE(
								   _in_	CONFLICT	*p_conflict,
								   _in_	XCLIENT_ID	client,
								   _out_	XBOOL	*p_unregister)
{
	XDEBUG_DEFINE_FUNC(DIC_RELEASE_HANDLE)

	XSTATUS stat = X_OK;
	DISK_IMM_CONFLICT	*p_dic = DIC_DOWNCAST(p_conflict);
	int i = 0; /* Loop variable */
	int j = 0; /* Loop variable */

	/* Denotes whether client is allowed to release conflict handle.
	Only the coordinator and clients that have opened sessions in the past
	for this conflict are allowed to release it.
	The problem arises with an EPG that we have already released
	its conflict handle on its behalf as result of timer expiration.
	In these cases it is illegal for the EPG to release the conflict handle. */
	XBOOL legal_client = (client == rcm_xclient_id) ? XTRUE : XFALSE;

	XDEBUG_ASSERT(p_conflict);
	XDEBUG_ASSERT(p_unregister);

	*p_unregister = XFALSE;

	/* Check if client is allowed to release the conflict */
	if (legal_client == XFALSE)
	{
		for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
		{
            if ( (p_dic->resolvers[i].is_used_context == XTRUE) &&
                 (p_dic->resolvers[i].client_id == client) &&
				 (p_dic->resolvers[i].released_by_client == XFALSE) )
			{
				legal_client = XTRUE;

				/* Found releasing client. Setting relevant flag in context */
				p_dic->resolvers[i].released_by_client = XTRUE;

				break;
			}
		} /* for */
	} /* if */

	/* Client is not part of conflict legal resolvers or RCM */
	if (legal_client == XFALSE)
	{
		XDEBUG_LOW_REPORT_2(0u, "Illegal for client %d to release conflict handle %d",
			client, p_dic->abstract_conflict.external_handle);
		/* Client is not allowed to release conflict */
		XERR_RAISE(stat, X_ERROR);
	}
	else
	{
		p_dic->handles_issued--;
	}

	if (p_dic->handles_issued == 0)
	{
		/* Last handle issued was just released - unregister conflict */
		*p_unregister = XTRUE;
	}

	/* Remove jobs matching releasing client_id from array of failed_assignment
	triggers */
	for (i = 0; i < p_dic->num_conflict_triggers; ++i)
	{
		if (p_dic->conflict_triggers[i].notified_client_id == client)
		{
			for (j = i; j < p_dic->num_conflict_triggers-1; ++j)
			{
				p_dic->conflict_triggers[j].job =
					p_dic->conflict_triggers[j+1].job;

				p_dic->conflict_triggers[j].notified_client_id =
					p_dic->conflict_triggers[j+1].notified_client_id;
			}
			p_dic->num_conflict_triggers--;
			break;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

PRVFUNC XSTATUS GetConflictCause (
        _in_    CONFLICT_CONSTRUCTION_INFO  *p_info,
        _out_   XBOOL                       *p_is_relevant,
        _out_   E_DIC_CREATION_CAUSE        *p_creationCause)
{
    XDEBUG_DEFINE_FUNC(GetConflictCause)

	RM_CONFLICT_INFO *p_rm_info;
	RCM_JOB				*p_job;
	RCM_JOB_TYPE		job_type;
	CDL_JOB				*p_cdl_job;
	XSTATUS				stat = X_OK;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XQUOTA_PART_HANDLE	quota_part_id;
	RCM_RESOURCE_UPDATE_EVENT updateEvent = E_RCM_RESOURCE_UPDATE_EVENT_UNDEF;
	XULONG quota_size;
	XULONG quota_free;
#endif
	/* Denote whether disk threshold was passed */
	int	i;
	int j;

    /* safe init */
    *p_is_relevant = XFALSE;
    *p_creationCause = E_DIC_CREATION_CAUSE_UNDEF;

	/* DIC is not relevant in live mode */
	if (rcm_current_mode != SYSTEM_MODE_FULL_PVR)
	{
        XDEBUG_HIGH_REPORT_1(0u, "irrelevant info. PVR functionality is not available. rcm_current_mode = 0x%x", rcm_current_mode);
        return X_OK;
	}

    if(p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL)
	{
        XDEBUG_HIGH_REPORT_0(0u, "irrelevant info");
        return X_OK;
	}

    /* set internal info shortcut */
	p_rm_info = &p_info->construction_info.p_internal_info->rm_info;

	/* only causes that may cause disk conflict are assign and resource update*/
	switch(p_info->construction_info.p_internal_info->coordinator_info.cause)
	{
	case F_RCM_CONFLICT_CAUSE_ASSIGN:

		if (p_rm_info->type == E_RM_CONF_INFO_TYPE_NO_RESOURCES)
		{
		for(i = 0 ; i < p_rm_info->info.conf_configs.num_of_configs ; ++i)
		{
			/* check all conflicted resources in configuration */
			for(j = 0 ;
				j < p_rm_info->info.conf_configs.configurations[i].list_size ;
				++j)
			{
				if(p_rm_info->info.conf_configs.configurations[i].resources_list[j]
				== F_RCM_RESOURCE_TYPE_DISK)
				{
					/* CDL job which wasn't assigned in booking stage, doesn't case a disk imm conflict.*/
					stat = JOBS_GetJobByHandle(
						p_info->construction_info.p_internal_info->coordinator_info.job_handle,
						&p_job);
					XERR_OK_AB(stat);

					stat = JOB_GetType(p_job, &job_type);
					XERR_OK_AB(stat);

					if ( job_type == E_RCM_JOB_TYPE_CDL )
					{
						p_cdl_job = (CDL_JOB*)p_job;
						if (((p_cdl_job->assign_purpose & F_RCM_ASSIGN_PURPOSE_BOOKING) != 0) ||
   							((p_cdl_job->assign_purpose & F_RCM_ASSIGN_PURPOSE_DISK_RESERVATION) != 0))
						{
							/* Set info reason */
							p_info->construction_info.p_internal_info->p_fail_reason->reason = E_RCM_JOB_FAIL_REASON_DISK_CANT_START;
							p_info->construction_info.p_internal_info->p_fail_reason->num_jobs = 0;
							/* Since there is only one configuration this break make a jump out of both for loops.*/
							break;
						}
					} /* if CDL */

					XDEBUG_HIGH_REPORT_0(0u, "info match, assigner could not allocate disk");
                    *p_is_relevant = XTRUE;
                    *p_creationCause = E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT;
				}
			}
		}
		} /* if no resources*/
		break;

	case F_RCM_CONFLICT_CAUSE_RESOURCE_UPDATE:

		if (p_rm_info->type == E_RM_CONF_INFO_TYPE_UNDEF) {
			XDEBUG_HIGH_REPORT_0(0u, "Conflict type is undef. ignore.");
			*p_creationCause = E_DIC_CREATION_CAUSE_RESOURCE_UPDATE;
			*p_is_relevant = XFALSE;
		}
		else {
			XDEBUG_ASSERT(p_rm_info->type == E_RM_CONF_INFO_TYPE_RESOURCE_UPDATE);
			XDEBUG_ASSERT(p_rm_info->info.conflicted_uses.resource_identifier.resource_type ==
				F_RCM_RESOURCE_TYPE_DISK);

			*p_creationCause = E_DIC_CREATION_CAUSE_RESOURCE_UPDATE;
			*p_is_relevant = XTRUE;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			{
				quota_part_id = p_rm_info->p_resource_update_info->specific_info.disk_info.quota_part_handle;
				updateEvent = p_rm_info->p_resource_update_info->event;
				XDEBUG_HIGH_REPORT_2(0u, "Disk-update conflict, event %d, quota part id 0x%x", updateEvent, quota_part_id);

				XQUOTA_GetMaxSizeInKB(quota_part_id, &quota_size);
				XQUOTA_GetFreeSizeInKB(quota_part_id, &quota_free);
				XDEBUG_HIGH_REPORT_2(0u, "quota-part 0x%x max size %d", quota_part_id, quota_size );
				XDEBUG_HIGH_REPORT_2(0u, "quota-part 0x%x free size %d", quota_part_id, quota_free );
			}
#endif
		}
		break;

	case F_RCM_CONFLICT_CAUSE_RELEASE:
		HandleResourcesRelease(p_info->construction_info.
			p_internal_info->coordinator_info.p_released_resources);
	   break;

	default:
		break;
	}

	XDEBUG_EXIT_POINT;

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsUpdateRelevant(
                           _in_     DISK_IMM_CONFLICT           *p_conf,
                           _in_     CONFLICT_CONSTRUCTION_INFO  *p_info,
                           _out_    XBOOL                       *p_is_relevant)
{
    XDEBUG_DEFINE_FUNC(IsUpdateRelevant)

    XSTATUS                 stat = X_OK;
    E_DIC_CREATION_CAUSE    update_cause;
    XQUOTA_ID               update_quota = XQUOTA_ID_ILLEGAL;
    RCM_JOB                 *p_job = XNULL;

    /* safe init */
    *p_is_relevant = XTRUE;

    stat = GetConflictCause(p_info, p_is_relevant, &update_cause);
	XERR_OK_AB(stat);

	if ( (p_conf->conf_info.creation_cause != update_cause) &&
		 (update_cause != E_DIC_CREATION_CAUSE_UNDEF) )
	{
		XDEBUG_LOW_REPORT_2(0u, "initial cause %d, update cause %d",
			p_conf->conf_info.creation_cause, update_cause);
	}

	if ( *p_is_relevant == XTRUE )
	{
		/* Update information is relevant for this conflict type.
		Check if update is relevant for this resource instance. */
		switch (update_cause)
		{
		case E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT:
			stat = JOBS_GetJobByHandle(p_info->construction_info.p_internal_info->
				coordinator_info.job_handle, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetAssociatedStorage(p_job, (void*)&update_quota);
			XERR_OK_AB(stat);
			break;

        case E_DIC_CREATION_CAUSE_RESOURCE_UPDATE:

			/* get quota-id which is associated with the updated quota-part */
			stat = DF_GetInstanceQuotaId(p_info->construction_info.p_internal_info->rm_info.info.conflicted_uses.resource_identifier.instance_id, &update_quota);
			XERR_OK_AB(stat);
			break;

		default:
			break;
		} /* switch */

		if ( update_quota != p_conf->conf_info.quota_id)
		{
			/* Check if quota id is relevant for this conflict */
			XDEBUG_LOW_REPORT_1(0u, "irrelevant quota %d", update_quota);
			*p_is_relevant = XFALSE;
		}
		else if ((p_conf->conf_info.instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL) &&
			(p_info->construction_info.p_internal_info->rm_info.info.conflicted_uses.resource_identifier.instance_id != p_conf->conf_info.instance_id)) {
			/* Check if quota-part id is relevant for this conflict */
			XDEBUG_LOW_REPORT_1(0u, "irrelevant disk-instance 0x%x", p_info->construction_info.p_internal_info->rm_info.info.conflicted_uses.resource_identifier.instance_id);
			*p_is_relevant = XFALSE;
		}

	}/* if (Update information is relevant for this conflict type) */

	XDEBUG_EXIT_POINT;
	if (update_cause != E_DIC_CREATION_CAUSE_UNDEF)
	{
		XDEBUG_LOW_REPORT_1(0u, "update %s relevant",
			( (*p_is_relevant == XFALSE) ? "is not" : "is" ));
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsPlainViewed (
		_in_		RCM_JOB						*p_job,
		_out_		XBOOL						*is_plain_viewed)
/*!<
  \Description: Checks if given job is viewed without any additional attributes
				such as keep, copy etc. RB is considered as a recording which
				is not plain viewed.
  \Parameters:
      \- p_job : The job tested if it is plain viewed.
      \- is_plain_viewed : XTRUE if job is plain viewed, XFALSE otherwise.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsPlainViewed)
	XSTATUS stat = X_OK;

	/* Job type of given parameter job */
	RCM_JOB_TYPE job_type;

	stat = JOB_GetType(p_job, &job_type);
	XERR_AB(stat == X_OK);

	XDEBUG_HIGH_REPORT_1(0u, "Job type %s", type2str(job_type));

	switch (job_type)
	{
		case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			*is_plain_viewed = XFALSE;
		XDEBUG_HIGH_REPORT_1(0u, "RB - is plain viewed %d", *is_plain_viewed);
			break;
		case E_RCM_JOB_TYPE_RECORDING:
			stat = IsRecordingPlainViewed(p_job, is_plain_viewed);
		XDEBUG_HIGH_REPORT_1(0u, "Recording - is plain viewed %d", *is_plain_viewed);
			XERR_AB(stat == X_OK);
			break;
		case E_RCM_JOB_TYPE_LIVE:
		default:
			XDEBUG_ASSERT_ZERO ("Live or Illegal job type");
			XERR_RAISE(stat, X_ERROR); /* For non-debug versions */
	} /* switch */

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsRecordingPlainViewed (
		_in_		RCM_JOB						*p_job,
		_out_		XBOOL						*is_plain_viewed)
/*!<
  \Description: Checks if recording job is plain viewed, i.e. without any additional
				attributes such as keep, copy etc.
  \Parameters:
      \- p_job : The recording job tested if it is plain viewed.
      \- is_plain_viewed : XTRUE if job is plain viewed, XFALSE otherwise.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsRecordingPlainViewed )
	XSTATUS stat = X_OK;

	/* Recording job properties that a combination of them determines whether
	recording job is plain viewed */
    XBOOL   is_rb, is_played, is_keep, is_copy,
            is_ippv, is_viewed, is_ca_viewed, is_oppv;

    XDEBUG_HIGH_REPORT_1(0u, "checking job 0x%x", p_job);

	/* Check if recording job has RB attirubte */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_RB, PROP_USE_ILLEGAL, &is_rb);
	XERR_AB (stat == X_OK);

    /* Events being played */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_PLAYING, PROP_USE_ILLEGAL, &is_played);
	XERR_AB (stat == X_OK);

    /* Events set to "Keep" */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_KEEP, PROP_USE_ILLEGAL, &is_keep);
	XERR_AB (stat == X_OK);

	/* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
	/* OPPV events */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &is_oppv);
    XERR_AB (stat == X_OK);

	    /* PPV events */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &is_ippv);
    XERR_AB (stat == X_OK);

    /* Events set to "Copy" */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_COPY, PROP_USE_ILLEGAL, &is_copy);
	XERR_AB (stat == X_OK);

	    /* Viewed events. Both viewed and CA viewed */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_VIEWED, PROP_USE_ILLEGAL, &is_viewed);
    XERR_AB (stat == X_OK);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_CA_VIEWED, PROP_USE_ILLEGAL, &is_ca_viewed);
    XERR_AB (stat == X_OK);

	XDEBUG_HIGH_REPORT_8(0u, "is_rb %d is_played %d is_keep %d is_copy %d is_oppv %d is_ippv %d is_viewed %d is_ca_viewed %d",
		is_rb, is_played, is_keep, is_copy, is_oppv, is_ippv, is_viewed, is_ca_viewed);

	*is_plain_viewed = CAST2BOOL(
		(!is_rb) && (!is_played) && (!is_keep) && (!is_copy) && (!is_oppv) && (!is_ippv) &&
		(is_viewed || is_ca_viewed)
		);

	XDEBUG_HIGH_REPORT_1(0u, "is plain viewed %d", *is_plain_viewed);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}



/*---------------------------------------------------------------------------*/
PRVFUNC PRIORITY_GROUP GetJobPriorityGroup(
									_in_		RCM_JOB			*p_job)
/*!<
  \Description: Returns the priority group of the lowest priority active recording.
				See definition of PRIORITY_GROUP.
  \Parameters:
      \- p_job : The job which for which priority group is checked.
  \Returns: The job's priority group.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetJobPriorityGroup)
	XSTATUS stat = X_OK;

	/* Job type of given job */
	RCM_JOB_TYPE job_type;

	/* Booleans denoting whether given job maintains the respective properties */
	XBOOL is_playing = XFALSE;
	XBOOL is_rb = XFALSE;
	XBOOL is_keep = XFALSE;
	XBOOL is_copy = XFALSE;
	XBOOL is_ppv = XFALSE;
	XBOOL is_viewed = XFALSE;
	XBOOL is_ca_viewed = XFALSE;
	/* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
	XBOOL is_oppv = XFALSE;

	/* Result of function */
	PRIORITY_GROUP result = E_PRIORITY_GROUP_UNDEFINED;

    /* Highest priority group */

    /* Review Buffer file */
	stat = JOB_GetType(p_job, &job_type);
	XERR_AB (stat == X_OK);
	XDEBUG_HIGH_REPORT_1(0u, "Job type %s", type2str(job_type));

	/* Jobs offered for deletion are always recording jobs */
	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);

	/* High priority group */

	/* Events being played */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_PLAYING, PROP_USE_ILLEGAL, &is_playing);
	XERR_AB (stat == X_OK);
    XDEBUG_HIGH_REPORT_1(0u, "Job %s playing",(is_playing == XTRUE)?"is":"is not");

	/* RB file */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_RB, PROP_USE_ILLEGAL, &is_rb);
	XERR_AB (stat == X_OK);
    XDEBUG_HIGH_REPORT_1(0u, "Job %s RB",(is_rb == XTRUE)?"is":"is not");

	/* Middle priority group */

    /* Events set to "Keep" */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_KEEP, PROP_USE_ILLEGAL, &is_keep);
    XDEBUG_HIGH_REPORT_1(0u, "Job %s keep", (is_keep == XTRUE) ? "is" : "is not");
    XERR_AB (stat == X_OK);

    /* HNEEMAN Fix for CQ#NDSqc00118723, Adding OPPV */
	/* OPPV events */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_OPPV, PROP_USE_ILLEGAL, &is_oppv);
    XERR_AB (stat == X_OK);

    /* Viewed PPV events */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_IPPV, PROP_USE_ILLEGAL, &is_ppv);
    XERR_AB (stat == X_OK);

	/* From PSC: SKY specified that VIEWED is either CA_VIEWED or VIEWED from live */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_VIEWED, PROP_USE_ILLEGAL, &is_viewed);
	XERR_AB (stat == X_OK);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_CA_VIEWED, PROP_USE_ILLEGAL, &is_ca_viewed);
	XERR_AB (stat == X_OK);

	/* Events set to "Copy" */
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_COPY, PROP_USE_ILLEGAL, &is_copy);
	XERR_AB (stat == X_OK);

	#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
	if(is_rb)
	{
		result = E_PRIORITY_GROUP_LOWEST;
	}
	else if (is_playing )
	{
		result = E_PRIORITY_GROUP_HIGHEST;
	}
	#else
	if (is_playing || is_rb)
	{
		result = E_PRIORITY_GROUP_HIGHEST;
	}
	#endif

	#ifdef XTVSER_FEATURE_RCM_VIEWED_PPV_IN_LOWER_PRIORITY_GROUP

	else if (is_keep || ((is_oppv || is_ppv) && (!(is_viewed) && !(is_ca_viewed))) || is_copy)
	{
		result = E_PRIORITY_GROUP_MIDDLE;
	}

	#else

	else if (is_keep || ((is_oppv || is_ppv) && ((is_viewed) || (is_ca_viewed))) || is_copy)
	{
		result = E_PRIORITY_GROUP_MIDDLE;
	}

	#endif

	else
	{
		/* If not any of the above it must be lowest priority group */
		result = E_PRIORITY_GROUP_LOWEST;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "result %d", result);
	return result;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS NotifyEPGOpen(
  		_in_		DISK_IMM_CONFLICT			*p_dic,
		_in_		XCLIENT_ID					epg_client_id,
		_in_		XLOCATOR					*p_client_locator,
		_in_		E_XRCM_DISK_CONF_MODE		notification_type,
		_in_		XBOOL						bOverride)
/*!<
  \Description: Notify EPG of conflict.
  \Parameters:
      \- p_conf : The conflict which is passed to EPGs
      \- epg_client_id : The client id of the EPG instance to which notification
						 is sent.
	  \- p_client_locator : The XLOCATOR associated with the client to which
							the notification is sent.
      \- notification_type : Either 'suggestion' or 'warning'
	  \- bOverride : If true, and epg was already notified - override the existing resolution. if flase,
						and epg was already notified - do nothing.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(NotifyEPGOpen)
	XSTATUS stat = X_OK;

	XCLIENT_NOTIFY_FILTER_DATA filter_data;

	int i = 0; /* Loop variable */

	XULONG epg_dest_id = 0;

	XBOOL send_notification = XTRUE;
	XBOOL override_resolution = XFALSE;

	/* Check if EPG was already notified of conflict */
	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if (p_dic->resolvers[i].client_id == epg_client_id)
		{
			if (p_dic->resolvers[i].is_used_context == XTRUE)
			{
				XDEBUG_LOW_REPORT_1(0u, "EPG %d has already been notified of conflict", epg_client_id);
				send_notification = XFALSE;
				if (bOverride) {
					XDEBUG_LOW_REPORT_0(0u, "Overriding existing resolution, due to conflict update");
					override_resolution = XTRUE;
					p_dic->resolvers[i].is_used_context = XFALSE;
				}
			}
		}
	}

	if ((send_notification == XTRUE) || (override_resolution == XTRUE))
	{
		/* Get EPG destination */
		stat = RCM_DEST_LOCATOR_ReadDestination(p_client_locator, &epg_dest_id);
		XERR_OK_AB(stat);

		/* Initialize resolution context */
		stat = BuildResolutionContext (p_dic, epg_client_id, notification_type, epg_dest_id);
		XERR_OK_AB(stat);

		if (send_notification) {

			/* Build notification data */
			filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION;
			filter_data.filter_data.destination = p_client_locator;

			XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG ,
				"rcm_client_id = %d epg_client_id = %d event = %d identifer = %d",
				rcm_xclient_id, epg_client_id, (XUSHORT)E_XRCM_NOTIFY_CONFLICT_OPENED,
				p_dic->abstract_conflict.external_handle);

			/* Send notification to EPG */
			stat =  XCLIENT_SendNotification(
				rcm_xclient_id,											/* from_client_id */
				epg_client_id,											/* to_client_id */
				(XUSHORT)E_XRCM_NOTIFY_CONFLICT_OPENED,					/* event */
				p_dic->abstract_conflict.external_handle,				/* identifier */
				0,														/* result */
				&filter_data											/* notify filter data */
				);
			XERR_AB (stat == X_OK);

			/* Increment reference count */
			p_dic->handles_issued++;

			/* Update relevant conflict info if creation cause if job assignment */
			if (p_dic->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT)
			{
				if (p_dic->num_conflict_triggers >= MAX_CLIENT_INSTANCES)
				{
					/* If the array is full (which it shouldn't be) fail the call */
					XDEBUG_ASSERT_ZERO("Conflict triggers array is full");
					XERR_RAISE(stat, X_ERROR);
				}
				p_dic->conflict_triggers[p_dic->num_conflict_triggers].job =
					p_dic->conf_info.specific.assigning_job;
				p_dic->conflict_triggers[p_dic->num_conflict_triggers].notified_client_id =
					epg_client_id;
				p_dic->num_conflict_triggers++;
			}
		}
	}

#ifdef RCM_PATCHES
/* Eitan: Disk mode should be part of the resolution context */
	p_dic->effective_disk_conf_mode = notification_type;
#endif /* RCM_PATCHES */

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );

	MIL_LOG_2(stat,NOTIFY_UI_DISK_IMM_CONFLICT__CONFLICT_HANDLE_x_NOTIFY_TYPE_d,
			p_dic->abstract_conflict.external_handle, E_XRCM_NOTIFY_CONFLICT_OPENED);

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS NotifyEPGResolved(
  		_in_		DISK_IMM_CONFLICT			*p_dic,
		_in_		XCLIENT_ID					epg_client_id,
		_in_		XLOCATOR					*p_client_locator)
/*!<
  \Description: Notify EPG of conflict.
  \Parameters:
      \- p_conf : The conflict which is passed to EPGs
      \- epg_client_id : The client id of the EPG instance to which notification
						 is sent.
	  \- p_client_locator : The XLOCATOR associated with the client to which
							the notification is sent.
      \- notification_type : Either 'suggestion' or 'warning'
	  \- bOverride : If true, and epg was already notified - override the existing resolution. if flase,
						and epg was already notified - do nothing.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(NotifyEPGResolved)
	XSTATUS stat = X_OK;

	XCLIENT_NOTIFY_FILTER_DATA filter_data;

	/* Build notification data */
	filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION;
	filter_data.filter_data.destination = p_client_locator;

	XDEBUG_LOW_REPORT_4(0u ,
		"rcm_client_id = %d epg_client_id = %d event = %d identifer = %d",
		rcm_xclient_id, epg_client_id, (XUSHORT)E_XRCM_NOTIFY_CONFLICT_RESOLVED,
		p_dic->abstract_conflict.external_handle);

	/* Send notification to EPG */
	stat =	XCLIENT_SendNotification(
						rcm_xclient_id, 										/* from_client_id */
						epg_client_id,											/* to_client_id */
						(XUSHORT)E_XRCM_NOTIFY_CONFLICT_RESOLVED,				/* event */
						p_dic->abstract_conflict.external_handle,				/* identifier */
						0,														/* result */
						&filter_data											/* notify filter data */
						);
	XERR_AB (stat == X_OK);

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );

	return stat;

}

/*-----------------------------------------------------------------------------------------*
\Description: An instruction to the conflict to resolve itself on a specific disk instance.
\Parameters:
\- p_conf : The conflict called to resolve itself (p_conf->conf_info.instance_id should be legal).
\- p_fail_info : Failure Information. Relevant for assign context.
*------------------------------------------------------------------------------------------*/
PRVFUNC XSTATUS ResolveOnDisk (
						 _in_		DISK_IMM_CONFLICT			*p_conf,
						 _out_		RCM_JOB_FAIL_REASON_INFO	*p_fail_info)
{
	XDEBUG_DEFINE_FUNC(ResolveOnDisk)
	XSTATUS     stat = X_OK;

	XDEBUG_ASSERT(p_conf->conf_info.instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL);

	switch (p_conf->conf_info.quota_id) {
			case XQUOTA_ID_NETWORK :
#ifdef XTVSER_FEATURE_CSER_ENABLE
				stat = ResolveConflictForCSER (p_conf, p_fail_info);
				XERR_OK_AB(stat);
#else
				stat = NetworkQuotaResolution(p_conf, p_fail_info);
				XERR_OK_AB(stat);
#endif
				break;

			case XQUOTA_ID_USER :
			default:
				stat = UserQuotaResolution(p_conf, p_fail_info);
				XERR_OK_AB(stat);
				break;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}
/*---------------------------------------------------------------------------*
  \Description: An instruction to the conflict to resolve itself.
  \Parameters:
      \- p_conf : The conflict called to resolve itself
	  \- p_fail_info : Failure Information. Relevant for assign context.
*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Resolve (
  		_in_		DISK_IMM_CONFLICT			*p_conf,
		_out_		RCM_JOB_FAIL_REASON_INFO	*p_fail_info)
{
	XDEBUG_DEFINE_FUNC(Resolve)

    XSTATUS     stat = X_OK;
    XBOOL       is_threshold_passed = XFALSE;
    XBOOL       isNotifyRequired = XTRUE;
	XBOOL		isResolutionSessionOpen = XFALSE;
	XDURATION	free_quota_in_sec = 0;
	XQUOTA_PART_HANDLE	quota_part_id = XQUOTA_PART_ILLEGAL;
	DISK_IMM_CONFLICT	dummyConflicts[MAX_CONCURRENT_DISKS];
	RCM_RESOURCE_INSTANCE_ID quotaInstanceIds[MAX_CONCURRENT_DISKS];
	int			numInstances;
	DISK_IMM_CONFLICT* p_selectedConf = XNULL;

	int			i = 0; /* Loop variable */

	XBOOL       is_active_rec_stopped = XFALSE;
	XBOOL 		urcm_client_exist = XFALSE;

	XDEBUG_LOW_REPORT_1(0u, "creation cause %d", p_conf->conf_info.creation_cause);

	if (p_conf->conf_info.instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
		/* Conflict is already associated with a specific disk-instance. Run resolution on this instance */
		XDEBUG_LOW_REPORT_1(0u, "Resolving conflict on the associated disk instance-id 0x%x", p_conf->conf_info.instance_id);
		stat = ResolveOnDisk(p_conf, p_fail_info);
		XERR_OK_AB(stat);
	}
	else {
		/* Conflict is not yet associated with a specific disk-instance. run dummy resolution on any relevant
			disk-instance (according to Quota-Id), then choose best resolution in order to focus on one specific
			disk-instance, and then continue resolution on the chosen disk-instance. */
		stat = DF_GetActiveInstancesForQuota(p_conf->conf_info.quota_id, quotaInstanceIds, &numInstances);
		XERR_AB((stat == X_OK) && (numInstances > 0) && (numInstances <= MAX_CONCURRENT_DISKS));

		if (numInstances > 1) {
			/* prepare dummy conflict per disk-instance for simulation */
			for (i=0; i < numInstances; i++) {
				XDEBUG_LOW_REPORT_1(0u, "Starting resolution-simulation on disk instance-id 0x%x",quotaInstanceIds[i]);
				memcpy(&(dummyConflicts[i]), p_conf, sizeof(DISK_IMM_CONFLICT));
				dummyConflicts[i].conf_info.instance_id = quotaInstanceIds[i];
				dummyConflicts[i].conf_info.host_id = RCM_SINGLE_HOST;
				dummyConflicts[i].simulation.simulation_id = i;
				dummyConflicts[i].simulation.canceled_jobs_num = 0;

				/* Resolve on each specific disk - in simulation mode (no real action is taken) */
				stat = ResolveOnDisk(&(dummyConflicts[i]), p_fail_info);
				XERR_OK_AB(stat);
			}

			/* The results of the simulation are saved inside the conflict. Sends all dummy conflicts
			to project-specific-filter function, in order to choose the best solution.
			The disk-instance which is associated with the selected solution - will be set as the disk-instance-id
			in the "real" conflict */
			stat = AP_FindBestDiskImmResolution(dummyConflicts, numInstances, &p_selectedConf);
			XERR_OK_AB(stat);
			p_conf->conf_info.instance_id = p_selectedConf->conf_info.instance_id;
			p_conf->conf_info.host_id = RCM_SINGLE_HOST;
			XDEBUG_HIGH_REPORT_1(0u, "Selected to resolve conflict on disk instance-id %d", p_conf->conf_info.instance_id);
		}
		else if (numInstances == 1) {
			/* only one disk instance for the relevant quota-id. set its id in the conflict */
			p_conf->conf_info.instance_id = quotaInstanceIds[0];
			p_conf->conf_info.host_id = RCM_SINGLE_HOST;
			XDEBUG_HIGH_REPORT_1(0u, "Selected to resolve conflict on the only one relevant disk instance-id %d", quotaInstanceIds[0]);
		}

		/* resolve again (now for real) on a specific disk instance */
		stat = ResolveOnDisk(p_conf, p_fail_info);
		XERR_OK_AB(stat);
	}

	/* Check if threshold was passed */
    stat = CheckThresholdPassed(p_conf, &is_threshold_passed);
	XERR_OK_AB(stat);

    stat = IsThresholdNotifyRequired(p_conf->conf_info.quota_id, &isNotifyRequired);
	XERR_OK_AB(stat);

	/* CQ96339 - Check if there is an open session with some EPG. If there is
	such a resolution session - do not stop all active recordings automatically.
	except if disk is 1 minute before its end */
	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if ( (p_conf->resolvers[i].is_used_context == XTRUE) &&
			 (p_conf->resolvers[i].released_by_client == XFALSE) )
		{
			XDEBUG_LOW_REPORT_1(0u, "There is an open session with EPG %d",
				p_conf->resolvers[i].client_id);
			isResolutionSessionOpen = XTRUE;

			/* Assuming URCM client will release the client registration after resolve notification
				is sent thought session is opened still in RCM. */
			if ((FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_UNIFIED_RCM)) && is_threshold_passed)
			{
				urcm_client_exist = XTRUE;
				isResolutionSessionOpen = XFALSE;
			} /* for URCM */
			break;
		}
	}

	stat = RM_GetDiskQuotaPartId(p_conf->conf_info.instance_id, &quota_part_id);
	XERR_OK_AB(stat);
	stat = XQUOTA_GetFreeSizeInSeconds(quota_part_id, &free_quota_in_sec);
	XERR_OK_AB(stat);

	if (XQUOTA_ERR_OVER_SIZE == stat)
	{
		/* Protective programming to avoid crashes */
		free_quota_in_sec = 0;
		stat = X_OK;
	}
	XERR_OK_AB(stat);
	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG ,
		"Quota-part id 0x%x free size in sec %d session open %d",
		quota_part_id, free_quota_in_sec, isResolutionSessionOpen);

	/* Stop all active recordings if threshold was passed and there is no
	open resolution session OR if there is less than MIN_THRESHOLD_IN_MINUTES minutes of free
	quota space */
	if(urcm_client_exist == XFALSE)
	{
    if ( (is_threshold_passed && isNotifyRequired && (isResolutionSessionOpen == XFALSE))
		|| (free_quota_in_sec < MIN_THRESHOLD_IN_MINUTES * SEC_PER_MIN) )
	{
		stat = StopAllActiveRecordings(p_conf);
        XERR_OK_AB(stat);

		if (stat == XSTATUS_OK)
		{
			is_active_rec_stopped = XTRUE;
		}
	}
    }

	/* Finalize resolutions (if any exist) */
	stat = RM_CompleteResolution();
	XERR_OK_AB(stat);

	/* Sending resolve notification to URCM only on threshold passed and active recordings are stopped */
	if ((stat == XSTATUS_OK) && urcm_client_exist && is_active_rec_stopped)
	{
		if (p_conf->disk_mode != E_XDEL_MODE_AUTO)
		{
			stat = NotifyConflict(p_conf, E_XRCM_NOTIFY_CONFLICT_RESOLVED, E_XRCM_DISK_CONF_MODE_UNDEF);
			XERR_AB (stat == X_OK);
		}
	}

	/* reset override-resolution flag - for next resolutions (XTRUE is relevant only for the current resolution) */
	if (p_conf->override_resolution) {
		p_conf->override_resolution = XFALSE;
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetLowestPriorityRecordings(
		_in_		DISK_IMM_CONFLICT			*p_conf,
		_in_out_	VIEW_REFERENCE				**p_ref_addr,
		_in_		void						*p_view_data,
		_in_		RCM_VIEW_ID					view_id,
		_in_		RCM_VIEW_ID					parent_id,
		_in_		XBOOL						persist_view,
		_out_		XRCM_JOB_SET				*p_lp_jobs_set)
/*!<
  \Description: Gets the lowest priority recording according to given view id.
				This is used to retrieve both lowest priority job to stop and
				lowest priority job to delete.
  \Parameters:
      \- p_conf : The disk conflict which is currently resolved.
	  \- p_ref_addr : The address of a view reference. If persist_view is
					  XTRUE then the view reference obtained in the function
					  is not released, otherwise it is released and nullified.
      \- view_id : View ID from which recording is retrieved.
	  \- parent_view_id : View id parent of given view_id (See above).
	  \- persist_view : XTRUE if view should not be disabled after retrieving
						job, XFALSE otherwise.
      \- p_lp_jobs_set : Job set of the lowest priority recordings according
						 view id.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetLowestPriorityRecordings)

	XSTATUS				stat = X_OK;
	XSTATUS				exit_point_stat = X_OK;

	OBC					obc = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	VIEW_REFERENCE		*p_parent_view_ref = XNULL;
	XBOOL				itr_dirty = XFALSE;
    XBOOL               has_next;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf;

    /* safe init */
    p_lp_jobs_set->actual_num_jobs = 0;
    p_lp_jobs_set->is_all = XTRUE;

	if(*p_ref_addr != XNULL)
	{
		/* If view is already active the disable old view and release its
		reference */
		stat = OBC_View_Disable((*p_ref_addr)->view);
		XERR_AB(stat == X_OK);

		/* release the reference */
		stat = VIEWS_MANAGER_ReleaseViewReference(*p_ref_addr);
		XERR_AB(stat == X_OK);
	}

	/* get obc reference */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	/* get parent reference */
	stat = VIEWS_MANAGER_GetViewReference(parent_id, &p_parent_view_ref);
	XERR_OK_AB(stat);

	/* get reference to the desired view into the correct holder */
	stat = VIEWS_MANAGER_GetViewReference(view_id, p_ref_addr);
	XERR_OK_AB(stat);

	/* Enable view */
	stat = OBC_View_Enable((*p_ref_addr)->view, obc,
		p_parent_view_ref->view, p_view_data);
	XERR_AB(stat == X_OK);

    stat = OBC_View_GetIterator(obc, (*p_ref_addr)->view, &itr);
	XERR_OK_AB(stat);


	/* Get job from jobs query */
	stat = OBC_Iterator_GetNext(itr, p_lp_jobs_set->max_jobs,
		p_lp_jobs_set->p_jobs, &p_lp_jobs_set->actual_num_jobs, &itr_dirty);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(itr_dirty == XFALSE);

	stat = OBC_Iterator_HasNext(itr, &has_next);
	XERR_OK_AB(stat);

	p_lp_jobs_set->is_all = CAST2BOOL(!has_next);

	XDEBUG_EXIT_POINT;
    if (itr != XNULL)
	{
		/* Need to release the iterator */
		exit_point_stat = OBC_View_ReleaseIterator(itr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
	}

	if (persist_view == XFALSE)
	{
		/* disable view */
		exit_point_stat = OBC_View_Disable((*p_ref_addr)->view);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;

		/* release of the parent is not required since it must be shared */

		/* release reference */
		exit_point_stat = VIEWS_MANAGER_ReleaseViewReference(*p_ref_addr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;

		*p_ref_addr = XNULL;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ResolveAuto(
  		_in_		DISK_IMM_CONFLICT			*p_conf,
		_in_		XRCM_JOB_HANDLE				lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE				lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE				*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT		*p_result)
/*!<
  \Description: Resolves a disk conflict when disk mode is Auto
  \Parameters:
      \- p_conf : The disk conflict that is resolved
      \- lp_stored_rec_handle : Handle of the lowest priority stored recording
								job. Function assumes it is a valid handle.
      \- lp_active_rec_handle : Handle of the lowest priority active recording
								job. Function assumes it is a valid handle.
	  \- p_job_in_resolution :	In case of an automatic resolution, returns the
								job that was stopped/cancelled in resolution.
      \- p_result : Result of resolution
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ResolveAuto)

	XSTATUS stat = X_OK;

	/* Matching Job pointers to handles */
	RCM_JOB *p_lp_stored_rec, *p_lp_active_rec;
	/* Job type of lowest priority active recording */
	RCM_JOB_TYPE lp_active_rec_type;
	/* Denote whether lowest priority stored recording is a viewed event
	with no other flags */
	XBOOL is_plain_viewed = XFALSE;
	/* Priority group of lowest priority active recording, See XT-T314 */
	PRIORITY_GROUP priority_group;
	/* Denote whether this is a simulation process, in which real actions should not be executed */
	XBOOL is_simulation = (p_conf->simulation.simulation_id == DIC_SIMULATION_ID_ILLEGAL) ? XFALSE : XTRUE;

	XDEBUG_ASSERT (lp_stored_rec_handle != XRCM_JOB_HANDLE_ILLEGAL &&
		lp_active_rec_handle != XRCM_JOB_HANDLE_ILLEGAL);

	/* Safe init */
	*p_job_in_resolution = XRCM_JOB_HANDLE_ILLEGAL;

	/* Get job objects */
	stat = JOBS_GetJobByHandle(lp_active_rec_handle, &p_lp_active_rec);
	XERR_AB (stat == X_OK);

	stat = JOBS_GetJobByHandle(lp_stored_rec_handle, &p_lp_stored_rec);
	XERR_AB (stat == X_OK);

	/* RB jobs are treated differently */
	stat = JOB_GetType(p_lp_active_rec, &lp_active_rec_type);
	XERR_OK_AB(stat);
	XDEBUG_HIGH_REPORT_1(0u, "lp_active job type %s", type2str(lp_active_rec_type));

	if (lp_active_rec_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
	{
		/* Lowest priority active recording is RB */

		/* In auto mode viewed events are deleted to make way for RB */
		stat = IsPlainViewed(p_lp_stored_rec, &is_plain_viewed);
		XDEBUG_HIGH_REPORT_1(0u, "is_plain_viewed %d", is_plain_viewed);

		XERR_AB(stat == X_OK);
		if (is_plain_viewed)
		{
			if (!is_simulation) {
				stat = SendInstructionDeleteFromDisk(p_conf, lp_stored_rec_handle);
				XERR_AB(stat == X_OK);
			}
			*p_result = E_DIC_RESOLUTION_RESULT_AUTO;
			*p_job_in_resolution = lp_stored_rec_handle;
		}
		else
		{
			/* Stop RB */
			if (!is_simulation) {
				stat = SendInstructionStopActiveRec(p_conf, lp_active_rec_handle);
				XERR_AB(stat == X_OK);
			}
			*p_result = E_DIC_RESOLUTION_RESULT_AUTO;
			*p_job_in_resolution = lp_active_rec_handle;
		} /* else */
	} /* if lp_active is RB*/
	else
	{
		/* Active recording to stop is FG or BG. Get priority group of lowest
		priority stored recording */
		priority_group = GetJobPriorityGroup(p_lp_stored_rec);
		XDEBUG_LOW_REPORT_1(0u, "Priority group of lp stored recording is %s",
			(priority_group == E_PRIORITY_GROUP_HIGHEST) ? "highest" :
		((priority_group == E_PRIORITY_GROUP_MIDDLE) ? "middle" : "lowest"));
		switch (priority_group)
		{
			case E_PRIORITY_GROUP_HIGHEST:
				/* Stop lowest priority recording job automatically */
				if (!is_simulation) {
					stat = SendInstructionStopActiveRec(p_conf, lp_active_rec_handle);
					XERR_AB(stat == X_OK);
				}
				*p_result = E_DIC_RESOLUTION_RESULT_AUTO;
				*p_job_in_resolution = lp_active_rec_handle;
			break;
			case E_PRIORITY_GROUP_MIDDLE:
				if (!is_simulation) {
					stat = NotifyConflict(p_conf, E_XRCM_NOTIFY_CONFLICT_OPENED, E_XRCM_DISK_CONF_MODE_SUGGESTION);
					*p_result = E_DIC_RESOLUTION_RESULT_ASYNC;
				}
				else {
					/* In simulation - simulate the user choose to delete a job instead of stopping an active recording.
					because the simulation should reflect the worst case of job-deletions from the disk. */
					*p_result = E_DIC_RESOLUTION_RESULT_AUTO;
					*p_job_in_resolution = lp_stored_rec_handle;
				}
				break;
			case E_PRIORITY_GROUP_LOWEST:
				if (!is_simulation) {
					stat = SendInstructionDeleteFromDisk (p_conf, lp_stored_rec_handle);
					XERR_AB(stat == X_OK);
				}
				*p_result = E_DIC_RESOLUTION_RESULT_AUTO;
				*p_job_in_resolution = lp_stored_rec_handle;
				break;
			default:
				XDEBUG_ASSERT_ZERO("Unknown Priority Group");
				break;
		} /* switch */
	} /* else --> lp_active != RB */

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ResolveWarn(
  		_in_		DISK_IMM_CONFLICT			*p_conf,
		_in_		XRCM_JOB_HANDLE				lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE				lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE				*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT		*p_result)
/*!<
  \Description: Resolves a disk conflict when disk mode is Warn
  \Parameters:
      \- p_conf : The disk conflict that is resolved
      \- lp_stored_rec_handle : Handle of the lowest priority stored recording
								job. Function assumes it is a valid handle.
      \- lp_active_rec_handle : Handle of the lowest priority active recording
								job. Function assumes it is a valid handle.
	  \- p_job_in_resolution :	In case of an automatic resolution, returns the
								job that was stopped/cancelled in resolution.
      \- p_result : Result of resolution
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	return CommonResolve(p_conf, lp_stored_rec_handle, lp_active_rec_handle,
		p_job_in_resolution, p_result);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ResolveManual(
  		_in_		DISK_IMM_CONFLICT			*p_conf,
		_in_		XRCM_JOB_HANDLE				lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE				lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE				*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT		*p_result)
/*!<
  \Description: Resolves a disk conflict when disk mode is Manual
  \Parameters:
      \- p_conf : The disk conflict that is resolved
      \- lp_stored_rec_handle : Handle of the lowest priority stored recording
								job. Function assumes it is a valid handle.
      \- lp_active_rec_handle : Handle of the lowest priority active recording
								job. Function assumes it is a valid handle.
 	  \- p_job_in_resolution :	In case of an automatic resolution, returns the
								job that was stopped/cancelled in resolution.
      \- p_result : Result of resolution
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	return CommonResolve(p_conf, lp_stored_rec_handle, lp_active_rec_handle,
		p_job_in_resolution, p_result);
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CommonResolve(
  		_in_		DISK_IMM_CONFLICT			*p_conf,
		_in_		XRCM_JOB_HANDLE				lp_stored_rec_handle,
		_in_		XRCM_JOB_HANDLE				lp_active_rec_handle,
		_out_		XRCM_JOB_HANDLE				*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT		*p_result)
/*!<
  \Description: Since algorithm for resolving Immdiate Disk conflicts
				is almost identical when disk mode is warn or manual, both
				use this function.
				The only difference between the two is that if the
				lowest priority stored recording is from the lowest priority
				group then in manual mode EPG presents a suggestion to the
				viewer, while in warning mode a warning is presented.

  \Parameters:
      \- p_conf : The disk conflict that is resolved
      \- lp_stored_rec_handle : Handle of the lowest priority stored recording
								job. Function assumes it is a valid handle.
      \- lp_active_rec_handle : Handle of the lowest priority active recording
								job. Function assumes it is a valid handle.
  	  \- p_job_in_resolution :	In case of an automatic resolution, returns the
								job that was stopped/cancelled in resolution.
      \- p_result : Result of resolution
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CommonResolve)

	XSTATUS stat = X_OK;

	/* Matching Job pointers to handles */
	RCM_JOB *p_lp_stored_rec, *p_lp_active_rec;
	/* Job type of lowest priority active recording */
	RCM_JOB_TYPE lp_active_rec_type;
	/* Priority group of lowest priority active recording, See XT-T314 */
	PRIORITY_GROUP priority_group;

	XDEBUG_ASSERT (lp_stored_rec_handle != XRCM_JOB_HANDLE_ILLEGAL &&
		lp_active_rec_handle != XRCM_JOB_HANDLE_ILLEGAL);

    XDEBUG_HIGH_REPORT_2(0u, "lp_active 0x%x lp_stored 0x%x", lp_active_rec_handle,
		lp_stored_rec_handle);

	/* Safe init */
	*p_job_in_resolution = XRCM_JOB_HANDLE_ILLEGAL;

	/* Get job objects */
	stat = JOBS_GetJobByHandle(lp_active_rec_handle, &p_lp_active_rec);
	XERR_AB (stat == X_OK);

	stat = JOBS_GetJobByHandle(lp_stored_rec_handle, &p_lp_stored_rec);
	XERR_AB (stat == X_OK);

	/* RB jobs are treated differently */
	stat = JOB_GetType(p_lp_active_rec, &lp_active_rec_type);
	XERR_OK_AB(stat);
	XDEBUG_HIGH_REPORT_1(0u, "lp_active job type %s", type2str(lp_active_rec_type));
	if (lp_active_rec_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
	{
		/* Lowest priority active recording is RB */

		/* Stop RB */
		stat = SendInstructionStopActiveRec	(p_conf, lp_active_rec_handle);
		XERR_AB(stat == X_OK);
		*p_job_in_resolution = lp_active_rec_handle;
		*p_result = E_DIC_RESOLUTION_RESULT_AUTO;
	} /* if lp_active is RB */
	else
	{
		/* Active recording to stop is FG or BG. Get priority group of lowest
		priority stored recording */
		priority_group = GetJobPriorityGroup(p_lp_stored_rec);
		XDEBUG_LOW_REPORT_1(0u, "Priority group of lp stored recording is %s",
			(priority_group == E_PRIORITY_GROUP_HIGHEST) ? "highest" :
		((priority_group == E_PRIORITY_GROUP_MIDDLE) ? "middle" : "lowest"));
		switch (priority_group)
		{
			case E_PRIORITY_GROUP_HIGHEST:
				/* Stop lowest priority recording job automatically */
				stat = SendInstructionStopActiveRec (p_conf, lp_active_rec_handle);
				XERR_AB(stat == X_OK);
				*p_job_in_resolution = lp_active_rec_handle;
				*p_result = E_DIC_RESOLUTION_RESULT_AUTO;
			break;
			case E_PRIORITY_GROUP_MIDDLE:
				stat = NotifyConflict(p_conf, E_XRCM_NOTIFY_CONFLICT_OPENED, E_XRCM_DISK_CONF_MODE_SUGGESTION);
				XERR_AB(stat == X_OK);
				*p_result = E_DIC_RESOLUTION_RESULT_ASYNC;
				break;
			case E_PRIORITY_GROUP_LOWEST:
				if (p_conf->disk_mode == E_XDEL_MODE_WARN)
				{
					stat = NotifyConflict(p_conf, E_XRCM_NOTIFY_CONFLICT_OPENED, E_XRCM_DISK_CONF_MODE_WARNING);
					XERR_AB(stat == X_OK);
				}
				else
				{
					stat = NotifyConflict(p_conf, E_XRCM_NOTIFY_CONFLICT_OPENED, E_XRCM_DISK_CONF_MODE_SUGGESTION);
					XERR_AB(stat == X_OK);
				}
				*p_result = E_DIC_RESOLUTION_RESULT_ASYNC;
				break;
			default:
				XDEBUG_ASSERT_ZERO("Unknown Priority Group");
				break;
		} /* switch */
	} /* else --> lp_active != RB */

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TestResolution(_in_ CONFLICT*             p_conflict,
							   _in_ XRCM_SESSION_HANDLE session_handle,
							   _out_ XBOOL              *p_is_resolved)
/*!<
   \Description: Implementation of CONFLICT_TestResolution. See conflict.h for
                          more details.
   \Parameters:
   \- p_conflict :
   \- session_handle :
   \- p_is_resolved :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TestResolution)
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_conflict;
	rcm_un_used_var		= (XULONG) session_handle;

	*p_is_resolved = XTRUE;

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetResolutionBuffer (
  		_in_		CONFLICT					*p_conflict,
		_out_		RESOLUTION					*p_resolution)
/*!<
  \Description: Since resolution buffer size is conflict specific, the conflict
				provides its sessions with their buffers, so the sessions can
				remain generic. This is called by the conflict's session object
				and returns the session's resolution buffer

  \Parameters:
      \- p_conflict : The conflict that provides the resolution buffer
      \- p_resolution_addr : Address of a pointer to the returned resolution.
  \Returns: X_OK or XERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetResolutionBuffer)
	XSTATUS stat = X_OK;

	int i; /* index used to iterate over resolutions */

	DISK_IMM_CONFLICT *p_dic = DIC_DOWNCAST(p_conflict);

	for (i = 0; i < MAX_CONF_SESSIONS; ++i)
	{
		if (p_dic->resolutions_buffer[i].is_occupied == XFALSE)
		{
			/* Found a free buffer */
			p_dic->resolutions_buffer[i].is_occupied = XTRUE;
			p_resolution->num_items = 0;
			p_resolution->jobs_info_arr = p_dic->resolutions_buffer[i].buffer;
			p_resolution->size = MAX_DISK_IMM_QUERY_SIZE;
			break;
		}
	}
	/* Check that a buffer was allocated successfully */
	if (i == MAX_CONF_SESSIONS)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ReleaseResolutionBuffer (
  		_in_		CONFLICT					*p_conflict,
		_in_		RESOLUTION					*p_resolution)
/*!<
  \Description: Release a session's resolution buffer.
				Called by the session when it is done with the buffer
  \Parameters:
      \- p_conflict : The conflict from which resolution was acquired
      \- p_resolution : The resolution buffer to release.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ReleaseResolutionBuffer)
	XSTATUS stat = X_OK;

	int i; /* Index for iterating over resolutions buffer */

	DISK_IMM_CONFLICT *p_dic = DIC_DOWNCAST(p_conflict);

	for (i = 0; i < MAX_CONF_SESSIONS; ++i)
	{
		/* This is based on comparing pointers. */
		if (p_dic->resolutions_buffer[i].buffer == p_resolution->jobs_info_arr)
		{
			/* Found buffer released - mark it as free*/
			p_dic->resolutions_buffer[i].is_occupied = XFALSE;
			break;
		}
	}
	/* Check that a buffer was de-allocated successfully */
	if (i == MAX_CONF_SESSIONS)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CommitExternalResolution (
  		_in_		CONFLICT					*p_conflict,
		_in_		XRCM_SESSION_HANDLE			session_handle,
		_in_		XBOOL						only_if_resolved,
		_out_		XBOOL						*p_is_resolved)
/*!<
  \Description: Commits an asynchronous resolution.
  \Parameters:
      \- p_conflict : The conflict called to commit it's resolution
      \- session_handle : The session that in which resolution was generated.
      \- only_if_resolved : the commit will be executed only if the resolution
	  						solves the conflict
      \- is_resolved : TRUE if the resolution resolved the conflict, FALSE
	  					otherwise
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CommitExternalResolution)

	XSTATUS stat = X_OK;

	DISK_IMM_CONFLICT *p_dic = DIC_DOWNCAST(p_conflict);

	/* Asynchronous resolution built by user */
	RESOLUTION	*p_resolution = XNULL;

	/* Session's client */
	XCLIENT_ID	session_resolver = XCLIENT_ILLEGAL_ID;

	XRCM_JOB_HANDLE	releasing_job = XRCM_JOB_HANDLE_ILLEGAL; /* Shorthand */
    XBOOL           for_delete = XFALSE;

	/* Temporary job object */
	RCM_JOB		*p_job = XNULL;

	int			i = 0; /* Loop variable */
	XRCM_JOB_HANDLE canceled_jobs_arr[MAX_DISK_IMM_QUERY_SIZE];
	XBOOL		for_delete_arr[MAX_DISK_IMM_QUERY_SIZE];
	int			canceled_job_index = 0;

	DIC_ASYNC_RESOLUTION_CONTEXT *p_context = XNULL; /* Shorthand variable */

	/* Jobs that have stopped / were deleted in conflict resolution */
    QUERY_RELEASE_OFFER     release_offer;

	/* Denote whether disk is in a conflict state taking
	resolution into account */
	XBOOL is_conflicted = XFALSE;
	XBOOL valid_release = XFALSE;

	/* Resolution information passed to RM */
	RM_COMMIT_RESOLUTION_JOB_INFO *p_resolution_info; /* Shorthand */
	RM_COMMIT_RESOLUTION_JOB_INFO_SET resolutions_set = {0}; /* Cache resolutions and do not commit
													   if only_if_resolved==XTRUE and conflict is not resolved */

    release_offer.releasing_jobs.size = 0; /* Actual size of release_offer.releasing_jobs.handles_arr */
	release_offer.releasing_jobs.handles_arr = canceled_jobs_arr; /* Point to an existing job handle array */
	release_offer.release_type_arr = for_delete_arr; /* Point to an existing BOOL array */
	resolutions_set.num_items = 0; /* Number of cached resolutions */

	stat = SESSION_GetSessionResolver(session_handle, &session_resolver);
	XERR_OK_AB(stat);

	/* Get resolution from session */
	stat = SESSION_GetResolution(session_handle, &p_resolution);
	XERR_AB(stat == X_OK);

	/* Find relevant context for EPG */
	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if (p_dic->resolvers[i].client_id == session_resolver)
		{
			XDEBUG_ASSERT(p_dic->resolvers[i].released_by_client == XFALSE);
			p_context = &p_dic->resolvers[i];
			break; /* Found context of EPG that is committing the resolution */
		}
	}

	if (p_context == XNULL)
	{
		XDEBUG_ASSERT_ZERO("Could not find context for EPG");
		XERR_RAISE(stat, X_ERROR);
	}


	/* Make sure resolution size does not exceed our expectations */
	XDEBUG_ASSERT (p_resolution->num_items <= MAX_DISK_IMM_QUERY_SIZE);
	for (canceled_job_index = 0; canceled_job_index < p_resolution->num_items ; ++canceled_job_index)
	{
		p_resolution_info = &(resolutions_set.jobs_resolutions[resolutions_set.num_items]);

		releasing_job = p_resolution->jobs_info_arr[canceled_job_index].job;
		XDEBUG_LOW_REPORT_1(0u, "Releasing job 0x%x", releasing_job);

		stat = JOBS_GetJobByHandle (releasing_job, &p_job);
		if (stat != X_OK)
		{
			/* Assumes job has already been deleted, so resolution is ignored */
			XDEBUG_WARNING_1(0u, "Job 0x%x no longer exists", releasing_job);
			continue; /* Continue to next job in resolution */
		}

		/* Remove jobs that failed to assign from their array in the DIC */
		for (i = 0; i < p_dic->num_conflict_triggers; ++i)
		{
			if ( (p_dic->conflict_triggers[i].job == releasing_job) &&
				 (p_dic->conflict_triggers[i].notified_client_id == session_resolver) )
			{
				/* Found job in array of releasing jobs, and it is released
				by the same EPG that got the conflict notification, so we
				don't want to consider it as an active recording anymore
				when checking if conflict exists - remove it from array */
				p_dic->conflict_triggers[i].job = p_dic->conflict_triggers[p_dic->num_conflict_triggers - 1].job;
				p_dic->conflict_triggers[i].notified_client_id = p_dic->conflict_triggers[p_dic->num_conflict_triggers - 1].notified_client_id;
				p_dic->num_conflict_triggers--;
				break;
			}
		}

		/* Check if releasing job state is consistent with it's state when conflict occurred */
		for_delete = XFALSE;
		for (i = 0; i < p_context->num_jobs_to_delete; ++i)
		{
			if (releasing_job == p_context->job_to_delete_arr[i])
			{
				for_delete = XTRUE;

				stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
					releasing_job,
					E_RCM_JOB_FAIL_REASON_DISK_DELETE,
					XNULL,
					0,
					E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
					p_resolution_info,
					&valid_release);
				XERR_OK_AB(stat);
						break; /* Found canceled job */
			} /* if */
		} /* for */
		if (XFALSE == for_delete)
		{
			/* Recording might not have OC disk (e.g. when denied in initial assignment
			because disk is over the threshold or received tuner in PTT but not disk in SGT.
			Recording is stopped either way and releases unneeded resources. */

			/* Job is still active */
			stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction (
				releasing_job,
				E_RCM_JOB_FAIL_REASON_DISK_STOP,
				XNULL,
				0,
				E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
				p_resolution_info,
				&valid_release);
			XERR_OK_AB(stat);
		} /* else */


		if (valid_release == XTRUE)
		{
			/* Add job to release offer used in resource query */
			canceled_jobs_arr[release_offer.releasing_jobs.size] = releasing_job;
			for_delete_arr[release_offer.releasing_jobs.size] = for_delete;
			release_offer.releasing_jobs.size++;

			/* Added a job resolution to the resolutions buffer. Increase its size. */
			resolutions_set.num_items++;
		}
		else
		{
			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
				"Ignoring resolution - inconsistency in job's 0x%x state", releasing_job);
		}

	} /* for loop over jobs in resolution */

	stat = IsConflictExist(p_dic, &release_offer, XTRUE, &is_conflicted);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_3(0u, "release_offer size %d is_conflicted %d only_if_resolved %d",
		release_offer.releasing_jobs.size, is_conflicted, only_if_resolved);

	/* Commit the resolution */
	if ( ( (only_if_resolved == XTRUE) && (is_conflicted == XFALSE) ) ||
		 (  only_if_resolved == XFALSE  ) )
	{
		for (i = 0; i < resolutions_set.num_items; ++i)
		{
			stat = CommitResolution (p_dic, &(resolutions_set.jobs_resolutions[i]));
			XERR_OK_AB(stat);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "Conflict is not resolved. Ignoring resolution for %d jobs", resolutions_set.num_items);
	}

	/* Set return value */
	*p_is_resolved = CAST2BOOL(is_conflicted == XFALSE);

	XDEBUG_LOW_REPORT_1(0u, "conflict %s resolved", (*p_is_resolved == XTRUE) ? "is" : "is not");

	/* Finalize resolutions (if any exist) */
	stat = RM_CompleteResolution();
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*\
  \Description: Check whether a Disk Immediate Conflict actually exists.
				If there are no active recordings then it is not considered
				as a conflict, regardless of the disk state.
  \Parameters:
      \- p_conflict : The conflict to check.
      \- p_release_offer: list of jobs considered as canceled
      \- is_valid : XTRUE if there is a conflict, XFALSE otherwise
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsConflictExist (
                         _in_       DISK_IMM_CONFLICT    *p_conf,
                         _in_       QUERY_RELEASE_OFFER  *p_release_offer,
                         _in_       XBOOL                only_if_active_rec,
                         _out_      XBOOL                *is_exist)
{
    XDEBUG_DEFINE_FUNC(IsConflictExist)

	XSTATUS stat = X_OK;
	RM_RESOURCE_QUERY resource_query;
	OBC					obc = XNULL;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	XRCM_JOB_HANDLE		handle = XRCM_JOB_HANDLE_ILLEGAL;
    int                 num_returned;
    XBOOL               conf_is_relevant = XTRUE;
	XBOOL				itr_dirty = XFALSE;
	E_DISK_IMM_RESOLUTION_STRATEGY	resolution_strategy;
	PLG_CONFIG_FUNCS				*p_cfg_funcs = XNULL;
	RCM_JOB							*p_job;
	RCM_JOB_TYPE					job_type;
	int	i;
	RCM_RESOURCE_IDENTIFIER	res_id;
	RCM_RESOURCE_INSTANCE_ID quotaInstanceIds[MAX_CONCURRENT_DISKS];
	int			numInstances;

	/* Init return value */
    *is_exist = XFALSE;

	/* Get project-specific disk resolution strategy */
	stat = PLG_CFG_FUNCS_Get(&p_cfg_funcs);
	XERR_OK_AB(stat);

	stat = p_cfg_funcs->get_disk_immediate_resolution_strategy(&resolution_strategy);
	XERR_OK_AB(stat);

	/* If the first job to stop is RB then strategy is
	E_DISK_IMM_RESOLUTION_STRATEGY_ABOVE_LIMIT since there is no meaning in considering
	completion of RB */

	if (p_conf->num_jobs_to_stop > 0) { 
		if ( IsJobExist(p_conf->job_to_stop_arr[0], &p_job) )
		{
			stat = JOB_GetType(p_job, &job_type);
			XERR_OK_AB(stat);

			if ( job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER )
			{
				resolution_strategy = E_DISK_IMM_RESOLUTION_STRATEGY_ABOVE_LIMIT;
			}
		}
	}

	switch (resolution_strategy)
	{
	case E_DISK_IMM_RESOLUTION_STRATEGY_CONSIDER_COMPLETENESS:
		/* 27/3/07 epeer - new feature for MOR assumes single EPG.
		If feature required for DualSky+ then we need to get the client ID of the
		EPG that is checking whether conflict is resolved. */

		resource_query.job_to_check = XRCM_JOB_HANDLE_ILLEGAL;

		if ((p_conf->resolvers[0].num_jobs_to_stop > 0 ) && (IsJobExist(p_conf->resolvers[0].job_to_stop_arr[0], &p_job)) )
		{
			/* EPG was notified with the conflict handle. Conflict validity is checked
			against the job RCM offered to stop (the "initiating" job) */
			resource_query.job_to_check = p_conf->resolvers[0].job_to_stop_arr[0];
		}
		else if ((p_conf->num_jobs_to_stop > 0 ) && (IsJobExist(p_conf->job_to_stop_arr[0], &p_job)) )
		{
			/* EPG wasn't notified yet of a conflict, e.g. automatic resolution is performed.
			The conflict validit check is performed against the job that initiated the conflict */
			resource_query.job_to_check = p_conf->job_to_stop_arr[0];
		}
		/* Check conflict validity if we found some job to check conflict validity against.
		If no such job exists then conflict algorithm didn't ever run, e.g. if the conflict
		is in the middle of construction. In that case indicate that a conflict exists so
		that conflict algorithms will be fully executed */
		if (XRCM_JOB_HANDLE_ILLEGAL != resource_query.job_to_check)
		{
			resource_query.query_type = E_RM_RESOURCE_QUERY_TYPE_WILL_RECORDING_COMPLETE;
			resource_query.quota_id = p_conf->conf_info.quota_id;
			/* resource_query.job_to_check was already set */
			resource_query.query_info.p_offer = p_release_offer;

			if (p_conf->conf_info.instance_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
				resource_query.result.is_conflicted = XTRUE;
				/* Query only disk-instances which belong to the specific quota-id */
				stat = DF_GetActiveInstancesForQuota(p_conf->conf_info.quota_id, quotaInstanceIds, &numInstances);
				XERR_AB((stat == X_OK) && (numInstances > 0) && (numInstances <= MAX_CONCURRENT_DISKS));

				for (i = 0; i < numInstances; ++i)
				{
					/* Check for conflict situation */
					stat = RM_GetResourceInstanceInfo(F_RCM_RESOURCE_TYPE_DISK,
						quotaInstanceIds[i], p_conf->conf_info.host_id, &resource_query);
					XERR_OK_AB(stat);

					if (!(resource_query.result.is_conflicted)) {
						/* if at least one disk instance returned that no conflict exists - it's enough */
						break;
					}
				}
			}
			else {
				stat = RM_GetResourceInstanceInfo(F_RCM_RESOURCE_TYPE_DISK,
					p_conf->conf_info.instance_id, p_conf->conf_info.host_id, &resource_query);
				XERR_OK_AB(stat);
			}
		}
		else
		{
			resource_query.result.is_conflicted = XTRUE;
		}

		break;

	case E_DISK_IMM_RESOLUTION_STRATEGY_ABOVE_LIMIT:
		/* Set up resource query */
		resource_query.query_info.p_offer = p_release_offer;
		resource_query.quota_id = p_conf->conf_info.quota_id;
		resource_query.query_type =
			E_RM_RESOURCE_QUERY_TYPE_IS_CONFLICT_RESOLVED_BY_JOB_RELEASE;

		/* Check if there is enough disk space */
		if (p_conf->conf_info.instance_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
			resource_query.result.is_conflicted = XTRUE;
			/* Query only disk-instances which belong to the specific quota-id */
			stat = DF_GetActiveInstancesForQuota(p_conf->conf_info.quota_id, quotaInstanceIds, &numInstances);
			XERR_AB((stat == X_OK) && (numInstances > 0));

			for (i = 0; i < numInstances; ++i)
			{
				/* Check for conflict situation */
				stat = RM_GetResourceInstanceInfo(F_RCM_RESOURCE_TYPE_DISK,
					quotaInstanceIds[i],
					p_conf->conf_info.host_id,
					&resource_query);
				XERR_OK_AB(stat);

				if (!(resource_query.result.is_conflicted)) {
					/* if at least one disk instance returned that no conflict exists - it's enough */
					break;
				}
			}
		}
		else {
			stat = RM_GetResourceInstanceInfo(F_RCM_RESOURCE_TYPE_DISK,
				p_conf->conf_info.instance_id,
				p_conf->conf_info.host_id,
				&resource_query);
			XERR_OK_AB(stat);
		}
		break;

	default:
		XDEBUG_ASSERT_ZERO("Illegal strategy");
		XERR_RAISE(stat, X_ERROR);

	} /* switch */

    /* if required, check if there are active recordings */
    if ( only_if_active_rec ) {

		conf_is_relevant = XFALSE;

		/* Get references */
		stat = RCM_CONTEXT_GetCurrentOBC(&obc);
		XERR_OK_AB(stat);

		stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ACTIVE_RECORDINGS_ID,
			&p_view_ref);
		XERR_OK_AB(stat);

		/* The view is shared therefore doesn't need to be enabled. */
		if (p_conf->conf_info.instance_id == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) {
			/* open iterator which filters only jobs on relevant quota */
			stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view,
												(void*)(&p_conf->conf_info.quota_id),
												 DISK_FilterByQuota, &itr);
		}
		else {
			/* open iterator which filters only jobs on relevant instance-id */
			res_id.host_id = p_conf->conf_info.host_id;
			res_id.instance_id = p_conf->conf_info.instance_id;
			res_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;
			stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view,
				(void*)(&res_id),
				DISK_FilterActiveRecordingsByInstanceId, &itr);
		}
		XERR_OK_AB(stat);

        stat = OBC_Iterator_GetNext(itr, 1, &handle, &num_returned, &itr_dirty);
		XERR_OK_AB(stat);

		/* A conflict is considered as relevant if are some active recordings
		or if EPG was notified of a conflict because of a failed assignment
		and still hasn't resolved the conflict or if it was created because of
		a failed assignment */
        if ( ( num_returned > 0 ) ||
			 (p_conf->num_conflict_triggers > 0) ||
			 (p_conf->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT) )
		{
            conf_is_relevant = XTRUE;
        }
	} /* if only_active_rec */

    /* return conflict state only if there are active recordings */
    *is_exist = CAST2BOOL( resource_query.result.is_conflicted && conf_is_relevant );

    XDEBUG_LOW_REPORT_3(0u, "is_disk_conflicted %d is_relevant %d  is_exist %d",
        resource_query.result.is_conflicted, conf_is_relevant, *is_exist);

	XDEBUG_EXIT_POINT;
    if (itr != XNULL)
	{
        OBC_View_ReleaseIterator(itr);
	}
    if (p_view_ref != XNULL)
	{
        stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SendInstructionStopActiveRec (
		_in_		DISK_IMM_CONFLICT			*p_conf,
		_in_		XRCM_JOB_HANDLE				job_to_stop)
/*!<
  \Description: Conflict was resolved automatically. Prepares an instruction
				to stop an active recording and commits resolution.
  \Parameters:
	  \- p_conf : The conflict context.
      \- job_to_stop : Active recording that si stopped.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SendInstructionStopActiveRec)
	XSTATUS stat = X_OK;

	/* Job matching given handle */
	RCM_JOB *p_job;
	/* Job's type */
	RCM_JOB_TYPE job_type;
	/* The cancellation info sent to RM to commit resolution */
	RM_COMMIT_RESOLUTION_JOB_INFO	info = {0};

	/* Indicates whether the instruction is valid. */
	XBOOL					is_valid = XFALSE;
    XBOOL                   is_job_active = XTRUE;

	/* Check if context is job assignment, then there is no actual recording
	to stop and there is no point in sending a message */
    if ( p_conf->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT
          && job_to_stop == p_conf->conf_info.specific.assigning_job) {
        is_job_active = XFALSE;
    }

    if ( is_job_active )
	{
		stat = JOBS_GetJobByHandle(job_to_stop, &p_job);
		XERR_AB (stat == X_OK);

		stat = JOB_GetType(p_job, &job_type);
		XERR_AB (stat == X_OK);

        XDEBUG_HIGH_REPORT_2(0u, "Job handle = 0x%x\t job type = %d", job_to_stop, job_type);

		/* Build instruction according to job type */
		switch(job_type)
		{
			case E_RCM_JOB_TYPE_RECORDING:
			/* Build an instruction to stop an active recording. Conflict trigger is
			the considered job that is stopped */
			stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction (
				job_to_stop,
				E_RCM_JOB_FAIL_REASON_DISK_STOP,
				XNULL,
				0,
				E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
				&info,
				&is_valid);
			XERR_OK_AB(stat);

			XDEBUG_ASSERT(is_valid == XTRUE);

				break;

			case E_RCM_JOB_TYPE_REVIEW_BUFFER:

			stat = RESOLVE_INSTRUCT_BuildStopRBInstruction (
				job_to_stop,
				E_RCM_JOB_FAIL_REASON_DISK_STOP,
				&info);
			XERR_AB(stat == X_OK);

				break;

			default:
				XDEBUG_ERROR_1(0u, "Unexpected job type %d", job_type);
				XDEBUG_ASSERT_ZERO("Unexpected job type");
				break;
		}/*switch*/

		/* Commit resolution */
		stat = CommitResolution(p_conf, &info);
		XERR_AB (stat == X_OK);

	} /* if ---> creation_cause != E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT */

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SendInstructionDeleteFromDiskByReason(
		_in_		DISK_IMM_CONFLICT			*p_conf,
																		_in_ XRCM_JOB_HANDLE			job_to_del,
																		_in_ RCM_JOB_FAIL_REASON 	reason)
{
	XDEBUG_DEFINE_FUNC(SendInstructionDeleteFromDiskByReason)

	XSTATUS stat = X_OK;

	/* Job matching given handle */
	RCM_JOB *p_job;
	/* Job's type */
	RCM_JOB_TYPE job_type;
	/* The cancellation info sent to RM to commit resolution */
	RM_COMMIT_RESOLUTION_JOB_INFO	info = {0};

	/* Indicates whether the instruction is valid. */
	XBOOL					is_valid = XFALSE;

    XDEBUG_HIGH_REPORT_1(0u, "job handle 0x%x", job_to_del);

	stat = JOBS_GetJobByHandle(job_to_del, &p_job);
	XERR_AB (stat == X_OK);

	stat = JOB_GetType(p_job, &job_type);
	XERR_AB (stat == X_OK);
	XDEBUG_HIGH_REPORT_1(0u, "job type = %d", job_type);

	/* Job to delete should never be a RB job */
	if (job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	/* Build instruction */
	stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
		job_to_del,
																			reason,
		XNULL,
		0,
		E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
		&info,
		&is_valid);
	XDEBUG_ASSERT(is_valid == XTRUE);
	XERR_AB(stat == X_OK);

	/* Commit resolution */
	stat = CommitResolution(p_conf, &info);
	XERR_AB (stat == X_OK);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SendInstructionDeleteFromDisk (
		_in_		DISK_IMM_CONFLICT			*p_conf,
        _in_        XRCM_JOB_HANDLE             job_to_del)
/*!<
  \Description: Conflict was resolved automatically. Prepares an instruction
				to delete a stored recording from disk and commits resolution.
  \Parameters:
	 \- p_conf : The conflict context.
     \- job_to_del : Job to delete
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SendInstructionDeleteFromDisk)
	XSTATUS stat = X_OK;

	stat = SendInstructionDeleteFromDiskByReason (p_conf,
																job_to_del,
																E_RCM_JOB_FAIL_REASON_DISK_DELETE);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

#ifdef XTVSER_FEATURE_CSER_ENABLE

PRVFUNC XSTATUS SendInstructionDeleteForCSER(_in_		DISK_IMM_CONFLICT			*p_conf,
																		_in_ XRCM_JOB_HANDLE			job_to_del,
																		_in_ RCM_JOB_FAIL_REASON 	reason)
{
	XDEBUG_DEFINE_FUNC(SendInstructionDeleteForCSER)

	XSTATUS stat = X_OK;

	/* Job matching given handle */
	RCM_JOB *p_job;
	/* Job's type */
	RCM_JOB_TYPE job_type;
	/* The cancellation info sent to RM to commit resolution */
	RM_COMMIT_RESOLUTION_JOB_INFO	info = {0};

	/* Indicates whether the instruction is valid. */
	XBOOL					is_valid = XFALSE;

    printf("SendInstructionDeleteForCSER: job handle 0x%x\n", job_to_del);

	stat = JOBS_GetJobByHandle(job_to_del, &p_job);
	XERR_AB (stat == X_OK);

	stat = JOB_GetType(p_job, &job_type);
	XERR_AB (stat == X_OK);
	XDEBUG_HIGH_REPORT_1(0u, "job type = %d", job_type);

	/* Job to delete should never be a RB job */
	if (job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	/* Build instruction */
	stat = RESOLVE_INSTRUCT_BuildDiskDeleteInstruction(
		job_to_del,
		reason,
		XNULL,
		0,
		E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
		&info,
		&is_valid);
	XDEBUG_ASSERT(is_valid == XTRUE);
	XERR_AB(stat == X_OK);

	/* Commit resolution */
	stat = CommitResolution(p_conf, &info);
	XERR_AB (stat == X_OK);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS StopAllActiveRecordings(
		_in_		DISK_IMM_CONFLICT			*p_conflict)
/*!<
  \Description: Builds instructions to stop all active recordings and commits
				it. Called when disk threshold is passed.
  \Parameters:
      \- p_conflict : The disk conflict object which stops all active
					  recordings.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StopAllActiveRecordings)

	XSTATUS				stat = X_OK;
	OBC					obc = XNULL;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	XRCM_JOB_HANDLE		handle = XRCM_JOB_HANDLE_ILLEGAL;
	int					num_returned = 1;
	XBOOL				itr_dirty = XFALSE;
	RCM_RESOURCE_IDENTIFIER	res_id;

	/* get references */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

    stat = VIEWS_MANAGER_GetViewReference(
		E_RCM_VIEW_ACTIVE_RECORDINGS_ID, &p_view_ref);
	XERR_OK_AB(stat);
	/* the view is shared therefore doesn't need to be enabled */

    /* open iterator which filters only jobs on relevant disk instance id */
	res_id.host_id = p_conflict->conf_info.host_id;
	res_id.instance_id = p_conflict->conf_info.instance_id;
	res_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;
    stat = OBC_View_GetFilteredIterator(obc, p_view_ref->view,
                                        (void*)&res_id,
                                         DISK_FilterActiveRecordingsByInstanceId, &itr);
	XERR_OK_AB(stat);

	/* first entrance is because num_returned init to 1 */
	while (num_returned > 0)
	{
        stat = OBC_Iterator_GetNext(itr, 1, &handle, &num_returned,&itr_dirty);
		XERR_AB(stat == X_OK);
		XDEBUG_ASSERT(itr_dirty == XFALSE);

		if (num_returned > 0)
		{
			XDEBUG_ASSERT(num_returned == 1);
			stat = SendInstructionStopActiveRec(p_conflict, handle);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_1(0u, "Stopped recording 0x%x", handle);
		}
	}

	/* Reset array of failed assignment triggers */
	p_conflict->num_conflict_triggers = 0;

	XDEBUG_EXIT_POINT;

    if (itr != XNULL)
	{
        OBC_View_ReleaseIterator(itr);
	}
    if (p_view_ref != XNULL)
	{
        stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );

	return stat;
}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SendInstructionDeleteFromDiskToContinueTranscoding(
		_in_		DISK_IMM_CONFLICT			*p_conf,
        _in_        XRCM_JOB_HANDLE            *pjobs_to_delete,
        _in_        XUSHORT                     num_of_jobs)
/*!<
  \Description: Conflict was resolved automatically. Prepares an instruction
				to delete a stored recording from disk and commits resolution.
  \Parameters:
	 \- p_conf : The conflict context.
     \- pjobs_to_delete : Job to delete
      \- num_of_jobs : num of jobs
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SendInstructionDeleteFromDisk)
	XSTATUS stat = X_OK;

	/* Job matching given handle */
	RCM_JOB *p_job;
	/* Job's type */
	RCM_JOB_TYPE job_type;
	/* The cancellation info sent to RM to commit resolution */
	RM_COMMIT_RESOLUTION_JOB_INFO	info = {0};

	/* Indicates whether the instruction is valid. */
	XBOOL					is_valid = XFALSE;
    XUSHORT                 i;

    for (i = 0; i < num_of_jobs; ++i)
    {

    	stat = JOBS_GetJobByHandle(pjobs_to_delete[i], &p_job);
    	XERR_AB (stat == X_OK);

    	stat = JOB_GetType(p_job, &job_type);
    	XERR_AB (stat == X_OK);
    	XDEBUG_HIGH_REPORT_1(0u, "job type = %d", job_type);

    	/* Job to delete should never be a RB job */
    	if (job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
    	{
    		XERR_RAISE(stat, X_ERROR);
    	}

		/* Build instruction */
    	stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(
    		pjobs_to_delete[i],
    		E_RCM_JOB_FAIL_REASON_DISK_DELETE,
    		XNULL,
    		0,
    		E_RCM_CONFLICT_TYPE_DISK_IMMEDIATE,
    		&info,
    		&is_valid);
    	XDEBUG_ASSERT(is_valid == XTRUE);
    	XERR_AB(stat == X_OK);

    	/* Commit resolution */
    	stat = CommitResolution(p_conf, &info);
    	XERR_AB (stat == X_OK);
    }

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}
#endif



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS NotifyConflict(
	_in_	DISK_IMM_CONFLICT				*p_conf,
	_in_ 	XNOTIFY_TYPE 					notify_status_type,
	_in_	E_XRCM_DISK_CONF_MODE			notification)
/*!<
  \Description: Determines whether notification should be sent to both EPGs
				or to a single EPG and sends notification.
  \Parameters:
      \- p_conf : The disk immediate conflict
      \- notification : See xtv1_037.h
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC (NotifyConflict)

	XSTATUS		stat = X_OK;

	/* Information needed to determine FG XCLIENT id */
	#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	XLOCATOR	*client_locators=NULL;
	#else
	static XLOCATOR	client_locators[XPVR_MAX_XCLIENT_DESTINATIONS];
	#endif

	int				num_destinations = 0;

	/* EPG XCLIENT ids */
	XCLIENT_ID epg_ids[MAX_CLIENT_INSTANCES];
	int num_resolvers = 0;

	/* loop variables */
	int i = 0;
	int j = 0;
	#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if(client_locators == NULL)
	{
		client_locators= (XLOCATOR *)xcalloc(sizeof(XLOCATOR) , XPVR_MAX_XCLIENT_DESTINATIONS);
	}
	#endif
	/* Register the conflict in the CM. This function gives the conflict its
	external handle that will be sent to the EPG. */
    stat = CONFLICT_RegisterInCM((CONFLICT*)p_conf);
    XERR_OK_AB(stat);

	stat = GetResolversToNotify(p_conf, epg_ids, &num_resolvers);
	XERR_OK_AB(stat);
	for (i = 0; i < num_resolvers; ++i)
	{
		XDEBUG_ASSERT(epg_ids[i] != XCLIENT_ILLEGAL_ID);

		stat = XPVR_GetClientDestinations(epg_ids[i], &num_destinations,
				client_locators);
		XERR_OK_AB(stat);

		for (j = 0; j < num_destinations; ++j)
		{
			XDEBUG_LOW_REPORT_2(0u, "Notifying EPG [%d] with notification %d ...",
									epg_ids[i], notify_status_type);
			if (notify_status_type == E_XRCM_NOTIFY_CONFLICT_OPENED)
			{
				stat = NotifyEPGOpen(p_conf, epg_ids[i], &(client_locators[j]),
							notification, p_conf->override_resolution);
				XERR_OK_AB(stat);
			}
			else if (notify_status_type == E_XRCM_NOTIFY_CONFLICT_RESOLVED)
			{
				stat = NotifyEPGResolved(p_conf, epg_ids[i], &(client_locators[j]));
				XERR_OK_AB(stat);
			}
		} /* "For" loop over destination clients */
	} /* "For" loop over conflict clients */


#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if(client_locators != NULL)
	{
	    xfree(client_locators);
	    client_locators = NULL;
	}
#endif
	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*
  \Description: Returns true if disk threshold was passed, false otherwise.
*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckThresholdPassed (
	_in_	DISK_IMM_CONFLICT				*p_conf,
	_out_	XBOOL							*p_is_threshold_passed)
{
	XDEBUG_DEFINE_FUNC(CheckThresholdPassed)
	XSTATUS stat = X_OK;
	RM_RESOURCE_QUERY	resource_query; /* Used to query disk state */

	/* disk instance-id within the conflict must be legal when calling this function */
	XDEBUG_ASSERT(p_conf->conf_info.instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL);

	XDEBUG_HIGH_REPORT_2(0u, "resource instance = %d\t host id = %d",
		p_conf->conf_info.instance_id,
		p_conf->conf_info.host_id);

	/* Check if disk passed it's threshold */
	resource_query.query_type = E_RM_RESOURCE_QUERY_TYPE_IS_THRESHOLD_PASSED;
    resource_query.quota_id = p_conf->conf_info.quota_id;

    stat = RM_GetResourceInstanceInfo(F_RCM_RESOURCE_TYPE_DISK,
		p_conf->conf_info.instance_id,
		p_conf->conf_info.host_id,
		&resource_query);
	XERR_AB (stat == X_OK);

	/* Set return value */
	*p_is_threshold_passed = resource_query.result.is_threshold_passed;

	XDEBUG_LOW_REPORT_1(0u, "Threshold was %spassed", (*p_is_threshold_passed) ? "" : "not ");

	XDEBUG_EXIT_POINT;
	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CommitResolution(
		_in_			DISK_IMM_CONFLICT	*p_conf,
		_in_			RM_COMMIT_RESOLUTION_JOB_INFO	*p_resolution)
/*!<
  \Description: Commits a resolution instruction created either externally
				or internally.
				Note that This is the only exit point to the RM
				for committing a resolution object!
  \Parameters:
	  \- p_conf : The conflict for which resolution was created.
      \- p_resolution : The resolution to commit.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CommitResolution)

	XSTATUS stat = X_OK;

    RCM_JOB     *p_job;
    XBOOL       is_playout;
	XBOOL ignore_resolution = XFALSE;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf;

	if ( (p_resolution->instruction.instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0 )
	{
		/* Ignore resolutions to delete stored events that are currently played back */
		stat = JOBS_GetJobByHandle (p_resolution->instruction.job, &p_job);
		XERR_OK_AB(stat);

        stat = JOB_GetPropBool (p_job, E_REC_PROP_IS_PLAYING, PROP_USE_ILLEGAL, &is_playout);
		XERR_OK_AB(stat);

		/* Set ignore flag if job is currently playing */
        ignore_resolution = is_playout;

		if (ignore_resolution == XTRUE)
		{
            XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
				"Ignoring resolution - trying to delete an event that is playing job 0x%x",
				p_resolution->instruction.job);
	}
	}

	if (ignore_resolution == XFALSE)
	{
		/* Commit resolution via RM */
		stat = RM_CommitResolution(p_resolution);
		XERR_AB (stat == X_OK);
	}

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS QueryInit (
		_in_		CONFLICT				*p_conflict,
        _in_        XRCM_QUERY_TYPE         xrcm_query_type,
        _in_		XRCM_QUERY_PARAMETERS*		query_parameters,
        _in_		XRCM_SESSION_HANDLE     session_handle,
        _in_		XRCM_QUERY_HANDLE       query_handle)
{
	XDEBUG_DEFINE_FUNC(QueryInit)

	XSTATUS stat = X_OK;
	int					i = 0;
	/* OBC reference */
	OBC					obc;
	DISK_IMM_CONFLICT	*p_conf = (DISK_IMM_CONFLICT*)p_conflict; /* upcast */
	DIC_QUERY_FILTER_DATA filter_data;
	QUERY_INIT_DATA		qdata;
	XCLIENT_ID			query_client_id = XCLIENT_ILLEGAL_ID;
	OBC_READ_ITERATOR	read_itr = XNULL;

	XDEBUG_ASSERT( (xrcm_query_type == E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER) ||
			 (xrcm_query_type == E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET) ||
			 (xrcm_query_type == E_XRCM_QUERY_TYPE_INITIATING_JOBS) );

	qdata.set.src.itr = XNULL;

	/* Find context of session's resolver */
	stat = SESSION_GetSessionResolver (session_handle, &query_client_id);
	XERR_OK_AB(stat);

	/* Set conflict ptr in filter data */
	filter_data.p_conflict = p_conf;

	/* Get relevant iterator */
	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if ( (p_conf->resolvers[i].is_used_context == XTRUE) &&
			 (p_conf->resolvers[i].client_id == query_client_id) )
		{
			/* Set filter data destination */
			filter_data.epg_dest = p_conf->resolvers[i].client_dest;

			XDEBUG_LOW_REPORT_2(0u, "query_client_id %d epg_dest_id %d",
				query_client_id, filter_data.epg_dest);

			/* get obc reference */
			stat = RCM_CONTEXT_GetCurrentOBC(&obc);
			XERR_OK_AB(stat);

			switch (xrcm_query_type)
			{
			case E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER:

				qdata.set.type      = E_QUERY_SET_TYPE_LIST;

				p_conf->resolvers[i].lowest_priority_deletion_offer.handles_arr = p_conf->resolvers[i].job_to_delete_arr;
				p_conf->resolvers[i].lowest_priority_deletion_offer.size = 1;

				qdata.set.src.p_list = &(p_conf->resolvers[i].lowest_priority_deletion_offer);
				qdata.data_size		= sizeof(DIC_QUERY_FILTER_DATA);
				qdata.filterFunc	= AssociateWithClient;
				qdata.p_data		= &filter_data;

				break;
			case E_XRCM_QUERY_TYPE_INITIATING_JOBS:
				/* open iterator over LP job to stop view */
				stat = OBC_View_GetIterator(obc, p_conf->resolvers[i].p_job_to_stop_view_ref->view, &read_itr);
				XERR_OK_AB(stat);

				p_conf->resolvers[i].sufficient_job_to_stop.handles_arr = \
								p_conf->resolvers[i].sufficient_job_to_stop_arr;

				stat = GetSufficientJobSetToStop(read_itr, &(p_conf->resolvers[i].sufficient_job_to_stop));
				XERR_OK_AB(stat);

				qdata.set.type      = E_QUERY_SET_TYPE_LIST;
				qdata.set.src.p_list = &(p_conf->resolvers[i].sufficient_job_to_stop);
				qdata.data_size		= sizeof(DIC_QUERY_FILTER_DATA);
				qdata.filterFunc	= AssociateWithClient;
				qdata.p_data		= &filter_data;

				/* Release iterator - query is based on the sufficient set array */
				stat = OBC_View_ReleaseIterator (read_itr);
				XERR_OK_AB(stat);
				read_itr = XNULL;

				break;
			case E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET:
				/* open iterator over LP job to delete view */
				stat = OBC_View_GetIterator(obc, p_conf->resolvers[i].p_job_to_delete_view_ref->view, &read_itr);
				XERR_OK_AB(stat);

				/* This query type is NOT supported correctly for DualSky+. In order to support correctly
				for DualSky+ we need to check that the job_to_stop isn't a FG on the other EPG. */
				p_conf->resolvers[i].sufficient_set_to_delete.handles_arr =
					p_conf->resolvers[i].sufficient_set_to_delete_arr;

				stat = GetSufficientSetToDelete(p_conf->conf_info.instance_id, p_conf->resolvers[i].job_to_stop_arr[0],
					read_itr, &p_conf->resolvers[i].sufficient_set_to_delete);
				XERR_OK_AB(stat);
				qdata.set.type      = E_QUERY_SET_TYPE_LIST;
				qdata.set.src.p_list = &(p_conf->resolvers[i].sufficient_set_to_delete);
				qdata.data_size		= sizeof(DIC_QUERY_FILTER_DATA);
				qdata.filterFunc	= AssociateWithClient;
				qdata.p_data		= &filter_data;

				/* Release iterator - query is based on the sufficient set array */
				stat = OBC_View_ReleaseIterator (read_itr);
				XERR_OK_AB(stat);
				read_itr = XNULL;

				break;
			default:
				XDEBUG_ASSERT_ZERO("illegal query type");
				XERR_RAISE(stat, X_ERROR);

			} /* switch on query type */
		}
	}

	/* set the other fields of qdata */

	/* Set new data */
	stat = QUERY_SetData(query_handle, &qdata);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;

	if( (X_OK != stat) && (XNULL != qdata.set.src.itr) )
	{
        OBC_View_ReleaseIterator(qdata.set.src.itr);
	}
	if( (X_OK != stat) && (XNULL != read_itr) )
	{
        OBC_View_ReleaseIterator(read_itr);
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS QueryTerm (
		_in_		CONFLICT				*p_conflict,
        _in_		XRCM_QUERY_HANDLE       query_handle)
/*!<
  \Description:
			See conflict.h
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(QueryTerm)

	XSTATUS stat = X_OK;
	QUERY_INIT_DATA query_data;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conflict;

	/* Close query iterator */
	stat = QUERY_GetData(query_handle, &query_data);
	XERR_AB(stat == X_OK);

    if ( query_data.set.type == E_QUERY_SET_TYPE_ITR ) {
        stat = OBC_View_ReleaseIterator(query_data.set.src.itr);
	XERR_AB(stat == X_OK);
    }

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*
  \Description: Resolves user quota conflict according to disk mode and
                returns the resolution result.
  \Parameters:
      \- p_conflict : The conflict called to resolve itself
	  \- p_fail_info : Failure Information. Relevant for assign context.
*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS UserQuotaResolution (
                    _in_        DISK_IMM_CONFLICT           *p_conf,
                    _out_       RCM_JOB_FAIL_REASON_INFO    *p_fail_info)
{
    XDEBUG_DEFINE_FUNC(UserQuotaResolution)

	XSTATUS stat = X_OK;

	/* Resolution result */
	DIC_RESOLUTION_RESULT result = E_DIC_RESOLUTION_RESULT_UNDEF;

	/* Flag used to check if disk is still in a conflict state */
	XBOOL disk_conflict_exists = XTRUE;

	/* Flag used to check for the need for multiple resolution iterations */
	XBOOL continue_resolving = XTRUE;

	/* Job handles of lowest priority recordings */
	XRCM_JOB_HANDLE job_in_resolution = XRCM_JOB_HANDLE_ILLEGAL;

	/* Auxiliary variables */
	RCM_JOB					*p_job;
	RCM_JOB_TYPE			job_type;
    QUOTA_FILTER_DATA       filter_data;
	XRCM_JOB_SET			lp_jobs_set;
	/* Jobs that were stopped/deleted in conflict resolution */
	QUERY_RELEASE_OFFER     release_offer;
	QUERY_RELEASE_OFFER     *p_release_offer;
	/*For CQ998107 resolve conflicts of atmost MAX_DISK_IMM_QUERY_SIZE jobs.Remaining will be resolved
	  in the next arising conflict */
	XUSHORT					jobCount = 0;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf;
	p_rcm_un_used_var = (char*)p_fail_info;

	/* Get disk mode */
	stat = XSETUP_GetDeletionMode(&p_conf->disk_mode);
	XERR_AB (stat == X_OK);

	if (p_conf->simulation.simulation_id != DIC_SIMULATION_ID_ILLEGAL) {
		XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
			"Simulation of DIC resolution, simulation id = %d",
			p_conf->simulation.simulation_id);
		/* In simulation - resolution is run in auto-mode, in order to be synchronous */
		p_conf->disk_mode = E_XDEL_MODE_AUTO;
	}

	XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG ,
		"disk mode = %d creation cause %d",
		p_conf->disk_mode, p_conf->conf_info.creation_cause);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    /*if the transcoding job assignment fails then resolve the conflict if it is
    in auto mode*/
	if (p_conf->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT)
	{
		stat = JOBS_GetJobByHandle(p_conf->conf_info.specific.assigning_job,&p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		if (job_type == E_RCM_JOB_TYPE_TRANSCODE)
		{
			if(p_conf->disk_mode == E_XDEL_MODE_AUTO)
			{
				stat = ResolveConflictToTranscode(p_conf,p_fail_info);
				XERR_OK_AB(stat);
				return stat;
			}
			else
			{
				/*if it is warning/manual mode then no need to resolve the conflcit*/
				return stat;
			}
		}
	}
#endif
    /* Common code for disk modes - Getting the lowest priority recordings
    relevent for current quota and set as static in conflict private data. */

    filter_data.quota_id = p_conf->conf_info.quota_id;
	filter_data.disk_instance_id = p_conf->conf_info.instance_id;

		/* Resolve in a loop. Stop when disk conflict is resolved or
	resolution is asynchronous */
    while (continue_resolving)
	{
		InitLpJobs(p_conf);

		/* Get lowest priority active recording */
		if (p_conf->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT)
		{
			/* Context is job assignment. Set assigning job as LP active job */
			p_conf->job_to_stop_arr[0] = p_conf->conf_info.specific.assigning_job;
			p_conf->num_jobs_to_stop = 1;
		}
		else
		{
			lp_jobs_set.p_jobs = p_conf->job_to_stop_arr;
			lp_jobs_set.max_jobs = LP_ACTIVE_RECORDINGS_VIEW_SIZE;
            filter_data.job_handle = XRCM_JOB_HANDLE_ILLEGAL;
			stat = GetLowestPriorityRecordings (p_conf,	/* conflict */
				&p_conf->p_job_to_stop_view_ref,		/* view ref address */
                (void*)&filter_data,                    /* view data */
				E_RCM_VIEW_LP_RECORDING_TO_STOP_ID,		/* view id */
				E_RCM_DEFAULT_VIEW_ID,					/* parent view id */
				XFALSE,									/* persist view */
				&lp_jobs_set							/* returned job set */
				);
			XERR_AB(stat == X_OK);
			p_conf->num_jobs_to_stop = lp_jobs_set.actual_num_jobs;
		}

		/* Get lowest priority stored recording */
		lp_jobs_set.p_jobs = &p_conf->job_to_delete;
		lp_jobs_set.max_jobs = 1;
        filter_data.job_handle = p_conf->job_to_stop_arr[0];

		stat = GetLowestPriorityRecordings (p_conf, /* conflict */
			&p_conf->p_job_to_delete_view_ref,		/* view ref address */
            (void*)&filter_data,                    /* view data */
			E_RCM_VIEW_LP_RECORDING_TO_DELETE_ID,	/* view id */
			E_RCM_DEFAULT_VIEW_ID,					/* parent view id */
			XFALSE,									/* persist view */
			&lp_jobs_set							/* returned job set */
			);
		XERR_AB(stat == X_OK);

			/* Tracing is grouped for a more readable log */
        XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG ,
			"job to stop 0x%x job to delete 0x%x",
			p_conf->job_to_stop_arr[0], p_conf->job_to_delete);

		if ( (p_conf->job_to_stop_arr[0] == XRCM_JOB_HANDLE_ILLEGAL) ||
			 (p_conf->job_to_delete == XRCM_JOB_HANDLE_ILLEGAL) )
		{
			/* In case of a disk conflict there are always some stored recordings.
			The situation where there are no stored recordings might arise in
			QC testing, when a small disk is emulated. RCM ignores this conflict,
			and assumes that the recording will be stopped when the disk passes
			its threshold. An active recording might not exist when receiving
			disk monitor notifications when disk is past the limit. This
			notification is also ignored, because there's nothing to do with it. */
			XDEBUG_LOW_REPORT_0(0u, "Warning : Ignoring conflict - Illegal Lowest Priority job handles");
			break; /* Exit resolution loop */
		}

		stat = ResolveAccordingToDiskMode(p_conf, &job_in_resolution, &result);
		XERR_OK_AB(stat);

		/* If resolution was generated automatically, check that there
		is enough disk space - add job to releasing job */
		if (result == E_DIC_RESOLUTION_RESULT_AUTO)
		{
			XDEBUG_ASSERT(job_in_resolution != XRCM_JOB_HANDLE_ILLEGAL);

			/* Allow "chop & save" asynchronous process to complete.
			This cannot be simulated in the RCM */

			stat = JOBS_GetJobByHandle (p_conf->job_to_stop_arr[0], &p_job);
				XERR_OK_AB(stat);

			stat = JOB_GetType (p_job, &job_type);
			XERR_OK_AB(stat);
			if ( (job_in_resolution == p_conf->job_to_stop_arr[0]) &&
					 (job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) )
			{
				continue_resolving = XFALSE;
			}

			/* In simulation: prepare releasing-jobs array for IsConflictExist query */
			if (p_conf->simulation.simulation_id != DIC_SIMULATION_ID_ILLEGAL) {
				p_conf->simulation.canceled_jobs_arr[p_conf->simulation.canceled_jobs_num] = job_in_resolution;
				/* check if the job_in_resolution is stored or active */
				p_conf->simulation.for_delete_arr[p_conf->simulation.canceled_jobs_num] =
					((job_in_resolution == p_conf->job_to_delete) ? XTRUE : XFALSE);
				p_conf->simulation.canceled_jobs_num++;

				release_offer.releasing_jobs.size = p_conf->simulation.canceled_jobs_num;
				release_offer.releasing_jobs.handles_arr = p_conf->simulation.canceled_jobs_arr;
				release_offer.release_type_arr = p_conf->simulation.for_delete_arr;
				p_release_offer = &release_offer;
			}
			else {
				p_release_offer = XNULL;
			}

			/* Check if conflict was resolved by auto resolution */
			stat = IsConflictExist(p_conf, p_release_offer, XFALSE, &disk_conflict_exists);
			XERR_AB(stat == X_OK);

			/*For CQ998107 resolve conflicts of atmost MAX_DISK_IMM_QUERY_SIZE jobs.Remaining will be resolved
			  in the next arising conflict */
			++jobCount;
			if ( jobCount == MAX_DISK_IMM_QUERY_SIZE )
			{
				continue_resolving = XFALSE;
			}
		} /* if (conflict was resolved automatically) */

		if (continue_resolving != XFALSE)
		{
		/* Check if conflict was resolved or began async resolution process */
		continue_resolving = CAST2BOOL(
			  (disk_conflict_exists  == XTRUE) &&
			  (result != E_DIC_RESOLUTION_RESULT_ASYNC) );
		}
	} /* while */

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*---------------------------------------------------------------------------
 /Description: network quota conflict is always resolved synchronously by
               deleting the lowest priority pVOD recordings
*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS NetworkQuotaResolution (
  		_in_		DISK_IMM_CONFLICT				*p_conf,
        _out_       RCM_JOB_FAIL_REASON_INFO        *p_fail_info)
{
    XDEBUG_DEFINE_FUNC(NetworkQuotaResolution)

    XSTATUS             stat = X_OK;
    XSTATUS             enable_stat = X_ERROR;
	OBC					obc = XNULL;
	VIEW_REFERENCE		*p_view_ref = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
    XRCM_JOB_HANDLE     job_handle;
    int                 num_returned;
    XBOOL               is_dirty;
    XBOOL               conflict_exist = XTRUE;
	QUERY_RELEASE_OFFER     release_offer;
	QUERY_RELEASE_OFFER     *p_release_offer;
	QUOTA_FILTER_DATA       filter_data;
	XRCM_JOB_SET			lp_jobs_set;
	RCM_JOB					*p_job;
	XBOOL				is_keep = XFALSE;

	InitLpJobs(p_conf);

	filter_data.quota_id = p_conf->conf_info.quota_id;
	filter_data.disk_instance_id = p_conf->conf_info.instance_id;

	/* Get lowest priority active recording */
	if (p_conf->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT)
	{
		/* Context is job assignment. Set assigning job as LP active job */
		p_conf->job_to_stop_arr[0] = p_conf->conf_info.specific.assigning_job;
		p_conf->num_jobs_to_stop = 1;
	}
	else
	{
		lp_jobs_set.p_jobs = p_conf->job_to_stop_arr;
		lp_jobs_set.max_jobs = LP_ACTIVE_RECORDINGS_VIEW_SIZE;
		filter_data.job_handle = XRCM_JOB_HANDLE_ILLEGAL;
		stat = GetLowestPriorityRecordings (p_conf,	/* conflict */
			&p_conf->p_job_to_stop_view_ref,		/* view ref address */
			(void*)&filter_data,                    /* view data */
			E_RCM_VIEW_LP_RECORDING_TO_STOP_ID,		/* view id */
			E_RCM_DEFAULT_VIEW_ID,					/* parent view id */
			XFALSE,									/* persist view */
			&lp_jobs_set							/* returned job set */
			);
		XERR_AB(stat == X_OK);
		p_conf->num_jobs_to_stop = lp_jobs_set.actual_num_jobs;
	}


	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf;
	p_rcm_un_used_var = (char*)p_fail_info;

    /* prepare a view of all network recordings sorted in ascending priority */
	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

    stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LP_NETWORK_PVOD_ID, &p_view_ref);
	XERR_OK_AB(stat);

    /* keep deleting lowest recording until quota limit not reached any more */
    while ( conflict_exist && is_keep== XFALSE ) {

		/* If the view is empty but the conflict still exists, we refresh the view.
		the view is LEAST_N (N==50), so the refresh makes the next 50 LP PVOD
		events to be included in the view.*/

		filter_data.quota_id = p_conf->conf_info.quota_id;
		filter_data.disk_instance_id = p_conf->conf_info.instance_id;
		filter_data.job_handle = XRCM_JOB_HANDLE_ILLEGAL;
		enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, (void*)&filter_data);
		stat = enable_stat;
		XERR_OK_AB(stat);

		stat = OBC_View_GetSize(obc, p_view_ref->view, &num_returned);

		XERR_OK_AB(stat);

		/* setting error status so if exception happens error status will be reported */
		stat = X_ERROR;
		XERR_AB(num_returned > 0);
		stat = X_OK;

		stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
		XERR_OK_AB(stat);

		do{
			stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
			XERR_OK_AB(stat);

			XDEBUG_ASSERT(!is_dirty);

			if(num_returned == 1)
			{
				if (p_conf->simulation.simulation_id != DIC_SIMULATION_ID_ILLEGAL) {
					/* In simulation: just prepare releasing-jobs array for IsConflictExist query */
					p_conf->simulation.canceled_jobs_arr[p_conf->simulation.canceled_jobs_num] = job_handle;
					/* check if the job_in_resolution is stored or active */
					p_conf->simulation.for_delete_arr[p_conf->simulation.canceled_jobs_num] = XTRUE;
					p_conf->simulation.canceled_jobs_num++;

					release_offer.releasing_jobs.size = p_conf->simulation.canceled_jobs_num;
					release_offer.releasing_jobs.handles_arr = p_conf->simulation.canceled_jobs_arr;
					release_offer.release_type_arr = p_conf->simulation.for_delete_arr;
					p_release_offer = &release_offer;
				}
				else {
					/* In a real run : delete the job */
					stat = JOBS_GetJobByHandle(job_handle, &p_job);
					XERR_OK_AB(stat);
					is_keep = XFALSE;
					stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_KEEP, PROP_USE_ILLEGAL, &is_keep);
					XERR_OK_AB(stat);
					if ( is_keep == XFALSE )
					{
						XDEBUG_LOW_REPORT_1(0u, "delete job 0x%x ", job_handle);

						stat = SendInstructionDeleteFromDisk(p_conf, job_handle);
						XERR_OK_AB(stat);

						p_release_offer = XNULL;
					}
					else
					{
						XDEBUG_LOW_REPORT_1(0u, "can't delete job 0x%x as KEEP is ON", job_handle);
						break;
					}
				}

		        stat = IsConflictExist(p_conf, p_release_offer, XFALSE, &conflict_exist);
		        XERR_OK_AB(stat);
			}
		} while(conflict_exist && num_returned == 1);

		stat = OBC_View_ReleaseIterator(itr);
		XERR_OK_AB(stat);
		itr = XNULL;

		enable_stat = X_ERROR;
		stat = OBC_View_Disable(p_view_ref->view);
		XERR_OK_AB(stat);
	}

	if ( is_keep == XTRUE )
	{
		XDEBUG_LOW_REPORT_1( 0u, "stop active recording 0x%x as all stored events are KEEP", p_conf->job_to_stop_arr[0]);
		stat = SendInstructionStopActiveRec( p_conf, p_conf->job_to_stop_arr[0]);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

    if (itr != XNULL) {
        OBC_View_ReleaseIterator(itr);
	}
    if (enable_stat == X_OK) {
        OBC_View_Disable(p_view_ref->view);
    }
    if (p_view_ref != XNULL) {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TimersSet(
		_in_		DISK_IMM_CONFLICT					*p_conf,
		_in_		DIC_ASYNC_RESOLUTION_CONTEXT_TIMERS	*p_timers)
/*!<
  \Description: Initialize the given asynchronous resolution context timers
  \Parameters:
      \- p_conf : The conflict for which timers are initialized.
	  \- timers	: The timers to set.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TimersSet)

	XSTATUS stat = X_OK;
	XULONG  notify_response_time = 0, close_response_time = 0;

	/* Revoke old timers */
	ALARM_ClearREL(&p_timers->session_timeout);
	ALARM_ClearREL(&p_timers->cleanup_timeout);

	stat = RCM_PROJ_GetConflictResponseTime(&notify_response_time, &close_response_time);
	XERR_OK_AB(stat);

	if(0 != notify_response_time)
	{
		/* Set response timer for notification conflict */
		p_timers->session_timeout.milli = notify_response_time;
		p_timers->session_timeout.repeat = XFALSE;
		p_timers->session_timeout.timer_proc = AlarmRelNotificationResponse;
		p_timers->session_timeout.userdata = (void*)p_conf;
		/* Set timer */
		stat = ALARM_SetREL(&p_timers->session_timeout);
		XERR_OK_AB(stat);
	}

	if(0 != close_response_time)
	{
		/* Set response timer for closing conflict */
		p_timers->cleanup_timeout.milli = close_response_time;
		p_timers->cleanup_timeout.repeat = XFALSE;
		p_timers->cleanup_timeout.timer_proc = AlarmRelCloseResponse;
		p_timers->cleanup_timeout.userdata = (void*)p_conf;
		/* Set timer */
		stat = ALARM_SetREL(&p_timers->cleanup_timeout);
		XERR_OK_AB(stat);
	}
	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AlarmRelNotificationResponse(_in_ ALARM_REL* p_timer)
/*!<
  \Description: The function performed on response timer expiration.
				Sends a self message to RCM, so that handling the expired
				timer will be performed on a different context than the timer's.
  \Parameters:
      \- p_timer : The expired timer.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmRelNotificationResponse)

	XMSG msg;

	msg.XCLASS = XTVSER_MSG_CLASS;
	msg.XTYPE = E_RCM_NOTIFY_INTERNAL_CM_CONFLICT_TIMER;
	msg.MSG_INFO_CONFLICT_PTR = (XULONG)((DISK_IMM_CONFLICT*)p_timer->userdata);
		msg.MSG_INFO_ALARM_TYPE = E_TIMER_TYPE_RESPONSE;

	return RCM_SendMessage(&msg);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS AlarmRelCloseResponse(_in_ ALARM_REL* p_timer)
/*!<
  \Description: The function performed on cleanup timer expiration. Sends a self
				message to RCM, so that handling the expired timer will be
				performed on a different context than the timer's.
  \Parameters:
      \- p_timer : The expired timer.
  \Returns: X_OK or X_ERROR.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AlarmRelCloseResponse)

	XMSG msg;

	msg.XCLASS = XTVSER_MSG_CLASS;
	msg.XTYPE = E_RCM_NOTIFY_INTERNAL_CM_CONFLICT_TIMER;
	msg.MSG_INFO_CONFLICT_PTR = (XULONG)((DISK_IMM_CONFLICT*)p_timer->userdata);
		msg.MSG_INFO_ALARM_TYPE = E_TIMER_TYPE_CLOSE;

	return RCM_SendMessage(&msg);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DISK_IMM_ReceiveMsg(_in_ XMSG *p_msg)
/*!<
  \Description: Receives a message for the Disk Immediate Conflict module.
				Assumes it is called under RCM semaphore.
  \Parameters:
      \- p_msg : The received message
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DISK_IMM_ReceiveMsg)

	XSTATUS stat = X_OK;

	switch(p_msg->XTYPE)
	{
	case E_RCM_NOTIFY_INTERNAL_CM_CONFLICT_TIMER:
		stat = TimerHandleConflictMsg(p_msg);
		XERR_OK_GO(stat);
		break;
	default:
		break;
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TimerHandleConflictMsg(_in_ XMSG *p_msg)
/*!<
  \Description: Handle the message and dispatch to the appropriate functions.
				Assumes it is called under RCM semaphore.
  \Parameters:
      \- p_msg : Received message.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TimerHandleConflictMsg)

	XSTATUS stat = X_ERROR;

	switch(p_msg->MSG_INFO_ALARM_TYPE)
	{
	case E_TIMER_TYPE_RESPONSE :
		XDEBUG_LOW_REPORT_1(0u, "Handling response timer (%d sec)",
			(CONFLICT_NOTIFICATION_RESPONSE_TIME / MILI_PER_SEC));
		stat = TimerHandleResponse(p_msg);
		XERR_OK_GO(stat);
		break;
	case E_TIMER_TYPE_CLOSE :
		XDEBUG_LOW_REPORT_1(0u, "Handling cleanup timer (%d sec)",
			(CONFLICT_CLOSE_RESPONSE_TIME / MILI_PER_SEC));
		stat = TimerHandleCleanup(p_msg);
		XERR_OK_GO(stat);
		break;
	default:
		XDEBUG_ASSERT_ZERO("Illegal alarm type");
		break;
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TimerHandleResponse(_in_ XMSG *p_msg)
/*!<
  \Description: Handle conflict response timer.
				Assumes it is called under RCM semaphore.
  \Parameters:
      \- p_msg : Expired timer message.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TimerHandleResponse)
	XSTATUS stat = X_OK;

	DISK_IMM_CONFLICT *p_conf = (DISK_IMM_CONFLICT*)p_msg->MSG_INFO_CONFLICT_PTR;

	/* The data structure is unprotected, so these values must be
	saved beforehand */
	int num_open_sessions = 0;
	int handles_issued = p_conf->handles_issued;

	int i = 0; /* Loop variable */

	for (i = 0; i < MAX_CONF_SESSIONS; ++i)
	{
		if (p_conf->abstract_conflict.sessions[i] != AL_ILLEGAL_HANDLE)
		{
			num_open_sessions++;
		}
	} /* for */

	if (handles_issued > num_open_sessions)
	{
		for (i = 0; i < (handles_issued - num_open_sessions); ++i)
		{
			/* Release the required number of conflict handles */
			stat = TimerReleaseConflictHandles(p_conf);
			XERR_OK_GO(stat);
		} /* for */
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TimerHandleCleanup(_in_ XMSG *p_msg)
/*!<
  \Description: Handle expired cleanup timer.
				Assumes it is called under RCM semaphore.
  \Parameters:
      \- p_msg : Expired timer message.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TimerHandleCleanup)

	XSTATUS stat = X_OK;

	DISK_IMM_CONFLICT *p_dic = DIC_DOWNCAST(p_msg->MSG_INFO_CONFLICT_PTR);

	int i = 0; /* Loop variable */

	/* Close all open instances of the conflict */
	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if ( (p_dic->resolvers[i].is_used_context == XTRUE) &&
			 (p_dic->resolvers[i].released_by_client == XFALSE) )
		{
			XDEBUG_LOW_REPORT_2(0u, "Releasing handle %d for client %d",
				p_dic->abstract_conflict.external_handle,
				p_dic->resolvers[i].client_id);

			stat = CM_ReleaseConflictHandle (p_dic->resolvers[i].client_id,
				p_dic->abstract_conflict.external_handle);
			XERR_OK_GO(stat);
		}
	} /* for */

	/* Sanity check */
	XDEBUG_ASSERT(p_dic->handles_issued == 0);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TimerReleaseConflictHandles(_in_ DISK_IMM_CONFLICT *p_dic)
/*!<
  \Description: Release conflict handles on behalf of EPGs that haven't
				opened a conflict session yet.
				Assumes it is called under RCM semaphore.
  \Parameters:
      \- p_conf : Conflict for which handles are released
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TimerReleaseConflictHandles)

	XSTATUS stat = X_OK;
	XCLIENT_ID session_resolver = XCLIENT_ILLEGAL_ID;

	int i = 0; /* Loop variable */
	int j = 0; /* Loop variable */

	/* Denote whether conflict handle should be released */
	XBOOL is_session_opened_for_client = XFALSE;

	XDEBUG_ASSERT(p_dic != XNULL);

	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if (p_dic->resolvers[i].is_used_context == XFALSE)
		{
			/* Irrelevant asynchronous resolution session context */
			continue;
		}

		is_session_opened_for_client = XFALSE;

		/* Release conflict handle for each client that has
		not opened a session */
		for (j = 0; j < p_dic->abstract_conflict.sessions_num; ++j)
		{
			stat = SESSION_GetSessionResolver
				(p_dic->abstract_conflict.sessions[j], &session_resolver);
			XERR_OK_AB(stat);

			if (session_resolver == p_dic->resolvers[i].client_id)
			{
				/* resolver has opened a session */
				is_session_opened_for_client = XTRUE;
				break;
			}
		}

		if (is_session_opened_for_client == XFALSE)
		{
			/* Release conflict handle for client (relay call to CM - imitation of
			the actions taken by the coordinator, as-if it were called by the EPG to
			release the conflict handle, but without using RCM semaphore as we
			are under RCM semaphore within asynchronous message context. Prevents
			Live-locks. */
			XDEBUG_LOW_REPORT_2(0u, "Releasing conflict handle %d for client %d",
				p_dic->abstract_conflict.external_handle,
				p_dic->resolvers[i].client_id);
			stat = CM_ReleaseConflictHandle(p_dic->resolvers[i].client_id,
				p_dic->abstract_conflict.external_handle);
			XERR_OK_GO(stat);
		}
	} /* for (conflict clients) */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ResolveAccordingToDiskMode(
  		_in_		DISK_IMM_CONFLICT				*p_dic,
		_out_		XRCM_JOB_HANDLE					*p_job_in_resolution,
		_out_		DIC_RESOLUTION_RESULT			*p_result)
/*!<
  \Description: Resolves disk conflict according to disk mode
  \Parameters:
      \- p_conf : Conflict to reoslve
      \- p_job_in_resolution : Job cancelled in resolution
      \- p_result : Resolution result
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ResolveAccordingToDiskMode)
	XSTATUS stat = X_OK;

	switch (p_dic->disk_mode)
	{
	case E_XDEL_MODE_AUTO:
		XDEBUG_HIGH_REPORT_0(0u, "Resolving in auto");
		stat = ResolveAuto (p_dic, p_dic->job_to_delete, p_dic->job_to_stop_arr[0],
			p_job_in_resolution, p_result);
		XERR_AB(stat == X_OK);

		break;

	case E_XDEL_MODE_WARN:
		XDEBUG_HIGH_REPORT_0(0u, "Resolving in warn");
		stat = ResolveWarn (p_dic, p_dic->job_to_delete, p_dic->job_to_stop_arr[0],
			p_job_in_resolution, p_result);
		XERR_AB(stat == X_OK);

		break;

	case E_XDEL_MODE_MANUAL:
		XDEBUG_HIGH_REPORT_0(0u, "Resolving in manual");
		stat = ResolveManual (p_dic, p_dic->job_to_delete, p_dic->job_to_stop_arr[0],
			p_job_in_resolution, p_result);
		XERR_AB(stat == X_OK);

		break;

	default:
		/* Unknown disk mode */
		XDEBUG_ASSERT_ZERO("Illegal disk mode");
		XERR_RAISE(stat, X_ERROR); /* For non debug versions */

	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS BuildResolutionContext (
  		_in_		DISK_IMM_CONFLICT			*p_dic,
		_in_		XCLIENT_ID					epg_client_id,
		_in_		E_XRCM_DISK_CONF_MODE		notification_type,
		_in_		XULONG						epg_dest_id)
/*!<
  \Description: Build a new resolution context for the conflict, for given
				EPG XCLIENT ID.
  \Parameters:
      \- p_conf : Conflict for which resolution session context is built.
      \- epg_client_id : EPG client id of resolution session context.
	  \- epg_dest_id : Destination of EPG
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(BuildResolutionContext)

	XSTATUS stat = X_OK;
	int i = 0; /* Loop variable */
	/* Denote whether a context was successfully initialised for conflict */
	XBOOL context_initialised = XFALSE;
	DIC_ASYNC_RESOLUTION_CONTEXT *p_context = XNULL; /* Shorthand variable */
	XRCM_JOB_SET lp_jobs_set;
    QUOTA_FILTER_DATA           filter_data;

    filter_data.quota_id = p_dic->conf_info.quota_id;
	filter_data.disk_instance_id = p_dic->conf_info.instance_id;
    filter_data.job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	XDEBUG_LOW_REPORT_2(0u, "client id %d dest id %d", epg_client_id, epg_dest_id);

	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
		if (p_dic->resolvers[i].is_used_context == XTRUE)
		{
			continue;
		}

		p_context = &p_dic->resolvers[i];

		p_context->client_id = epg_client_id;
		p_context->is_used_context = XTRUE;
		p_context->client_dest = epg_dest_id;
		p_context->effective_disk_conf_mode = notification_type;

		/* Get lowest priority active recording */
		if (p_dic->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT)
		{
            filter_data.job_handle = p_dic->conf_info.specific.assigning_job;
		}
		lp_jobs_set.p_jobs = p_context->job_to_stop_arr;
		lp_jobs_set.max_jobs = LP_ACTIVE_RECORDINGS_VIEW_SIZE;
		stat = GetLowestPriorityRecordings (p_dic,	/* conflict */
			&p_context->p_job_to_stop_view_ref,		/* view ref address */
            (void*)&filter_data,                     /* view data */
			E_RCM_VIEW_LP_RECORDING_TO_STOP_ID,	 	/* view id */
			E_RCM_DEFAULT_VIEW_ID,					/* parent view id */
			XTRUE,									/* persist view */
			&lp_jobs_set							/* returned job set */
			);
		XERR_AB(stat == X_OK);
		p_context->num_jobs_to_stop = lp_jobs_set.actual_num_jobs;

		/* Get lowest priority stored recordings */
		lp_jobs_set.p_jobs = p_context->job_to_delete_arr;
		lp_jobs_set.max_jobs = MAX_DISK_IMM_QUERY_SIZE;
        filter_data.job_handle = p_context->job_to_stop_arr[0];
		stat = GetLowestPriorityRecordings (p_dic,	/* conflict */
			&p_context->p_job_to_delete_view_ref,	/* view ref address */
            (void*)&filter_data,                    /* view data */
			E_RCM_VIEW_LP_RECORDING_TO_DELETE_ID,	/* view id */
			E_RCM_DEFAULT_VIEW_ID,					/* parent view id */
			XTRUE,									/* persist view */
			&lp_jobs_set							/* returned job set */
			);
		XERR_AB(stat == X_OK);
		p_context->num_jobs_to_delete = lp_jobs_set.actual_num_jobs;

		/* Set context timers */
		stat = TimersSet(p_dic, &p_context->timers);
		XERR_OK_AB(stat);

		/* Finished building new context */
		p_context->is_used_context = XTRUE;
		context_initialised = XTRUE;
		break;
	}

	if (context_initialised == XFALSE)
	{
		XDEBUG_ASSERT_ZERO("Context was not initialised");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL AssociateWithClient(
		_in_		XRCM_JOB_HANDLE					job_handle,
		_in_		void							*p_data)
/*!<
  \Description: Returns XTRUE if job's FG dest ID is NOT different EPG than the
				one given in payload data, XFALSE otherwise
  \Parameters:
      \- job_handle : Job to check
      \- p_data : Payload data. Expects DIC_QUERY_FILTER_DATA.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC (AssociateWithClient)

    XSTATUS                 stat = X_OK;

    RCM_JOB                 *p_job = XNULL;
    DIC_QUERY_FILTER_DATA	*p_payload_client_id = (DIC_QUERY_FILTER_DATA*)p_data;
	int						i = 0; /* Loop variable */
	XBOOL					result = XTRUE; /* Return value */

 	/* General variables used to retrieve information on jobs */
	RCM_JOB_PROPERTY_VALUE	job_prop_val;

	/* EPG XCLIENT ids */
	XCLIENT_ID				epg_client_id = XCLIENT_ILLEGAL_ID;

	/* Job's client id */
	XULONG					rec_dest_id = 0;
	/* EPG client id */
	XULONG					epg_dest_id = 0;
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	XLOCATOR	*client_locators=NULL;
#else
	static XLOCATOR	client_locators[XPVR_MAX_XCLIENT_DESTINATIONS];
#endif
	int				num_destinations = 0;

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if(client_locators == NULL)
	{
		client_locators= (XLOCATOR *)xcalloc(sizeof(XLOCATOR) , XPVR_MAX_XCLIENT_DESTINATIONS);
	}
#endif
	/* EPG XCLIENT ids */
	XCLIENT_ID epg_ids[MAX_CLIENT_INSTANCES];
	XRCM_RESOLVER_PARAMS_HANDLE epg_params[MAX_CLIENT_INSTANCES];
	int num_resolvers = 0;

	stat = JOBS_GetJobByHandle (job_handle, &p_job);
    XERR_OK_AB(stat);

	/* Get destination id */
	stat = JOB_GetProp (p_job, E_REC_PROP_FG_DEST_ID, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	rec_dest_id = job_prop_val.value.ulongVal;

	XDEBUG_LOW_REPORT_3(0u, "Job 0x%x dest id %d query dest id %d",
		job_handle, rec_dest_id, p_payload_client_id->epg_dest);

	/* Check if job is a FG recording on the other EPG.
	If it is then filter it out. */
	stat = RCM_GetAllResolvers(epg_ids, epg_params, &num_resolvers);
	XERR_OK_AB(stat);

	for (i = 0; i < num_resolvers; ++i)
	{
		epg_client_id = epg_ids[i];
		XDEBUG_ASSERT(epg_client_id != XCLIENT_ILLEGAL_ID);

		/* Get EPG destination. EPG should have a single destination */
		stat = XPVR_GetClientDestinations(epg_client_id, &num_destinations,
			client_locators);
		XERR_OK_AB(stat);

		/* Get EPG destination id */
		stat = RCM_DEST_LOCATOR_ReadDestination(&client_locators[0], &epg_dest_id);
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_1(0u, "EPG dest id %d", epg_dest_id);

		if (epg_dest_id == rec_dest_id)
		{
			/* Job is a FG recording initiated by some EPG. If it is not
			the EPG that opened the query, it is filtered out */
			if (epg_dest_id != p_payload_client_id->epg_dest)
			{
				XDEBUG_LOW_REPORT_0(0u, "Filtering out job");
				result = XFALSE;
			}
		}
	}

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if( client_locators  != NULL)
	{
	 	xfree(client_locators);
	}
#endif
    XDEBUG_EXIT_POINT;
    return result;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void InitLpJobs (
		_in_out_	DISK_IMM_CONFLICT				*p_dic)
/*!<
  \Description: Initialize the lowest priority recordings stored by the
				Disk Immediate Conflict object.
  \Parameters:
      \- p_dic : The conflict object
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(InitLpJobs)
	int i = 0;

	/* Initialize initiating job and job to delete */
	p_dic->job_to_delete = XRCM_JOB_HANDLE_ILLEGAL;
	for (i = 0; i < LP_ACTIVE_RECORDINGS_VIEW_SIZE; ++i)
	{
		p_dic->job_to_stop_arr[i] = XRCM_JOB_HANDLE_ILLEGAL;
	}
	p_dic->num_jobs_to_stop = 0;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS InitConflict (_in_out_	DISK_IMM_CONFLICT           *p_dic,
							  _out_		RCM_JOB_FAIL_REASON_INFO	*p_fail_info)
{
    XDEBUG_DEFINE_FUNC(InitConflict)
    XSTATUS    stat = X_OK;
	int		   i = 0;

    /* Initialize conflict's LP jobs */
    InitLpJobs(p_dic);

	/* Initialize disk mode to an illegal value */
	p_dic->disk_mode = E_XDEL_MODE_LAST;

    /* No one holds this conflict (yet) */
    p_dic->handles_issued = 0;

    /* Initialize conflict resolution buffers */
    for (i = 0; i < MAX_CONF_SESSIONS; ++i)
    {
        p_dic->resolutions_buffer[i].is_occupied = XFALSE;
        /* Init conflicts sessions */
        p_dic->abstract_conflict.sessions[i] = AL_ILLEGAL_HANDLE;
    } /* for loop over conflict sessions */

	/* init the view reference */
    p_dic->p_job_to_delete_view_ref = XNULL;
    p_dic->p_job_to_stop_view_ref = XNULL;

	p_dic->num_conflict_triggers = 0;

	/* init conflict's info */
	p_dic->conf_info.host_id = RCM_SINGLE_HOST;
	p_dic->conf_info.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	p_dic->conf_info.quota_id = XQUOTA_ID_ILLEGAL;

	p_dic->simulation.simulation_id = DIC_SIMULATION_ID_ILLEGAL;

	p_dic->override_resolution = XFALSE;

    /* Init resolvers resolution contexts */
	for (i = 0; i < MAX_CLIENT_INSTANCES; ++i)
	{
        p_dic->resolvers[i].client_id = XCLIENT_ILLEGAL_ID;
        p_dic->resolvers[i].client_dest = 0;
        p_dic->resolvers[i].is_used_context = XFALSE;
        p_dic->resolvers[i].p_job_to_delete_view_ref = XNULL;
        p_dic->resolvers[i].p_job_to_stop_view_ref = XNULL;
        p_dic->resolvers[i].released_by_client = XFALSE;
        p_dic->resolvers[i].effective_disk_conf_mode = E_XRCM_DISK_CONF_MODE_UNDEF;
		p_dic->resolvers[i].num_jobs_to_delete = 0;
		p_dic->resolvers[i].num_jobs_to_stop = 0;
		p_dic->conflict_triggers[i].job = XRCM_JOB_HANDLE_ILLEGAL;
		p_dic->conflict_triggers[i].notified_client_id = XCLIENT_ILLEGAL_ID;
    } /* for loop over async resolution contexts */

	/* If context is assignment initialize the fail_info_reason */
	if (p_dic->conf_info.creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT)
	{
		XDEBUG_ASSERT(p_fail_info != XNULL);
		p_fail_info->reason = E_RCM_JOB_FAIL_REASON_DISK_CANT_START;
		p_fail_info->num_jobs = 0;
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetConflictInfo (_in_out_ DISK_IMM_CONFLICT           *p_dic,
                                 _in_     CONFLICT_CONSTRUCTION_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC(GetConflictInfo)
    XSTATUS                     stat = X_OK;
    RCM_JOB                     *p_job = XNULL;
    RCM_RESOURCE_UPDATE_INFO    *p_update = XNULL;


    /* copy relevant conflict info */
    switch ( p_dic->conf_info.creation_cause)
    {
      case E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT :

        p_dic->conf_info.specific.assigning_job =
        p_info->construction_info.p_internal_info->coordinator_info.job_handle;
		XDEBUG_ASSERT(p_dic->conf_info.specific.assigning_job != XRCM_JOB_HANDLE_ILLEGAL);
		p_dic->conf_info.host_id = RCM_SINGLE_HOST;
		p_dic->conf_info.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

        stat = JOBS_GetJobByHandle(p_dic->conf_info.specific.assigning_job, &p_job);
        XERR_OK_AB(stat);
        stat = JOB_GetAssociatedStorage(p_job, (void*)&p_dic->conf_info.quota_id);
        XERR_OK_AB(stat);
        break;

      case E_DIC_CREATION_CAUSE_RESOURCE_UPDATE :
        p_update =
          p_info->construction_info.p_internal_info->rm_info.p_resource_update_info;

		/* get quota-id which is associated with the updated quota-part */
		stat = DF_GetInstanceQuotaId(p_info->construction_info.p_internal_info->rm_info.info.conflicted_uses.resource_identifier.instance_id, &(p_dic->conf_info.quota_id));
		XERR_OK_AB(stat);

        p_dic->conf_info.host_id = p_info->construction_info.p_internal_info->rm_info.info.conflicted_uses.resource_identifier.host_id;
		if ((p_update->event == E_RCM_RESOURCE_UPDATE_EVENT_DISABLED) &&
			(p_dic->conf_info.instance_id == p_info->construction_info.p_internal_info->rm_info.info.conflicted_uses.resource_identifier.instance_id)) {
			/* In case of disabling disk instance - only already opened conflicts on the disabled disk are relevant.
			If the original conflict's cause is job-assignment - we want to restart the resolution on a different disk-instance. for this purpose -
			we set the instance-id to illegal, so that the resolution-algorithm will choose the best disk-instance for resolution */
			if (p_dic->conf_info.prev_creation_cause == E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT) {
				p_dic->conf_info.creation_cause = E_DIC_CREATION_CAUSE_JOB_ASSIGNMENT;
				p_dic->conf_info.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
				p_dic->override_resolution = XTRUE;
				break;
			}
			/* Else - just leave the conflict as is. let the resolution continue on the disabled disk (although it is meaningless).
			The clients should handle the disk-disconnection appropriately */
		}
		else {
			p_dic->conf_info.instance_id = p_info->construction_info.p_internal_info->rm_info.info.conflicted_uses.resource_identifier.instance_id;
		}
        p_dic->conf_info.specific.resource_update_info =
                                p_update->specific_info.disk_info;
		XDEBUG_HIGH_REPORT_2(0u, "Conflict info: quota-id %d, disk-instance-id 0x%x", p_dic->conf_info.quota_id, p_dic->conf_info.instance_id);
        break;

      default:
        break;
	}

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsThresholdNotifyRequired (
                                    _in_      XQUOTA_ID     quota_id,
                                    _out_     XBOOL*        p_isNotifyRequired)
{

    /* Please don't remove this function!!!! */

    /* In DirecTV this function should be moved from XQUOTA to RCM ownership
    * see XQUOTA_IsNotifyRequired
    * PSC team requested to keep it in the meantime as an empty function to make sure
    * it will not be forgotten when RCM code will be ported to DirecTV */


	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = quota_id;

#ifdef RCM_DIRECTV
    /* The function will return XFALSE if:
       1. there is ONLY RB recording and there is NO CURRENT SFRB and the
          RB size is LESS than 91 minutes.
       2. quota is smaller than its warning limit */
#endif

    *p_isNotifyRequired = XTRUE;
    return X_OK;
}

/* In case disk space was freed, notify all jobs waiting for OC disk to
retry */
PRVFUNC XSTATUS HandleResourcesRelease(
	_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET *p_released_set)
{
	XDEBUG_DEFINE_FUNC(HandleResourcesRelease)

	XSTATUS stat = X_OK;
	/* Variables for OBC access */
	OBC					obc;
	OBC_READ_ITERATOR	itr;
	XSTATUS				itr_stat = X_ERROR;
	XBOOL				is_dirty;
	int					num_returned;
	/* Variables for jobs iteration */
	XRCM_JOB_HANDLE	job_handle;
	RCM_JOB			*p_job;
	JOB_REQUIREMENT	job_requirement;
	/* Variables for requirement browsing */
	int								config_idx;
	RCM_RESOURCE_USES_ASSIGNMENT	*p_disk_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	RCM_RESOURCE_IDENTIFIER			disk_id;

	disk_id.host_id = RCM_HOST_ID_ILLEGAL;
	disk_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	disk_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;

	stat = RESOURCES_SET_FindResource(p_released_set, &disk_id, &p_disk_resource);
	XERR_OK_AB(stat);

	if(!p_disk_resource)
	{
		/* If no disk is released, do nothing */
		return X_OK;
	}

	stat = RESOURCE_FindUse(p_disk_resource, E_RCM_USE_TYPE_DISK_SPACE, &p_use);
	XERR_OK_AB(stat);

	if(!p_use)
	{
		/* No disk space is freed, do nothing */
		return X_OK;
	}

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	itr_stat = OBC_View_GetIterator(obc, XNULL, &itr);
	stat = itr_stat;
	XERR_OK_AB(stat);

	do{
		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned > 0)
		{
			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_GetRequiredResourcesOnly(p_job, &job_requirement);
			XERR_OK_AB(stat);

			for(config_idx = 0 ; config_idx < job_requirement.num_configs ; ++config_idx)
			{
				stat = RESOURCES_SET_FindResource(
					&(job_requirement.configs[config_idx].resources),
					&disk_id, &p_disk_resource);
				XERR_OK_AB(stat);

				if(p_disk_resource)
				{
					stat = RESOURCE_FindUse(p_disk_resource,
						E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, &p_use);
					XERR_OK_AB(stat);

					if(p_use)
					{
						XDEBUG_LOW_REPORT_1(0u, "Job 0x%x is waiting for OC disk", job_handle);

						stat = JOB_NotifyClientRetry(p_job);
						XERR_OK_AB(stat);
					}
				}
			}
		}
	}while(num_returned > 0);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}

PRVFUNC XSTATUS GetSufficientJobSetToStop(_in_ OBC_READ_ITERATOR read_itr,
														_in_out_ RCM_JOB_HANDLE_SET *p_sufficient_job_set_to_stop)
{
	XDEBUG_DEFINE_FUNC(GetSufficientJobSetToStop)
	XSTATUS stat = X_OK;
	int arr_index = 0;
	int num_returned = 1;
	XRCM_JOB_HANDLE job_handle;
	XBOOL is_dirty = XFALSE;
	RCM_JOB	*p_job = XNULL;
	RCM_JOB_TYPE job_type = E_RCM_JOB_TYPE_UNDEF;

	p_sufficient_job_set_to_stop->size = 0;

	while (num_returned > 0)
	{
		stat = OBC_Iterator_GetNext(read_itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned == 0)
		{
			/* Finished iteration */
			break;
		}

		stat = JOBS_GetJobByHandle(job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		if(E_RCM_JOB_TYPE_REVIEW_BUFFER == job_type)
		{
			XDEBUG_HIGH_REPORT_1(0u, "Skipping the RB job, Job Handle 0x%x", job_handle);
			continue;
		}

		XDEBUG_ASSERT(E_RCM_JOB_TYPE_RECORDING == job_type);

		if(arr_index > MAX_DISK_IMM_INITIATING_JOBS)
		{
			XDEBUG_ASSERT_ZERO("Sufficient job to stop buffer too small");
			XERR_RAISE(stat, X_ERROR);
		}

		p_sufficient_job_set_to_stop->handles_arr[arr_index++] = job_handle;
		p_sufficient_job_set_to_stop->size++;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


PRVFUNC XSTATUS GetSufficientSetToDelete(_in_ RCM_RESOURCE_INSTANCE_ID disk_instance_id,
										 _in_ XRCM_JOB_HANDLE	initiating_job,
										 _in_ OBC_READ_ITERATOR read_itr,
										 _in_out_ RCM_JOB_HANDLE_SET *p_sufficient_set_to_delete)
{
	XDEBUG_DEFINE_FUNC(GetSufficientSetToDelete)

	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE job_handle;
	int num_returned = 1;
	XBOOL is_dirty = XFALSE;
	RCM_JOB	*p_initiating_job = XNULL;
	RCM_JOB	*p_job = XNULL;
	RCM_JOB_TYPE job_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
	int free_space_required = 0;
	XULONG job_estimated_size = 0;
	XULONG free_space_in_kb = 0;
	XULONG warning_limit = 0;
	XQUOTA_PART_HANDLE	quota_part_id = XQUOTA_PART_ILLEGAL;
	PRIORITY_GROUP priority_group;

	/* conflict resolution must be associated with a specific disk instance */
	XDEBUG_ASSERT(disk_instance_id != RCM_RESOURCE_INSTANCE_ID_ILLEGAL);

	p_sufficient_set_to_delete->size = 0;

	stat = JOBS_GetJobByHandle (initiating_job, &p_initiating_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_initiating_job, &job_type);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(E_RCM_JOB_TYPE_RECORDING == job_type);

	stat = JOB_GetProp (p_initiating_job, E_REC_PROP_ESTIMATED_SIZE, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	job_estimated_size = job_prop_val.value.ulongVal;

	stat = RM_GetDiskQuotaPartId(disk_instance_id, &quota_part_id);
	XERR_OK_AB(stat);

	stat = XQUOTA_GetFreeSizeInKB(quota_part_id, &free_space_in_kb);
	XERR_OK_AB(stat);

	stat = XQUOTA_GetWarningLimit(quota_part_id, &warning_limit);
	/*stat = XQUOTA_GetWarningLimit(quota_id, &warning_limit);*/
	XERR_OK_AB(stat);

	/* Casting to int performed to avoid signed/unsigned problems.
	Casting to int should be safe - A quota with size 1000 GB
	is about 10^9 in KB, and considerably smaller than MAX_INT */
	free_space_required = (int)job_estimated_size + (int)warning_limit - (int)free_space_in_kb;

	/* Make sure that this value is legal so query result is not empty.
	This can happen for example if between getting the conflict handle and
	opening the query some expired PPV recordings were deleted automatically
	or limit was lowered because recordings ended. */
	free_space_required = (free_space_required < 0) ? 1 : free_space_required;

	while ( (free_space_required > 0) && (num_returned > 0) )
	{
		stat = OBC_Iterator_GetNext(read_itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		if(num_returned == 0)
		{
			/* Finished iteration */
			break;
		}


		stat = JOBS_GetJobByHandle(job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(E_RCM_JOB_TYPE_RECORDING == job_type);

		priority_group = GetJobPriorityGroup(p_job);
		if(priority_group != E_PRIORITY_GROUP_LOWEST)
			continue;

		/* Add job to sufficient set array and decrease its size from the total
		size required for the initiating job */
		if (p_sufficient_set_to_delete->size >= MAX_DISK_IMM_QUERY_SIZE)
		{
			XDEBUG_ASSERT_ZERO("Sufficient set buffer too small");
			XERR_RAISE(stat, X_ERROR);
		}
		p_sufficient_set_to_delete->handles_arr[p_sufficient_set_to_delete->size] = job_handle;
		p_sufficient_set_to_delete->size++;

		stat = JOB_GetProp(p_job, E_REC_PROP_PROG_SIZE, PROP_USE_ILLEGAL, &job_prop_val);
		XERR_OK_AB(stat);
		free_space_required -= (int)job_prop_val.value.ulongVal;

	} /* while */
	/* CQ1484385 : This CQ is same as CQ1109001.
	     As a fix for CQ1109001, below XDEBUG_ASSERT is removed. With reference to the same,
	     XDEBUG_ASSERT is commented.
	     Scenario 	: Disk Full - Warning Mode - 1 UNKEEP event -Record a event with duration > UNKEEP event.
	     Description: In Release mode, the scenario works well by throwing a DIConflict OSD and user either
	                           (i)  stops the current recording or
	                           (ii) Deletes the UNKEEP event and Recording continues. Recording stops once the XQUOTA
	                                space is not available.
	                        In Debug mode, it hits the XDEBUG_ASSERT and the box crashes. It hits the ASSERT because
	                                               no. of sufficient events to delete is very less and free_space_required
	                                               becoming <=0 in real-time is rare occurence.
	      Solution 	: XDEBUG_ASSERT is commented. Now In Debug mode, scenario works same as Release mode.
	 */
	//XDEBUG_ASSERT(free_space_required <= 0); /* Make sure set resolves the conflict */
	if(free_space_required > 0)
	{
		XDEBUG_LOW_REPORT_2(0u, "Free space required ( %d ) exceeds disk-space left ( %d )", free_space_required, (int)free_space_in_kb);
	}
	XDEBUG_EXIT_POINT;
	return stat;
}

#ifdef XTVSER_FEATURE_CSER_ENABLE
PRVFUNC XSTATUS ResolveConflictForCSER(_in_ DISK_IMM_CONFLICT *p_conf,
                                        _out_ RCM_JOB_FAIL_REASON_INFO *p_fail_info)
{
	XDEBUG_DEFINE_FUNC(ResolveConflictForCSER)

	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE job_handle;
	int num_returned = 1;
	XBOOL is_dirty = XFALSE;
	RCM_JOB	*p_assigning_job = XNULL;
	RCM_JOB	*p_job = XNULL;
	RCM_JOB_TYPE job_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
	int free_space_required = 0;
	XULONG job_size_in_kb = 0;
	XULONG free_space_in_kb = 0;
	XULONG warning_limit = 0;
	XQUOTA_PART_HANDLE	quota_part_id = XQUOTA_PART_ILLEGAL;
	PRIORITY_GROUP priority_group;
  	XRCM_JOB_HANDLE	sufficient_set_to_delete_arr[MAX_DISK_IMM_QUERY_SIZE];
    XUSHORT num_of_jobs_to_delete = 0;


	OBC					obc = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	VIEW_REFERENCE		*p_parent_view_ref = XNULL;
    VIEW_REFERENCE		*p_ref_addr = XNULL;
	QUOTA_FILTER_DATA   filter_data;
	XSTATUS             view_enable_stat = X_OK;
	XSTATUS				exit_point_stat = X_OK;

	printf("ResolveConflictForCSER: ENTER\n");

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	/* get reference to the desired view into the correct holder */
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LP_NETWORK_PVOD_ID, &p_ref_addr);
	XERR_OK_AB(stat);

    filter_data.quota_id = p_conf->conf_info.quota_id;
	filter_data.disk_instance_id = p_conf->conf_info.instance_id;
    filter_data.job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	/* Enable view */
	view_enable_stat = OBC_View_Enable((p_ref_addr)->view, obc,NULL, (void*)&filter_data);
	XERR_AB(stat == X_OK);

    stat = OBC_View_GetIterator(obc, (p_ref_addr)->view, &itr);
	XERR_OK_AB(stat);

	stat = RM_GetDiskQuotaPartId(p_conf->conf_info.instance_id, &quota_part_id);
	XERR_OK_AB(stat);

	stat = XQUOTA_GetFreeSizeInKB(quota_part_id, &free_space_in_kb);
	XERR_OK_AB(stat);

	stat = XQUOTA_GetWarningLimit(quota_part_id, &warning_limit);
	XERR_OK_AB(stat);

	free_space_required = (int)warning_limit;

	printf("ResolveConflictForCSER: Quota Part Id[%d], FreeSpace[%d], WarningLimit[%d]\n", quota_part_id, free_space_in_kb, warning_limit);

	stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
	XERR_OK_AB(stat);

	while ( (free_space_required > 0) && (num_returned > 0) )
	{

		stat = JOBS_GetJobByHandle(job_handle, &p_job);
		XERR_OK_AB(stat);

		printf("ResolveConflictForCSER: Deleting Job 0x%x\n", job_handle);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(E_RCM_JOB_TYPE_RECORDING == job_type);

		stat = SendInstructionDeleteForCSER(p_conf, job_handle, E_RCM_JOB_FAIL_REASON_DISK_DELETE_FOR_CSER);
		XERR_OK_AB(stat);

		stat = JOB_GetProp(p_job, E_REC_PROP_PROG_SIZE, PROP_USE_ILLEGAL, &job_prop_val);
		XERR_OK_AB(stat);

		free_space_required -= (int)job_prop_val.value.ulongVal;

		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

	} /* while */

	XDEBUG_EXIT_POINT;
    if (itr != XNULL)
	{
		/* Need to release the iterator */
		exit_point_stat = OBC_View_ReleaseIterator(itr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
	}


	if(p_ref_addr != NULL)
	{
		/* disable view */
		exit_point_stat = OBC_View_Disable((p_ref_addr)->view);
	}

	stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;

	/* release of the parent is not required since it must be shared */
    if(p_ref_addr != XNULL)
    {
		/* release reference */
		exit_point_stat = VIEWS_MANAGER_ReleaseViewReference(p_ref_addr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
    }

	p_ref_addr = XNULL;

	printf("ResolveConflictForCSER: EXIT stat=%d\n", stat);

	return stat;
}

#endif //XTVSER_FEATURE_CSER_ENABLE

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PRVFUNC XSTATUS ResolveConflictToTranscode(_in_ DISK_IMM_CONFLICT *p_conf,
                                        _out_ RCM_JOB_FAIL_REASON_INFO *p_fail_info)
{
    /*!<
      \Description: Resolves a disk conflict when disk mode is Auto
      get the sufficient lowest priority recording jobs, if the free space will be availble after
      deleting the recodings then send delete instruction for those jobs and update the
      fail reason to wait for retry, otherwise if the sufficient lowest priority rcordings
      is not found then return
      \Parameters:
          \- p_conf : The disk conflict that is resolved
          \- p_fail_info : fail reason .

      \Returns: X_OK or X_ERROR
    \*---------------------------------------------------------------------------*/


	XDEBUG_DEFINE_FUNC(ResolveConflictToTranscode)

	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE job_handle;
	int num_returned = 1;
	XBOOL is_dirty = XFALSE;
	RCM_JOB	*p_assigning_job = XNULL;
	RCM_JOB	*p_job = XNULL;
	RCM_JOB_TYPE job_type = E_RCM_JOB_TYPE_UNDEF;
	RCM_JOB_PROPERTY_VALUE	job_prop_val;
	int free_space_required = 0;
	XULONG job_size_in_kb = 0;
	XULONG free_space_in_kb = 0;
	XULONG warning_limit = 0;
	XQUOTA_PART_HANDLE	quota_part_id = XQUOTA_PART_ILLEGAL;
	PRIORITY_GROUP priority_group;
  	XRCM_JOB_HANDLE	sufficient_set_to_delete_arr[MAX_DISK_IMM_QUERY_SIZE];
    XUSHORT num_of_jobs_to_delete = 0;


	OBC					obc = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	VIEW_REFERENCE		*p_parent_view_ref = XNULL;
    VIEW_REFERENCE		*p_ref_addr = XNULL;

	QUOTA_FILTER_DATA   filter_data;
	XSTATUS             view_enable_stat = X_OK;
	XSTATUS				exit_point_stat = X_OK;


	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	/* get parent reference */
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_DEFAULT_VIEW_ID, &p_parent_view_ref);
	XERR_OK_AB(stat);

	/* get reference to the desired view into the correct holder */
	stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LP_RECORDING_TO_DELETE_ID, &p_ref_addr);
	XERR_OK_AB(stat);


    filter_data.quota_id = p_conf->conf_info.quota_id;
	filter_data.disk_instance_id = p_conf->conf_info.instance_id;
    filter_data.job_handle = p_conf->conf_info.specific.assigning_job;

	/* Enable view */
	view_enable_stat = OBC_View_Enable((p_ref_addr)->view, obc,
		p_parent_view_ref->view, (void*)&filter_data);
	XERR_AB(stat == X_OK);

    stat = OBC_View_GetIterator(obc, (p_ref_addr)->view, &itr);
	XERR_OK_AB(stat);


	stat = JOBS_GetJobByHandle (p_conf->conf_info.specific.assigning_job, &p_assigning_job);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_assigning_job, &job_type);
	XERR_OK_AB(stat);

	stat = JOB_GetProp (p_assigning_job, E_TRANSCODE_JOB_PROP_PROGRAM_SIZE_KB, PROP_USE_ILLEGAL, &job_prop_val);
	XERR_OK_AB(stat);
	job_size_in_kb = job_prop_val.value.ulongVal;

	stat = RM_GetDiskQuotaPartId(p_conf->conf_info.instance_id, &quota_part_id);
	XERR_OK_AB(stat);

	stat = XQUOTA_GetFreeSizeInKB(quota_part_id, &free_space_in_kb);
	XERR_OK_AB(stat);

	stat = XQUOTA_GetWarningLimit(quota_part_id, &warning_limit);
	/*stat = XQUOTA_GetWarningLimit(quota_id, &warning_limit);*/
	XERR_OK_AB(stat);

	/* Casting to int performed to avoid signed/unsigned problems.
	Casting to int should be safe - A quota with size 1000 GB
	is about 10^9 in KB, and considerably smaller than MAX_INT */
	free_space_required = (int)job_size_in_kb + (int)warning_limit - (int)free_space_in_kb;

	/* Make sure that this value is legal so query result is not empty.
	This can happen for example if between getting the conflict handle and
	opening the query some expired PPV recordings were deleted automatically
	or limit was lowered because recordings ended. */
	free_space_required = (free_space_required < 0) ? 1 : free_space_required;

	stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
	XERR_OK_AB(stat);

	while ( (free_space_required > 0) && (num_returned > 0) )
	{
		stat = JOBS_GetJobByHandle(job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(E_RCM_JOB_TYPE_RECORDING == job_type);

		priority_group = GetJobPriorityGroup(p_job);
		if(priority_group != E_PRIORITY_GROUP_LOWEST)
		{
			stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
			XERR_OK_AB(stat);
			continue;
		}

		/* Add job to sufficient set array and decrease its size from the total
		size required for the initiating job */
		if (num_of_jobs_to_delete >= MAX_DISK_IMM_QUERY_SIZE)
		{
			XDEBUG_ASSERT_ZERO("Sufficient set buffer too small");
			XERR_RAISE(stat, X_ERROR);
		}
		sufficient_set_to_delete_arr[num_of_jobs_to_delete] = job_handle;
		num_of_jobs_to_delete++;

		stat = JOB_GetProp(p_job, E_REC_PROP_PROG_SIZE, PROP_USE_ILLEGAL, &job_prop_val);
		XERR_OK_AB(stat);
		free_space_required -= (int)job_prop_val.value.ulongVal;

		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

	} /* while */
    /*free space can not be found so return without resolution*/
	if(free_space_required > 0)
	{
		XDEBUG_LOW_REPORT_2(0u, "Free space required ( %d ) exceeds disk-space left ( %d )", free_space_required, (int)free_space_in_kb);
	}
    /*free space found so send delete instruction for the sufficient lp recordings*/
    else
    {
       stat = SendInstructionDeleteFromDiskToContinueTranscoding(p_conf,sufficient_set_to_delete_arr,num_of_jobs_to_delete);
       XERR_OK_AB(stat);
       /*change the fail reson so that the client waits for the retry instead of
       stopping the transcoding*/
       p_fail_info->reason = E_RCM_JOB_FAIL_REASON_DISK_WAIT_FOR_RETRY;
    }
	XDEBUG_EXIT_POINT;
    if (itr != XNULL)
	{
		/* Need to release the iterator */
		exit_point_stat = OBC_View_ReleaseIterator(itr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
	}


	/* disable view */
	exit_point_stat = OBC_View_Disable((p_ref_addr)->view);
	stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;

	/* release of the parent is not required since it must be shared */
    if(p_ref_addr != XNULL)
    {
		/* release reference */
		exit_point_stat = VIEWS_MANAGER_ReleaseViewReference(p_ref_addr);
		stat = (exit_point_stat != X_OK) ? exit_point_stat : stat;
    }

	p_ref_addr = XNULL;

	return stat;
}
#endif


/** @brief Returns the IDs of resolvers that need to be notified about this
	conflict.
	@param[in] p_conf - reference to conflict
	@param[out] resolvers_list - list of IDs of relevant EPGs, assumed to be
		at least MAX_CLIENT_INSTANCES long.
	@param[out] p_resolvers_list_len - the number of IDs in the list
	@retuern X_OK of successful or other value if error

	The resulted list will contain EPGs that are related to jobs that are going
	to be stopped, according to this conflict. In systems that use FG/BG
	distinction there may be cases when not all resolvers will be included in
	the result.
*/
PRVFUNC XSTATUS GetResolversToNotify(_in_ DISK_IMM_CONFLICT *p_conf,
									_out_ XCLIENT_ID *resolvers_list,
									_out_ int *p_resolvers_list_len)
{
	XDEBUG_DEFINE_FUNC(GetResolversToNotify)

	XSTATUS stat = X_ERROR;
	RCM_JOB	*p_job = XNULL;
	XCLIENT_ID possible_resolvers[MAX_CLIENT_INSTANCES];
	XCLIENT_ID client_ids[MAX_CLIENT_INSTANCES];
	int num_possible_resolvers = 0;
	int	num_clients = 0;
	XRCM_RESOLVER_PARAMS_HANDLE epg_params[MAX_CLIENT_INSTANCES];
	XBOOL resolver_found;
	static XLOCATOR client_locator;

	/* loop variables */
	int i = 0;
	int j = 0;
	int k = 0;

	REC_JOB_STRATEGY rec_strategy;
	/* used to retrieve information on jobs */
	RCM_JOB_PROPERTY_VALUE	job_prop_val;

	/* Get EPGs client ids */
	stat = RCM_GetAllResolvers(resolvers_list, epg_params, p_resolvers_list_len);
	XERR_OK_AB(stat);

	/* Only if there are FG/BG non-related EPG needs to be filtered out */
	if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT))
	{
		/* Check recording strategy of lowest priority active recording */
		stat = JOBS_GetJobByHandle (p_conf->job_to_stop_arr[0], &p_job);
		XERR_OK_AB(stat);

		stat = RECORDING_JOB_GetStrategy(p_job, &rec_strategy);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "Job 0x%x strategy %d", p_conf->job_to_stop_arr[0],
			rec_strategy);

		/* Since the list of jobs to stop is sorted from least to most and FG
		have priority over BG, if the first job is FG it implies that all other
		jobs are FG as well */
		if (rec_strategy == E_REC_JOB_STRATEGY_RECORD &&
			REC_IsFg(p_job) == XTRUE)
		{
			XDEBUG_LOW_REPORT_1(0u, "Num jobs to stop %d", p_conf->num_jobs_to_stop);

			memcpy(possible_resolvers, resolvers_list,
				sizeof(XCLIENT_ID) * (*p_resolvers_list_len));
			num_possible_resolvers = *p_resolvers_list_len;

			*p_resolvers_list_len = 0;

			/* iterate through all jobs until all jobs are processed or all
			EPGs are marked as required (num_possible_resolvers == 0) */
			for (k = 0; k < p_conf->num_jobs_to_stop && num_possible_resolvers > 0 ; ++k)
			{
				stat = JOBS_GetJobByHandle (p_conf->job_to_stop_arr[k], &p_job);
				XERR_OK_AB(stat);

				/* Get destination id */
				stat = JOB_GetProp (p_job, E_REC_PROP_FG_DEST_ID, PROP_USE_ILLEGAL, &job_prop_val);
				XERR_OK_AB(stat);

				XDEBUG_LOW_REPORT_2(0u, "Job handle 0x%x FG dest id %d",
					p_conf->job_to_stop_arr[k], job_prop_val.value.ulongVal);

				stat = XCATALOG_ConvertDestIdToDestLocator(job_prop_val.value.ulongVal,
					&client_locator);
				XERR_AB(stat == X_OK);

				stat = XPVR_GetDestinationClients(&client_locator, &num_clients, client_ids);
				XERR_AB(stat == X_OK);

				resolver_found = XFALSE;

				/* find whether the client is one of the EPGs */
				for (i = 0; i < num_clients && !resolver_found; ++i)
				{
					for (j = 0; j < num_possible_resolvers && !resolver_found ; ++j)
					{
						if (client_ids[i] == possible_resolvers[j])
						{
							/* add the EPG to the list of resolvers */
							XDEBUG_ASSERT(*p_resolvers_list_len < MAX_CLIENT_INSTANCES);
							resolvers_list[*p_resolvers_list_len] = possible_resolvers[j];
							++(*p_resolvers_list_len);

							/* remove the resolver from the possible resolvers list in
							order to indicate that it was processed */
							--num_possible_resolvers;
							possible_resolvers[j] = possible_resolvers[num_possible_resolvers];

							/* there can be at most one EPG related to FG, hence
							loop is broken */
							resolver_found = XTRUE;
						}
					} /* For loop over conflict clients */
				} /* For loop over destination clients */
			} /* For loop over LP jobs to stop */
		} /* if (LP job to stop is FG) */
	}/* if system supports FG/BG */

	stat = X_OK;

	XDEBUG_EXIT_POINT;

	return stat;
}


/** @brief Checks if a job exists.
	@param[in] job_handle - The job to be check.
	@retuern Returns XTRUE if the job exists, XFALSE otherwiser.
*/
PRVFUNC XBOOL IsJobExist(_in_ XRCM_JOB_HANDLE job_handle,
						 _out_ RCM_JOB        **p_job)
{
	XDEBUG_DEFINE_FUNC(IsJobExist)

	XSTATUS			stat = X_OK;

	stat = JOBS_GetJobByHandle(job_handle, p_job);

	if(stat == XSTATUS_OK_NO_SUCH_JOB)
	{
		return XFALSE;
	}
	else
	{
		return XTRUE;
	}
}
