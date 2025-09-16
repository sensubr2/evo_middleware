#include "xdebug_ng.h"
#include "rm_api.h"
#include "conflict_private.h"
#include "rcm_fw_utils.h"
#include "live_job.h"
#include "streaming_job.h"
#include "rcm_if.h"
#include "recording_job.h"
#include "resolve_instructions.h"
#include "tuner_imm_conf.h"
#include "plg_configurator_funcs.h"
#include "tuner_resource_instance.h"

#include "ric.h"
#include "rcc.h"
#include "rcc_prv.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("rcc.c", RCM)

static RM_COMMIT_RESOLUTION_JOB_INFO_SET    gs_rcc_resolution_set;
static XCLIENT_ID                           gs_epg_client_id = XCLIENT_ILLEGAL_ID;
static XLOCATOR                             gs_rcc_dest_locator;

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

PUBFUNC XSTATUS RCC_Init(_out_ CONFLICT_VIRTUAL_TABLE*   p_rcc_vt)
{
    XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(RCC_Init)

    memset(p_rcc_vt, 0, sizeof(*p_rcc_vt));
    p_rcc_vt->construct = RCC_Construct;
    p_rcc_vt->destruct = RCC_Destruct;

    p_rcc_vt->update = RCC_Update;

    p_rcc_vt->is_resolved = RCC_IsResolved;

    p_rcc_vt->get_info = RCC_GetInfo;
    p_rcc_vt->get_string_info = RCC_GetStringInfo;
    p_rcc_vt->get_resolution_buffer = RCC_GetResolutionBuffer;
    p_rcc_vt->release_resolution_buffer = RCC_ReleaseResolutionBuffer;
    p_rcc_vt->release_handle = RCC_ReleaseHandle;
    p_rcc_vt->is_open = RCC_IsOpen;
    p_rcc_vt->test_resolution = RCC_TestResolution;
    p_rcc_vt->commit_resolution = RCC_CommitExternalResolution;

    p_rcc_vt->query_init = RCC_QueryInit;
    p_rcc_vt->query_term = RCC_QueryTerm;
    p_rcc_vt->open_query = CONF_COMMON_OpenQuery;
    p_rcc_vt->close_query = CONF_COMMON_CloseQuery;
    p_rcc_vt->query_get_next_jobs = RCC_QueryGetNextJobs;
    p_rcc_vt->query_get_prev_jobs = CONF_COMMON_QueryGetPrevJobs;
    p_rcc_vt->query_get_num_jobs = CONF_COMMON_QueryGetNumJobs;
    p_rcc_vt->update_resolution = CONF_COMMON_UpdateResolution;
    p_rcc_vt->reset_resolution = CONF_COMMON_ResetResolution;

    return stat;
}

PRVFUNC XSTATUS RCC_Update(_in_ CONFLICT*                  p_conflict,
                           _in_ EXTENDED_CONFLICT_INFO*    p_info)
{
    return RCC_UpdateInternal(p_conflict, p_info, XFALSE);
}

PRVFUNC XSTATUS RCC_UpdateInternal(_in_ CONFLICT*                  p_conflict,
                                   _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                   _in_ XBOOL                      suppress_msg)
{

    XSTATUS                     stat = X_OK;
    ResCheckConf_t*             p_this = (ResCheckConf_t*) p_conflict;
    XBOOL                       is_conflicted = XFALSE;
    XBOOL                       affecting_view_changed = XFALSE;
    XBOOL                       dependent_view_changed = XFALSE;
    XNOTIFY_TYPE                notify_type = E_XNOTIFY_TYPE_EXTERNAL_FIRST;
    XBOOL                       notification_required = XFALSE;
    int                         current_use_handle = 0;
    int                         other_use_handle = 0;
    RIC_VIEW_DATA    data_1;
    RIC_VIEW_DATA    data_2;
    RCM_VIEW_ID                 views_list[2];
    void*                       p_view_data_1[2];
    void*                       p_view_data_2[2];
    XBOOL                       is_update_relevant = XTRUE;
    XBOOL                       is_live_still_relevant = XTRUE;
    XSTATUS                     disable_disk_stat = X_ERROR;
    E_RCC_TUNER_CONF_ACTION     action = E_RCC_TUNER_CONF_ACTION_UNDEF;
    XUSHORT                     loop = 0;
    RCM_JOB*                    p_job;
    XRCM_JOB_HANDLE             job_handle;

    XDEBUG_DEFINE_FUNC(RCC_UpdateInternal)

    if((p_this->state == E_RCC_TUNER_CONF_STATE_UNDEF)
                                          ||  (p_this->state == E_RCC_TUNER_CONF_STATE_REFERENCED_RESOLVED)
                                          ||  (p_this->state == E_RCC_TUNER_CONF_STATE_TERMINATED))
    {
        XDEBUG_LOW_REPORT_3(0u,
                            "UpdateInternal is not relevant for conflict handle external 0x%x internal 0x%x State = %d",
                            p_conflict->external_handle,
                            p_conflict->internal_handle,
                            p_this->state);
        return X_OK;
    }

    if(p_info != XNULL)
    {
        XDEBUG_LOW_REPORT_1(0u, "The cause for the update is 0x%x", p_info->coordinator_info.cause);

        stat = RCM_FW_UTIL_IsUpdateRelevant(p_info, &is_update_relevant);
        XERR_OK_AB(stat);

        for(loop = 0; loop < p_this->monitored_job_set.num_jobs; loop++)
        {
            job_handle = p_this->monitored_job_set.jobs[loop];

            stat = JOBS_GetJobByHandle(job_handle, &p_job);

            if(stat == XSTATUS_OK_NO_SUCH_JOB)
            {
                XDEBUG_LOW_REPORT_1(0u, "job 0x%lx does not exists any more", job_handle);
                is_live_still_relevant = XFALSE;
                stat = X_OK;
            }
        }

        XERR_OK_AB(stat);
    }

    if(is_live_still_relevant == XFALSE)
    {
        XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
        p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_LIVE_TERM, &action);
        XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

        if(action == E_RCC_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sending resolve notification");
            stat = RCC_GetEPGInfo(p_this);
            XERR_OK_AB(stat);

            stat = RCM_FW_UTIL_NotifyEpg(p_this->base_conflict.external_handle,
                                         E_XRCM_NOTIFY_CONFLICT_RESOLVED,
                                         gs_epg_client_id,
                                         &gs_rcc_dest_locator);
            XERR_OK_AB(stat);
        }
        else
        {
            XDEBUG_ASSERT(action == E_RCC_TUNER_CONF_ACTION_UNDEF);
        }
    }

    /* If the update is not relevant for this conflict or live is no relevant any more*/
    if((!is_update_relevant) || (is_live_still_relevant == XFALSE))
    {
        XDEBUG_LOW_REPORT_3(0u,
                            "Conflict external handle 0x%x internal handle 0x%x isn't updated %s",
                            p_conflict->external_handle,
                            p_conflict->internal_handle,
                            ((is_live_still_relevant == XTRUE) ? "Update is not relevant" : "monitored job is not relevant"));

        return X_OK;
    }

    current_use_handle = p_this->current_use_handle;
    other_use_handle = (current_use_handle + 1) % 2;

    /* Set p_this to use the other_handle in the FF algorithm */
    p_this->current_use_handle = other_use_handle;

    disable_disk_stat = DISK_EnableBlindAssignment();

    XDEBUG_ASSERT(FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING));

    /* The FF algorithm will update the affecting/dependent views if needed.*/
	stat = RIC_RunFastForwardAlgorithm(&p_this->monitored_job_set,
										p_this->rec_job_prop_handle[p_this->current_use_handle],
										p_this->obc,
										XTRUE,
										&p_this->dummy_job_decoder_id_locator,
										FF_TIME_PERIOD + FF_MARGIN,
										&is_conflicted);

    XERR_OK_AB(stat);

    if(disable_disk_stat == X_OK)
    {
        DISK_DisableBlindAssignment();
    }

    /* If FF algorithm didn't find a conflict. */
    if(XFALSE == is_conflicted)
    {
        XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
        p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED, &action);
        XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

        if(action == E_RCC_TUNER_CONF_ACTION_REPROTECT_MONITORED_JOB)
        {
            for(loop = 0; loop < p_this->monitored_job_set.num_jobs; loop++)
            {
                stat = RCM_FW_UTIL_UpdateJobBoolProp(p_this->monitored_job_set.jobs[loop], E_LIVE_PROP_IS_PROTECTED, XTRUE);
                XDEBUG_LOW_REPORT_1(0u, "Reprotect monitored job 0x%lx", p_this->monitored_job_set.jobs[loop]);
            }
        }
        else if(action == E_RCC_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sending resolve notification");
            notify_type = E_XRCM_NOTIFY_CONFLICT_RESOLVED;
            notification_required = XTRUE;

            for(loop = 0; loop < p_this->monitored_job_set.num_jobs; loop++)
            {
                /* Unboosting the monitored job*/
                XDEBUG_LOW_REPORT_1(0u, "Unboosting and reprotecting monitored job 0x%lx", p_this->monitored_job_set.jobs[loop]);
                stat = RCM_FW_UTIL_UpdateJobBoolProp(p_this->monitored_job_set.jobs[loop], E_LIVE_PROP_IS_BOOSTED, XFALSE);
                XERR_OK_AB(stat);

                stat = RCM_FW_UTIL_UpdateJobBoolProp(p_this->monitored_job_set.jobs[loop], E_LIVE_PROP_IS_PROTECTED, XTRUE);
                XERR_OK_AB(stat);
            }
        }
        else
        {
            XDEBUG_ASSERT_ZERO("CONFLICT SITUATION ENDED must cause an action");
        }
    }
    else    /* conflict still exists */
    {
        XDEBUG_LOW_REPORT_0(0u, "There is still a conflict with monitored jobs");

        for(loop = 0; loop < p_this->monitored_job_set.num_jobs; loop++)
        {
            XDEBUG_LOW_REPORT_1(0u, "[0x%lx ]", p_this->monitored_job_set.jobs[loop]);
        }

        /**** initializations for both affecting and dependent views ****/
        views_list[0] = E_RCM_DEFAULT_VIEW_ID;
        views_list[1] = E_RCM_VIEW_RIC_JOBS_VIEW_ID;

        p_view_data_1[0] = XNULL;
        data_1.prop_handle = p_this->rec_job_prop_handle[current_use_handle];
        p_view_data_1[1] = &data_1;

        p_view_data_2[0] = XNULL;
        data_2.prop_handle = p_this->rec_job_prop_handle[other_use_handle];
        p_view_data_2[1] = &data_2;

        /**** Check if affecting view had been changed. ****/
        data_1.info_flag = F_REC_RIC_AFFECTING;
        data_2.info_flag = F_REC_RIC_AFFECTING;

        stat = RCM_FW_UTIL_IsViewsSame(views_list, p_view_data_1, 2, views_list, p_view_data_2, 2, &affecting_view_changed);
        XERR_OK_AB(stat);

        /**** Check if dependent view had been changed. ****/
        data_1.info_flag = F_REC_RIC_DEPENDENT;
        data_2.info_flag = F_REC_RIC_DEPENDENT;

        stat = RCM_FW_UTIL_IsViewsSame(views_list, p_view_data_1, 2, views_list, p_view_data_2, 2, &dependent_view_changed);
        XERR_OK_AB(stat);

        if(affecting_view_changed || dependent_view_changed)
        {
            XDEBUG_LOW_REPORT_2(0u,
                                "affecting - %s dependent - %s",
                                affecting_view_changed ? "changed" : "no change",
                                dependent_view_changed ? "changed" : "no change");

            /* dependent jobs or/and affecting view are updated */
            notify_type = E_XRCM_NOTIFY_CONFLICT_UPDATED;
            notification_required = XTRUE;
        }
    }       /* conflict still exists */

    if(notification_required && !suppress_msg)
    {
        stat = RCM_FW_UTIL_NotifyEpg(p_this->base_conflict.external_handle, E_XRCM_NOTIFY_CONFLICT_RESOLVED, gs_epg_client_id, &gs_rcc_dest_locator);
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_GetEPGInfo(_in_ ResCheckConf_t*    p_this)
/*!<
   \Description: Gets the decoder and id of the EPG and save the data in static
   global variables DestLocator and EpgClientId.

 ** Note that the function assumes a single EPG resolver **

        \Parameters:
 **\- void :
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
    XSTATUS     stat = X_OK;
    RCM_JOB*    p_monitored_job = 0;
    XULONG      epg_dest_id = 0;

    XDEBUG_DEFINE_FUNC(RCC_GetEPGInfo)
    /* Check if conflict already got the EPG client ID */
    if(gs_epg_client_id == XCLIENT_ILLEGAL_ID)
    {
        XRCM_RESOLVER_PARAMS_HANDLE Resolver_params;

        /* Get the destination of the monitored job. That is also the destination
		   of the EPG that will be notified of the conflict.
		   There must be a valid monitored job that is about to lose, otherwise we wouldn't
		        be sending a conflict notification to the EPG. */
        XDEBUG_ASSERT(p_this->monitored_job_set.num_jobs > 0);

        stat = JOBS_GetJobByHandle(p_this->monitored_job_set.jobs[0], &p_monitored_job);
        XERR_OK_AB(stat);

        /* Set file global DestLocator */
        stat = JOB_GetAssociatedDisplay(p_monitored_job, &gs_rcc_dest_locator);
        XERR_OK_AB(stat);

        /* Get EPG destination */
        stat = RCM_DEST_LOCATOR_ReadDestination(&gs_rcc_dest_locator, &epg_dest_id);
        XERR_OK_AB(stat);

        /* Set file globals EpgClientId and Resolver_params */
        stat = RCM_GetResolverByDestination(epg_dest_id, &gs_epg_client_id, &Resolver_params);
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RCC_IsResolved(_in_ CONFLICT*  p_conflict,
                               _out_ XBOOL*    p_is_resolved)
{
    ResCheckConf_t*     p_this = (ResCheckConf_t*) p_conflict;
    XDEBUG_DEFINE_FUNC(IsResolved)

    * p_is_resolved = (p_this->state == E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS) ? XFALSE : XTRUE;

    XDEBUG_LOW_REPORT_4(0u,
                        "Conflict external 0x%x internal 0x%x Current state = %d,  *p_is_resolved = %d",
                        p_conflict->external_handle,
                        p_conflict->internal_handle,
                        p_this->state,
                        *p_is_resolved);

    return X_OK;
}

PRVFUNC XSTATUS RCC_Destruct(_in_ CONFLICT*  p_conflict)
{
    ResCheckConf_t*     p_this = (ResCheckConf_t*) p_conflict;
    XSTATUS             stat = X_OK;
    JOB_PROP_INFO       job_prop_info;
    XUSHORT             loop = 0;

    XDEBUG_DEFINE_FUNC(RCC_Destruct)

    XDEBUG_LOW_REPORT_2(0u,
                                                         "Destroy external conf_handle 0x%x internal conf_handle 0x%x",
                                                         p_conflict->external_handle,
                                                         p_conflict->internal_handle);

    /* Release the use handles */
    job_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    job_prop_info.prop = E_REC_PROP_TUNER_CONF_DATA;

    job_prop_info.propItemHandle = p_this->rec_job_prop_handle[0];
    stat = JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);

    job_prop_info.propItemHandle = p_this->rec_job_prop_handle[1];
    stat = JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);

    for(loop = 0; loop < p_this->monitored_job_set.num_jobs; loop++)
    {
        RCM_JOB*    p_job;
        XBOOL       is_dummy = XFALSE;
        RCM_JOB_TYPE job_type;

        stat = JOBS_GetJobByHandle(p_this->monitored_job_set.jobs[loop], &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetType (p_job, &job_type);
        XERR_OK_AB(stat);

         if(job_type == E_RCM_JOB_TYPE_LIVE)
         {
        /* Check if live is dummy */
        stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
        XERR_OK_AB(stat);

        if(is_dummy == XTRUE)
        {
            /* In order to avoid calling CM_NOTIFY that will create a new conflict. */
            JOBS_DestroyJob(p_this->monitored_job_set.jobs[loop]);
            XERR_OK_AB(stat);
        }
    }
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
    return stat;
}

PRVFUNC XSTATUS RCC_CommitExternalResolution(_in_ CONFLICT*              p_conflict,
                                             _in_ XRCM_SESSION_HANDLE    session_handle,
                                             _in_ XBOOL                  only_if_resolved,
                                             _out_ XBOOL*                p_is_resolved)
{
    XSTATUS             stat = X_OK;
    ResCheckConf_t*     p_this = (ResCheckConf_t*) p_conflict;
    RESOLUTION*         p_resolution;
    XRCM_JOB_HANDLE     canceled_job;
    RCM_JOB*            p_job;
    RCM_JOB_TYPE        job_type;
    XBOOL               is_valid = XFALSE;
    int                 num_of_holders = 0;
    XRCM_JOB_HANDLE     tuner_holders[RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS];
    int                 i = 0;
    int                 resolution_index = 0;

    XDEBUG_DEFINE_FUNC(RCC_CommitExternalResolution)

    ENTER_NON_ENTRANT;

    /* Currently only is resolved is always false*/
    XDEBUG_ASSERT(!only_if_resolved);

    /* Initialize global resolution buffer */
    gs_rcc_resolution_set.num_of_jobs = 0;

    /* Get resolution from session */
    stat = SESSION_GetResolution(session_handle, &p_resolution);
    XERR_AB(stat == X_OK);

    /* Cancel jobs in the resolution */
    for(resolution_index = 0; resolution_index < p_resolution->num_items; ++resolution_index)
    {
        canceled_job = p_resolution->jobs_info_arr[resolution_index].job;

        stat = JOBS_GetJobByHandle(canceled_job, &p_job);

        if(stat != X_OK)
        {
            /* Assume job has already been deleted, so resolution is ignored, but conflict is considered resolved */
            XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Job 0x%lx no longer exists", canceled_job);

            XERR_RECOVER(stat);
            continue;   /* Advance to next job in resolution */
        }

        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);

        XDEBUG_LOW_REPORT_2(0u, "Canceled job 0x%lx of type 0x%ld ", canceled_job, job_type);

        switch(job_type)
        {
            case E_RCM_JOB_TYPE_LIVE:
                /* Set is_monitored_job_cancelled flag to true. */
                //p_this->is_monitored_job_cancelled = XTRUE;
                XDEBUG_LOW_REPORT_0(0u, "Set is_monitored_job_cancelled to XTRUE.");

                /* If user canceled live, then as far as he's concerned the conflict
			   is resolved (but needs to remain Open in order to detect resolution of conflict state). */
                XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
                p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_LIVE_CANCELLED, 0);
                XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

                break;

            case E_RCM_JOB_TYPE_RECORDING:
                /* Get recording jobs that hold a tuner. See definition of RCM_JOB_FAIL_REASON in rcm.h */
                stat = RCM_FW_UTIL_GetDeniedInfoJobs(tuner_holders, &num_of_holders);
                XERR_OK_AB(stat);

                /* assuming no order, remove canceled job of list*/
                for(i = 0; i < num_of_holders; ++i)
                {
                    if(tuner_holders[i] == canceled_job)
                    {
                        --num_of_holders;

                        /* Move the last job to the place of the canceled job. If the
					   job is the canceled job, there is no problem because the
					   num_of_holders has decreased by 1.*/
                        tuner_holders[i] = tuner_holders[num_of_holders];
                        break;
                    }
                }

                /* build resolution for recording job. */
                stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(canceled_job,
                                                                      E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_USER_CANCELLED,
                                                                      tuner_holders,
                                                                      num_of_holders,
                                                                      E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_WITH_USER,
                                                                      &gs_rcc_resolution_set.jobs_resolutions[gs_rcc_resolution_set.num_of_jobs],
                                                                      &is_valid);
                XERR_OK_AB(stat);

                /* Keep last resolution only if it is valid (if its not it will be overwritten
			   or will not be committed */
                if(is_valid == XTRUE)
                {
                    gs_rcc_resolution_set.num_of_jobs++;
                }
                break;

            default:
                XDEBUG_ASSERT_ZERO("Illegal job type");
                break;
        }
    }                   /* "for" loop over all jobs in resolution */

    stat = RCC_SetResolution(&gs_rcc_resolution_set);
    XERR_OK_AB(stat);

    /* If live was cancelled there is no need for updateInternal
	   p_this->state may changed in UpdateInternal */
    if(p_this->state == E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS)
    {
        stat = RCC_UpdateInternal((CONFLICT*) p_this, 0, XTRUE);
        XERR_OK_AB(stat);
    }

    XDEBUG_LOW_REPORT_1(0u, "p_this->state == %d", p_this->state);
    if(p_this->state == E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS)
    {
        *p_is_resolved = XFALSE;
    }
    else
    {
        *p_is_resolved = XTRUE;
    }

    /* Reset the resolution. */
    p_resolution->num_items = 0;

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    EXIT_NON_ENTRANT;

    return stat;
}

PRVFUNC XSTATUS RCC_QueryInit(_in_ CONFLICT*                  p_conflict,
                                   _in_ XRCM_QUERY_TYPE            type,
                                   _in_ XRCM_QUERY_PARAMETERS*     query_parameters,
                                   _in_ XRCM_SESSION_HANDLE        session_handle,
                                   _in_ XRCM_QUERY_HANDLE          query_handle)
{
	XDEBUG_DEFINE_FUNC(RCC_QueryInit)

	XSTATUS stat = X_OK;
	XSTATUS 					itr_stat	= X_ERROR;
	XSTATUS 					ref_stat	= X_ERROR;
	/* OBC reference */
	ResCheckConf_t				*p_this = (ResCheckConf_t *) p_conflict;
	QUERY_INIT_DATA 			qdata;
	VIEW_REFERENCE				*p_view_ref = XNULL;
	RIC_VIEW_DATA				data;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG) session_handle;

	/* Initialize query data fields with default values that are common to most conflict queries.
	   Specific queries may override these values */
	qdata.set.type		= E_QUERY_SET_TYPE_UNDEF;
	qdata.data_size 	= 0;
	qdata.filterFunc	= XNULL;
	qdata.p_data		= XNULL;

	switch (type)
	{
	case E_XRCM_QUERY_TYPE_MONITORING_AFFECTING:
	{
		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		data.prop_handle	= p_this->rec_job_prop_handle[p_this->current_use_handle];
		data.info_flag		= F_REC_RIC_AFFECTING;

		p_this->p_affecting_jobs_view_ref = p_view_ref;
		p_this->open_views				|= F_OPEN_VIEW_AFFECTING_JOBS;

		stat = OBC_View_Enable(p_view_ref->view, p_this->obc, XNULL, &data);
		XERR_OK_AB(stat);

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);
	}
	break;

	case E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT:
	{
		XRCM_JOB_HANDLE monitored_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		data.prop_handle							= p_this->rec_job_prop_handle[p_this->current_use_handle];
		data.info_flag								= F_REC_RIC_DEPENDENT;
		p_this->p_dependent_jobs_view_ref 			= p_view_ref;
		p_this->open_views							|= F_OPEN_VIEW_DEPENDENT_JOBS;

		stat = OBC_View_Enable(p_view_ref->view, p_this->obc, XNULL, &data);
		XERR_OK_AB(stat);

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);

		if (query_parameters != XNULL)
		{
			monitored_job_handle = query_parameters->params.tuner_imm_param.job_handle;
		}

		if (monitored_job_handle != XRCM_JOB_HANDLE_ILLEGAL)
		{
			/* Set the query additional filter */
			qdata.filterFunc	= RIC_IsDependantWithMonitoredLive;
			qdata.p_data		= &monitored_job_handle;
			qdata.data_size 	= sizeof(monitored_job_handle);
		}
	}
	break;

	case E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS:
	{
		p_this->tune_option_jobs.handles_arr	= p_this->tune_option_buff;
		p_this->tune_option_jobs.size 			= 0;
		stat									= RCC_GetRecommendedTuneOptions(p_this, &p_this->tune_option_jobs);

		/* Set query data */
		qdata.set.type			= E_QUERY_SET_TYPE_LIST;
		qdata.set.src.p_list	= &p_this->tune_option_jobs;
	}
	break;

	case E_XRCM_QUERY_TYPE_MONITORING_MONITORED:
	{
		p_this->query_handle = query_handle;
	}
	break;

	case E_XRCM_QUERY_TYPE_INITIATING_JOBS:
	{
		/* The initiating jobs query derived from the affecting jobs,
		   and filters out affecting jobs that are logically holding a tuner.
		   Jobs that are releasing a tuner may be considered as the initiating jobs, for example:
		   |----------- L + R1
		   |---- R2
		   30 seconds before R2 enters body user changes the channel to a 3rd channel.
		   In case of E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD the channel change is successful
		   and R2 is stopped. Immediately after the channel change RCM will notify the EPG of
		   a tuner immediate conflict, while R2 might still be in the middle of releasing
		   its tuner.
		 */
		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		data.prop_handle						= p_this->rec_job_prop_handle[p_this->current_use_handle];
		data.info_flag							= F_REC_RIC_AFFECTING;
		p_this->p_affecting_jobs_view_ref  		= p_view_ref;
		p_this->open_views				   		|= F_OPEN_VIEW_AFFECTING_JOBS;

		stat = OBC_View_Enable(p_view_ref->view, p_this->obc, XNULL, &data);
		XERR_OK_AB(stat);

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);

		/* Set the query additional filter */
		qdata.filterFunc = RIC_IsNotLogicallyHoldingTuner;
	}
	break;

	case E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE:
	{
		XRCM_JOB_HANDLE monitored_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

		ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ACTIVE_RECORDINGS_ID, &p_view_ref);
		XERR_OK_AB(ref_stat);

		p_this->p_active_recordings_view_ref	= p_view_ref;
		p_this->open_views						|= F_OPEN_VIEW_ACTIVE_RECORDINGS;

		/* Set the query iterator with the relevant view.  */
		qdata.set.type	= E_QUERY_SET_TYPE_ITR;
		itr_stat		= OBC_View_GetIterator(p_this->obc, p_view_ref->view, &qdata.set.src.itr);
		XERR_OK_AB(itr_stat);

		if (query_parameters != XNULL)
		{
			monitored_job_handle = query_parameters->params.tuner_imm_param.job_handle;
		}
		else
		{
			if (p_this->monitored_job_set.num_jobs > 0)
			{
				monitored_job_handle = p_this->monitored_job_set.jobs[0];
			}
		}

		if (monitored_job_handle != XRCM_JOB_HANDLE_ILLEGAL)
		{
			/* Set the query additional filter */
			qdata.filterFunc	= RIC_IsActiveRecSharingWithMonitoredLive;
			qdata.p_data		= &monitored_job_handle;
			qdata.data_size 	= sizeof(monitored_job_handle);
		}
	}
	break;

	default:
		XDEBUG_ASSERT_ZERO("Illegal query type");
	}

	/* Set the fields of qdata */
	if (type != E_XRCM_QUERY_TYPE_MONITORING_MONITORED)
	{
		/* Assert query data is valid */
		XDEBUG_ASSERT(qdata.set.type != E_QUERY_SET_TYPE_UNDEF);

		/* Set new data */
		stat = QUERY_SetData(query_handle, &qdata);
		XERR_AB(stat == X_OK);
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

	return stat;
}

PRVFUNC XSTATUS RCC_QueryTerm(_in_ CONFLICT*          p_conflict,
                                    _in_ XRCM_QUERY_HANDLE  query_handle)
{
	XDEBUG_DEFINE_FUNC(RCC_QueryTerm)

    XSTATUS         stat = X_OK;

    ResCheckConf_t*   p_this = (ResCheckConf_t *) p_conflict;

	/* Closed query's data */
	QUERY_INIT_DATA query_data;
	XULONG			invert_flag = 0;
	VIEW_REFERENCE	*p_view_ref = XNULL;
	OBC_VIEW		view		= XNULL;

    /* If the query is about the monitored job, the termination is simple.*/
    if(query_handle == p_this->query_handle)
    {
        p_this->query_handle = XRCM_QUERY_HANDLE_ILLEGAL;
        return X_OK;
    }

	/* Close query iterator */
	stat = QUERY_GetData(query_handle, &query_data);
	XERR_AB(stat == X_OK);

	if (query_data.set.type == E_QUERY_SET_TYPE_ITR)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Iterator 0x%x", query_data.set.src.itr);

		/* Release the iterator that was opened in QueryInit function. */
		stat = OBC_View_ReleaseIterator(query_data.set.src.itr);
		XERR_AB(stat == X_OK);

		/* Find which view and view reference should be released.

		   IMPORTANT: The code is incompatible with opening queries concurrently.
		   There's no indication which views were opened for the query.
		   Closing the query closes the first open view it finds.

		 */
		if (p_this->open_views & F_OPEN_VIEW_AFFECTING_JOBS)
		{
			p_view_ref	= p_this->p_affecting_jobs_view_ref;
			view		= p_this->p_affecting_jobs_view_ref->view;
			invert_flag = (XULONG) ~F_OPEN_VIEW_AFFECTING_JOBS;
		}
		else if (p_this->open_views & F_OPEN_VIEW_DEPENDENT_JOBS)
		{
			p_view_ref	= p_this->p_dependent_jobs_view_ref;
			view		= p_this->p_dependent_jobs_view_ref->view;
			invert_flag = (XULONG) ~F_OPEN_VIEW_DEPENDENT_JOBS;
		}
		else if (p_this->open_views & F_OPEN_VIEW_ACTIVE_RECORDINGS)
		{
			p_view_ref	= p_this->p_active_recordings_view_ref;
			invert_flag = (XULONG) ~F_OPEN_VIEW_ACTIVE_RECORDINGS;
		}

		/* Disable the view if it is not NULL.
		   The "sharing with live" view is a shared view and should not be disabled,
		   in which case 'view' field will be null */
		if (view != NULL)
		{
			stat = OBC_View_Disable(view);
			XERR_OK_AB(stat);
		}

		/* Turn off the bit that indicates that a view is opened. */
		if (invert_flag != 0)
		{
			p_this->open_views &= invert_flag;
		}

		/* Release the view reference. */
		stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS RCC_QueryGetNextJobs(_in_ CONFLICT*              p_conflict,
                                              _in_ XRCM_SESSION_HANDLE    session_handle,
                                              _in_ XRCM_QUERY_HANDLE      query_handle,
                                              _in_out_ XRCM_JOB_SET*      p_jobs)
{
    XSTATUS         stat = X_OK;
    ResCheckConf_t*   p_this = (ResCheckConf_t*) p_conflict;
    XUSHORT         loop;

    XDEBUG_DEFINE_FUNC(RCC_QueryGetNextJobs)

    if(p_this->query_handle == query_handle)
    {
        XDEBUG_ASSERT(p_jobs);
        XDEBUG_ASSERT(p_jobs->p_jobs);
        XDEBUG_ASSERT(p_jobs->max_jobs > 0);

        p_jobs->is_all = XTRUE;
        p_jobs->actual_num_jobs = 0;

        for(loop = 0; loop < p_this->monitored_job_set.num_jobs; loop++)
        {
            p_jobs->p_jobs[loop] = p_this->monitored_job_set.jobs[loop];
            p_jobs->actual_num_jobs++;
        }
    }
    else
    {
        stat = CONF_COMMON_QueryGetNextJobs(p_conflict, session_handle, query_handle, p_jobs);
    }

    return stat;
}

PRVFUNC XSTATUS RCC_SetResolution(_in_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*     p_resolution_set)
{

    XSTATUS         stat = X_OK;
    XSTATUS         blind_assign_stat = X_OK;
    int             i = 0;
    JOB_UPDATE_INFO update_info;
    RCM_JOB_TYPE    job_type = E_RCM_JOB_TYPE_UNDEF;
    RCM_JOB*        p_job = 0;

    XDEBUG_DEFINE_FUNC(RCC_SetResolution)

    for(i = 0; i < p_resolution_set->num_of_jobs; ++i)
    {
        /* Commit each resolution.*/
        stat = RM_CommitResolution(&p_resolution_set->jobs_resolutions[i]);
        XERR_OK_AB(stat);

        stat = JOBS_GetJobByHandle(p_resolution_set->jobs_resolutions[i].instruction.job, &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);

        /* Loser live job has some special updates. */
        if(job_type == E_RCM_JOB_TYPE_LIVE)
        {
            /* If the live is a conflict loser. */
            if((p_resolution_set->jobs_resolutions[i].commit_options & F_RM_COMMIT_RESOLUTION_FLAGS_CONFLICT_WINNER) == 0)
            {
                /* set loser flag on job */
                update_info.type = E_JOB_UPDATE_TYPE_SET_PROPERTY;
                update_info.info.prop_info.prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
                update_info.info.prop_info.prop_info.prop = E_LIVE_PROP_IS_CONF_LOSER;
                update_info.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
                update_info.info.prop_info.prop_value.value.boolVal = XTRUE;

                stat = JOBS_UpdateJob(p_resolution_set->jobs_resolutions[i].instruction.job, &update_info, 0);
                XERR_OK_AB(stat);
            }
        }
    }

    /*Complete the resolution. RM_CompleteResolution refers to the job's client
	        that is existed in the resolution buffer.
	        (The client is the client of the original job) */
    /* Disable blind assignment as RM_CompleteResolution checks
	        assignment feasibility before sending retry notifications */
    blind_assign_stat = DISK_DisableBlindAssignment();

    stat = RM_CompleteResolution();
    XERR_OK_AB(stat);

    if(blind_assign_stat == X_OK)
    {
        /* Reinstate blind assignment if it was previously set */
        blind_assign_stat = DISK_EnableBlindAssignment();
        stat = blind_assign_stat;
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
    return stat;
}

PRVFUNC XSTATUS RCC_Construct(_in_ CONFLICT*                          p_conflict,
                              _in_out_ CONFLICT_CONSTRUCTION_INFO*    p_info)
{
    XSTATUS             stat = X_OK;
    XBOOL               is_info_relevant;
    XBOOL               is_job_conflicted;
    XSTATUS             disable_disk_stat = X_ERROR;
    ResCheckConf_t*     p_this = (ResCheckConf_t*) p_conflict;

	XDEBUG_DEFINE_FUNC(RCC_Construct)

    RCC_InitConflictInfo(p_this, p_info);

    RCC_INTL_IsInfoRelevant(p_this, p_info, &is_info_relevant);

    if(!is_info_relevant)
    {
        XDEBUG_HIGH_REPORT_1(0u, "conf_handle = 0x%x is closed irrelevant reason", p_this->base_conflict.internal_handle);

        p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_NO_CONFLICT, 0);

        return X_OK;
    }

    p_this->external_info.additional_info = p_info->construction_info.external_info.p_info->additional_info;
    p_this->external_info.conflict_type = p_info->construction_info.external_info.p_info->conflict_type;
    p_this->external_info.specific_info = p_info->construction_info.external_info.p_info->specific_info;

    disable_disk_stat = DISK_EnableBlindAssignment();
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "conf_handle = 0x%x", p_this->base_conflict.internal_handle);

    stat = RCC_GetConflictHandle(p_this, p_info, &is_job_conflicted);
    XERR_OK_AB(stat);

    if(XTRUE == is_job_conflicted)
    {
        XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
        p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_CONFLICT_DETECTED, 0);
        XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
        p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_NO_CONFLICT, 0);
        XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
    }

    if(disable_disk_stat == X_OK)
    {
        DISK_DisableBlindAssignment();
    }

    XDEBUG_EXIT_POINT;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_GetConflictHandle(_in_ ResCheckConf_t*                p_this,
                                      _in_ CONFLICT_CONSTRUCTION_INFO*    p_info,
                                      _out_ XBOOL*                        p_is_conflicted)
{
    XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(RCC_GetConflictHandle)

    * p_is_conflicted = XFALSE;

    switch(p_this->external_info.conflict_type)
    {
        case E_XRCM_TYPE_TUNER_IMMEDIATE:
            /* channel change scenario, check conflict on monitored live */
            stat = RCC_CheckLiveConflictHandle(p_this, p_info, p_is_conflicted);
            XERR_OK_AB(stat);
            break;

        case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
            /* CQ 92783 - check conflict for child event recording */
            stat = RCC_CheckRecordingImmConflict(p_this, p_info, p_is_conflicted);
            XERR_OK_AB(stat);
            break;

        default:
            break;
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s %d", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_CheckLiveConflictHandle(_in_ ResCheckConf_t*                    p_this,
                                            _in_out_ CONFLICT_CONSTRUCTION_INFO*    p_info,
                                            _out_ XBOOL*                            p_is_conflicted)
{
    XSTATUS                     stat = X_OK;
    static LIVE_CONFLICT_INFO*  p_monitored_params;
    XRCM_JOB_HANDLE             dummy_handle;
    XULONG                      strategy;
    XRCM_STRATEGY_VAL           conflict_strategy;
    LiveJobInfo live_info;

    XDEBUG_DEFINE_FUNC(RCC_CheckLiveConflictHandle)

    p_monitored_params = &p_info->construction_info.external_info.p_info->specific_info.live_info;

    strategy = p_monitored_params->strategy;

    /* Job which is not monitored doesn't create a conflict,
	    also force tune live doesn't return a conflict */
    if((!(strategy & F_XPVR_LIVE_STRATEGY_MONITOR)) || (strategy & F_XPVR_LIVE_STRATEGY_FORCE_TUNE))
    {
        XDEBUG_HIGH_REPORT_1(0u, "CQ 80932: ignore for force tune? %d", (strategy & F_XPVR_LIVE_STRATEGY_FORCE_TUNE));
        *p_is_conflicted = XFALSE;
        return X_OK;
    }

    conflict_strategy = p_info->construction_info.external_info.p_info->conflict_strategy;

    stat = RCC_GetMonitoredJobsForFF(p_this, &p_monitored_params->dest, &p_this->monitored_job_set);
    XERR_OK_AB(stat);

    stat = RCC_CreateDummyLiveJob(p_monitored_params, &dummy_handle);
    XERR_OK_AB(stat);

    LIVE_JOB_GetPropValues (dummy_handle, &live_info);

    stat = XMW_LOCATOR_Copy(&p_this->dummy_job_decoder_id_locator, &p_monitored_params->dest);
    XERR_OK_AB(stat);

    /* Save the handle of the dummy monitored job in the conflict.*/
    /* must be set before CanShareWithCurrentRecording check, so it will be destroyed if also
	 * if there is no conflict (CQ 91295) */
    p_this->monitored_job_set.jobs[p_this->monitored_job_set.num_jobs] = dummy_handle;
    p_this->monitored_job_set.num_jobs++;

    /* Mark the new job as dummy monitored.*/
    stat = RCM_FW_UTIL_UpdateJobBoolProp(dummy_handle, E_LIVE_PROP_DUMMY_MONITORED, XTRUE);
    XERR_OK_AB(stat);

    /* If the STB is recording now the same service as the desired new live, there is no conflict. resolve cq90500*/
    if(conflict_strategy != E_XRCM_STRATEGY_VAL_CHECK_AHEAD_DONT_IGNORE_CONFLICT_WHEN_RECORDING_ON_SAME_SERVICE)
    {
        XBOOL   is_same_service = XFALSE;

        stat = RCC_CanShareWithCurrentRecording(dummy_handle, &is_same_service);
        XERR_OK_AB(stat);

        if(is_same_service == XTRUE)
        {
            return X_OK;
        }
    }

    /* Set NOT_ASSIGNED prop to false so when its clone job (in the child OBC)
	   will be assigned the protected flag won't be set.*/
    stat = RCM_FW_UTIL_UpdateJobBoolProp(dummy_handle, E_LIVE_PROP_NOT_ASSIGNED, XFALSE);
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "Dummy monitored job 0x%lx should participate in FF algorithm", dummy_handle);

     LIVE_JOB_GetPropValues (dummy_handle, &live_info);

		stat = RIC_RunFastForwardAlgorithm(&p_this->monitored_job_set,
											p_this->rec_job_prop_handle[p_this->current_use_handle],
											p_this->obc,
											XTRUE,
											&p_this->dummy_job_decoder_id_locator,
                                        ((E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD == conflict_strategy) ? 0 : (FF_TIME_PERIOD + FF_MARGIN)),
											p_is_conflicted);
        XERR_OK_AB(stat);


    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s %d", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_CreateDummyLiveJob(_in_ LIVE_CONFLICT_INFO*    p_info,
                                       _out_ XRCM_JOB_HANDLE*      p_handle)
/*!<
        \Description: Builds JOB_PARAMS struct for live job.
        \Parameters:
   \- p_info : Information about the new live job.
   \- p_handle : Handle og the new dummmy live job.
                \Returns: X_OK when no problems occur, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{
    XSTATUS                 stat = X_OK;
    RCM_JOB_PARAMS_HANDLE   pbag_handle = RCM_JOB_PARAMS_HANDLE_ILLEGAL;
    RCM_CLIENT_HANDLE       RcmClientHandle;

    XDEBUG_DEFINE_FUNC(RCC_CreateDummyLiveJob)

    RcmClientHandle = RCM_FW_UTIL_GetDefRcmClientHandle();

    /* create job using pbag */
    stat = RCM_CreateJobParams(&pbag_handle);
    XERR_OK_AB(stat);

    stat = RCM_SetJobType(pbag_handle, E_RCM_JOB_TYPE_LIVE);
    XERR_OK_AB(stat);

    stat = RCM_SetJobClientHandle(pbag_handle, RcmClientHandle);
    XERR_OK_AB(stat);

    stat = RCM_SetJobSourceLocator(pbag_handle, &p_info->src);
    XERR_OK_AB(stat);

    stat = RCM_SetJobDestLocator(pbag_handle, &p_info->dest);
    XERR_OK_AB(stat);

    stat = RCM_SetJobPriorityBefore(pbag_handle, p_info->priority);
    XERR_OK_AB(stat);

    stat = RCM_SetJobStrategy(pbag_handle, (p_info->strategy | DUMMY_LIVE_STRATEGY));
    XERR_OK_AB(stat);

    stat = RCM_SetHostId(pbag_handle, RCM_SINGLE_HOST);
    XERR_OK_AB(stat);

    stat = RCM_SetJobSpecificTuner(pbag_handle, p_info->specific_physical_tuner);
    XERR_OK_AB(stat);

    stat = RCM_SetFrontEndType(pbag_handle, p_info->frontend_type);
    XERR_OK_AB(stat);

    /* Call JOBS_CreateJob instead of RCM_CreateJob to avoid creation of a new
	   conflict. */
    stat = JOBS_CreateJob(pbag_handle, RcmClientHandle, p_handle);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;

	if ( pbag_handle != RCM_JOB_PARAMS_HANDLE_ILLEGAL )
	{
		RCM_ReleaseJobParams(pbag_handle);
	}

    return stat;
}

PRVFUNC XSTATUS RCC_GetMonitoredJobsForFF(_in_ ResCheckConf_t*        p_this,
                                          _in_ XLOCATOR*              decoder_locator,
                                          _out_ MONITORED_JOB_SET*    p_protected_job_set)
/*!<
   \Description: Finds monitored jobs which are relevent for conflict-checking:
        - a monitored and protected job
        - a monitored force tune job (used whenever svl is re-build)
        If there is no such job in the system returns XRCM_JOB_HANDLE_ILLEGAL.
        If there is more than one such job, returns the first found.
        NOTE: currently there can only be one monitored and protected job.
        Terminated lives and dummy jobs are not considered as relevant protected.
        \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_protected_job_set : The monitored & protected job if it was found.
                        XRCM_JOB_HANDLE_ILLEGAL if no such job in the system.
   \- p_forceTune_job : The force tune strategy job if it was found.
                        XRCM_JOB_HANDLE_ILLEGAL if no such job in the system.
        \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{

    XSTATUS                 stat = X_OK;
    RCM_JOB_PROPERTY_VALUE  job_prop_val;
    RCM_JOB*                p_job = 0;
    XRCM_JOB_HANDLE         monitored_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
    OBC_READ_ITERATOR       itr = XNULL;
    int                     num_returned = 0;
    XBOOL                   is_dirty = XFALSE;
    XBOOL                   is_protected = XFALSE;
    XBOOL                   is_terminated = XFALSE;
    XBOOL                   is_dummy = XFALSE;
    IteratorToken_t         iterator_token = { 0 };
    RCM_JOB_TYPE            job_type;

    XDEBUG_DEFINE_FUNC(RCC_GetMonitoredJobsForFF)
    /* Safe init*/
    p_protected_job_set->num_jobs = 0;

    stat = RCM_FW_UTIL_GetIteratorForView(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, XFALSE, 0, &itr, &iterator_token);
    XERR_OK_AB(stat);

    do
    {
        stat = OBC_Iterator_GetNext(itr, 1, &monitored_job_hndl, &num_returned, &is_dirty);
        XERR_OK_AB(stat);

        if(num_returned == 0)
        {
            continue;
        }

        stat = JOBS_GetJobByHandle(monitored_job_hndl, &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetType (p_job, &job_type);
        XERR_OK_AB(stat);

        switch(job_type)
        {
            case E_RCM_JOB_TYPE_LIVE:
            {
               /* Get protected information. */
               stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_PROTECTED, PROP_USE_ILLEGAL, &is_protected);
               XERR_OK_AB(stat);

               if(!is_protected)
               {
                  break;
               }

               /* Check if live is terminated */
               stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &is_terminated);
               XERR_OK_AB(stat);

               if(is_terminated)
               {
                  break;
               }

               /* Check if live is dummy */
               stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
               XERR_OK_AB(stat);

               if(is_dummy)
               {
                  break;
               }

               /* Get strategy information. */
               stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &job_prop_val);
               XERR_OK_AB(stat);

               if((job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR) == 0)
               {
                  break;
               }

               {
                  XLOCATOR    current_job_locator;
                  XBOOL       isSame = XTRUE;

                  stat = JOB_GetAssociatedDisplay(p_job, &current_job_locator);
                  XERR_GO(stat == X_OK);

                  stat = XMW_LOCATOR_IsSame(&current_job_locator, decoder_locator, &isSame);
                  XERR_GO(stat == X_OK);

                  if(isSame == XFALSE)
                  {
                     p_protected_job_set->jobs[p_protected_job_set->num_jobs] = monitored_job_hndl;
                     p_protected_job_set->num_jobs++;
                  }
               }
            }
               break;

#if defined (XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_LIVE_STREAMING)
            case E_RCM_JOB_TYPE_STREAMING:
            {
               RCM_STREAMING_TYPE  streaming_type = E_RCM_STREAMING_TYPE_UNDEF;

               stat = RCM_FW_UTIL_GetUI32Property(p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, (XULONG*)&streaming_type);
               XERR_OK_AB(stat);

               if(streaming_type == E_RCM_STREAMING_TYPE_RAW_LIVE||
               streaming_type == E_RCM_STREAMING_TYPE_ENCODED_LIVE)
               {
               p_protected_job_set->jobs[p_protected_job_set->num_jobs] = monitored_job_hndl;
               p_protected_job_set->num_jobs++;
               }
            }
               break;
#endif
            default:
               break;
        }

    } while(num_returned > 0);

    XDEBUG_EXIT_POINT;

    RCM_FW_UTIL_CloseIterator(&iterator_token, itr);

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

/*---------------------------------------------------------------------------*\
   Description: This function checks whether a booked recording can receive a
   tuner or whether it creates a conflict with a higher priority jobs.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_CheckRecordingImmConflict(_in_ ResCheckConf_t*                p_this,
                                              _in_ CONFLICT_CONSTRUCTION_INFO*    p_info,
                                              _out_ XBOOL*                        p_is_conflicted)
{

    XSTATUS                         stat = X_OK;
    XRCM_JOB_HANDLE                 booked_handle;
    XRCM_JOB_HANDLE                 cloned_handle;
    EXTENDED_CONFLICT_INFO          extended_info;
    JOB_UPDATE_INFO                 updateInfo;
    RCM_ASSIGNMENT_REQUEST_STATUS   assign_result;

    XDEBUG_DEFINE_FUNC(CheckRecordingImmConflict)
    /* find the recording to be checked for tuner */
    stat = RCM_PROJ_FindJobByProgID(p_info->construction_info.external_info.p_info->specific_info.cat_item_info.program_id, &booked_handle);
    XERR_OK_AB(stat);

    if(booked_handle == XRCM_JOB_HANDLE_ILLEGAL)
    {
        /* error, return no conflict */
        XDEBUG_LOW_REPORT_0(0u, "error: booked job not found");
        *p_is_conflicted = XFALSE;
        return X_OK;
    }

    /* set monitored prop */
    XDEBUG_LOW_REPORT_1(0u, "set 0x%lx monitored", booked_handle);
    stat = RCM_FW_UTIL_UpdateJobBoolProp(booked_handle, E_REC_PROP_IS_MONITORED, XTRUE);
    XERR_OK_AB(stat);

    stat = RCC_OpenNewContext(E_RCM_VIEW_JOBS_IN_IMM_REC_CONFLICT_ID, (void*) &booked_handle);
    XERR_OK_AB(stat);

    stat = JOBS_GetJobClonedChild(booked_handle, &cloned_handle);
    XERR_OK_AB(stat);

    updateInfo.type = E_JOB_UPDATE_TYPE_SET_PROPERTY;
    updateInfo.info.prop_info.prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    updateInfo.info.prop_info.prop_info.prop = E_REC_PROP_RECORD_STATE;
    updateInfo.info.prop_info.prop_info.propItemHandle = PROP_USE_ILLEGAL;
    updateInfo.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_UCHAR;
    updateInfo.info.prop_info.prop_value.value.ucharVal = E_RECORD_STATE_BODY;

    stat = JOBS_UpdateJob(cloned_handle, &updateInfo, 0);
    XERR_OK_GO(stat);

    /* try assigning the cloned job */
    updateInfo.type = E_JOB_UPDATE_TYPE_EVENT;
    updateInfo.info.event_info.event = E_JOB_EVENT_ASSIGN_START;
    stat = JOBS_UpdateJob(cloned_handle, &updateInfo, 0);
    XERR_OK_AB(stat);

    stat = RM_AssignJobResources(cloned_handle, &extended_info);
    XERR_OK_AB(stat);
    XDEBUG_LOW_REPORT_1(0u, "result %d", extended_info.rm_info.type);

    updateInfo.info.event_info.event = E_JOB_EVENT_ASSIGN_END;
    stat = JOBS_UpdateJob(cloned_handle, &updateInfo, 0);
    XERR_OK_AB(stat);

    stat = JOBS_GetAssignmentResult(cloned_handle, &assign_result);
    XERR_OK_AB(stat);
    XDEBUG_LOW_REPORT_1(0u, "assign result %d", assign_result);

    if(extended_info.rm_info.type == E_RM_CONF_INFO_TYPE_UNDEF)
    {
        /* no conflict */
        *p_is_conflicted = XFALSE;
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u, "requested recording can not win");
        *p_is_conflicted = XTRUE;
    }

    stat = RCM_CONTEXT_Close();
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;

    /* set monitored prop to false*/
    XDEBUG_LOW_REPORT_1(0u, "set 0x%lx monitored prop XFALSE", booked_handle);
    stat = RCM_FW_UTIL_UpdateJobBoolProp(booked_handle, E_REC_PROP_IS_MONITORED, XFALSE);
    XERR_OK_AB(stat);

    /* init static resolution data */
    gs_rcc_resolution_set.num_of_jobs = 0;

    XDEBUG_HIGH_REPORT_1(0u, "%s %d", ((stat == X_OK) ? "succeeded" : "failed"));
    return stat;
}

PRVFUNC XSTATUS RCC_INTL_IsInfoRelevant(ResCheckConf_t*                 res_imm_conf,
                                        CONFLICT_CONSTRUCTION_INFO*     p_info,
                                        XBOOL*                          p_is_info_relevant)
{
    XSTATUS stat = XSTATUS_OK;
    XDEBUG_DEFINE_FUNC(RCC_INTL_IsInfoRelevant)

    * p_is_info_relevant = XFALSE;

    if(p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL)
    {
        switch(p_info->construction_info.external_info.p_info->conflict_type)
        {
            case E_XRCM_TYPE_TUNER_IMMEDIATE:
                {
                    if(!(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_PROMISED_LIVE_SAFETY)))
                    {
                        *p_is_info_relevant = XTRUE;
                    }
                }
                break;

            case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
                {
                    *p_is_info_relevant = XTRUE;
                }
                break;

            default:
                break;
        }
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_CanShareWithCurrentRecording(_in_ XRCM_JOB_HANDLE    job_handle,
                                                 _out_ XBOOL*            p_can_share)
/*!<
   \Description: Checks if the given job can share tuner with current recordings
   in the system.
   \Parameters:
   \- job_handle : The given job to be checked.
   \- p_can_share : True if the given job can share tuner with current
   recordings in the system, otherwise false.
   \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{
    XSTATUS             stat = X_OK;
    OBC                 obc = XNULL;
    VIEW_REFERENCE*     p_view_ref = 0;
    OBC_READ_ITERATOR   itr = XNULL;
    XRCM_JOB_HANDLE     current_job = XRCM_JOB_HANDLE_ILLEGAL;
    int                 num_returned = 1;
    XBOOL               is_dirty;

    XDEBUG_DEFINE_FUNC(CanShareWithCurrentRecording)
    /* safe init*/
    * p_can_share = XFALSE;

    /* Get view reference */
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
            stat = TUNER_INSTANCE_CanShareInstance(job_handle, current_job, p_can_share);
            XERR_OK_AB(stat);

            if(*p_can_share == XTRUE)
            {
                XDEBUG_LOW_REPORT_2(0u, "Job 0x%lx can share with current recording 0x%lx", job_handle, current_job);
                break;
            }
        }
    } while((num_returned > 0) && (is_dirty == XFALSE));

    if(itr != XNULL)
    {
        OBC_View_ReleaseIterator(itr);
    }

    if(p_view_ref != XNULL)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RCC_InitConflictInfo(_in_ ResCheckConf_t*                p_this,
                                     _in_ CONFLICT_CONSTRUCTION_INFO*    p_info)
{
    XSTATUS         stat = X_OK;
    JOB_PROP_INFO   job_prop_info;

    XDEBUG_DEFINE_FUNC(RCC_InitConflictInfo)

    p_this->state = E_RCC_TUNER_CONF_STATE_UNDEF;

    p_this->monitored_job_set.num_jobs = 0;

	/* Set the obc data field.*/
	stat = RCM_CONTEXT_GetCurrentOBC(&p_this->obc);
	XERR_OK_AB(stat);

    /* Set the use handles for E_REC_PROP_TUNER_CONF_DATA property.*/
    job_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    job_prop_info.prop = E_REC_PROP_TUNER_CONF_DATA;

    stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);
    p_this->rec_job_prop_handle[0] = job_prop_info.propItemHandle;

    stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);
    p_this->rec_job_prop_handle[1] = job_prop_info.propItemHandle;

    /* set the selector variable to 0.*/
    p_this->current_use_handle = 0;

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RCC_GetInfo(_in_ CONFLICT*          p_conflict,
                            _out_ CONFLICT_INFO*    p_info)
{
    ResCheckConf_t*     p_this = (ResCheckConf_t*) p_conflict;

    *p_info = p_this->external_info;

    return X_OK;
}

PRVFUNC XSTATUS RCC_GetStringInfo(_in_ CONFLICT*  p_conflict,
                                  _out_ char*     p_string_info)
{
    sprintf(p_string_info, "id: 0x%lx(RCC) | sollicited: %d | %d cycles", p_conflict->external_handle, XTRUE, (p_conflict->num_of_cycles)++);

    return X_OK;
}

PRVFUNC XSTATUS RCC_GetResolutionBuffer(_in_ CONFLICT*      p_conflict,
                                        _out_ RESOLUTION*   p_resolution)
{
    XSTATUS             stat = X_OK;
    ResCheckConf_t*     p_this = (ResCheckConf_t*) p_conflict;
    int                 slot = 0;

    XDEBUG_DEFINE_FUNC(RCC_GetResolutionBuffer)
    /* search a free resolution buffer */
    while(p_this->resolutions_buffer[slot].is_occupied && slot < MAX_CONF_SESSIONS)
    {
        slot++;
    }

    /* found a free buffer */
    if(slot < MAX_CONF_SESSIONS)
    {
        p_this->resolutions_buffer[slot].is_occupied = XTRUE;
        p_resolution->index = slot;
        p_resolution->jobs_info_arr = p_this->resolutions_buffer[slot].buffer;
        p_resolution->size = MAX_JOBS_IN_RIC_RESOLUTION;
        p_resolution->num_items = 0;
    }
    else
    {
        /* no free buffer */
        XDEBUG_ASSERT_ZERO("no free resolution");
    }

    return stat;
}

PRVFUNC XSTATUS RCC_ReleaseResolutionBuffer(_in_ CONFLICT*      p_conflict,
                                            _out_ RESOLUTION*   p_resolution)
{
    XSTATUS             stat = X_OK;
    ResCheckConf_t*     p_this = (ResCheckConf_t*) p_conflict;

    XDEBUG_DEFINE_FUNC(ReleaseResolutionBuffer)

    if(p_resolution->index < 0 || p_resolution->index >= MAX_CONF_SESSIONS)
    {
        XDEBUG_ASSERT_ZERO("illegal resolution index");
    }

    p_this->resolutions_buffer[p_resolution->index].is_occupied = XFALSE;

    XDEBUG_HIGH_REPORT_0(0u, "\n");
    return stat;
}

PRVFUNC XSTATUS RCC_ReleaseHandle(_in_ CONFLICT*  p_conflict,
                                  _in_ XCLIENT_ID client,
                                  _out_ XBOOL*    p_unregister)
{
    XSTATUS                 stat = X_OK;
    ResCheckConf_t*         p_this = (ResCheckConf_t*) p_conflict;
    E_RCC_TUNER_CONF_ACTION action;

    XDEBUG_DEFINE_FUNC(RCC_ReleaseHandle)
    /* Safe init. */
    * p_unregister = XTRUE;

    XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
    p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_RELEASE_HANDLE, &action);
    XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);

    /* Keep the conflict registered if the viewer pressed backup in order to resolve the conflict.*/
    if(p_this->state == E_RCC_TUNER_CONF_STATE_MONITORED)
    {
        XDEBUG_LOW_REPORT_1(0u, "Release conflict 0x%x created in XRCM_GetConflictHandle context", p_conflict->external_handle);
        XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->state);
        p_this->state = RCC_CalculateNewState(p_this, E_RCC_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED, &action);
        XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->state);
    }

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "conf_handle 0x%x is released", p_conflict->external_handle);

    XDEBUG_LOW_REPORT_3(0u,
                        "Conflict handle external 0x%x internal 0x%x is released, *p_unregister = %d",
                        p_conflict->external_handle,
                        p_conflict->internal_handle,
                        *p_unregister);

    return stat;
}

PRVFUNC XSTATUS RCC_IsOpen(_in_ CONFLICT*  p_conflict,
                           _out_ XBOOL*    p_is_open)
{
    XDEBUG_DEFINE_FUNC(RCC_IsOpen)

    ResCheckConf_t*  p_this = (ResCheckConf_t*) p_conflict;

    *p_is_open = (p_this->state == E_RCC_TUNER_CONF_STATE_TERMINATED) ? XFALSE : XTRUE;

    XDEBUG_LOW_REPORT_4(0u,
                        "Conflict external 0x%x internal 0x%x Current state = %d, *p_is_open = %d",
                        p_conflict->external_handle,
                        p_conflict->internal_handle,
                        p_this->state,
                        *p_is_open);

    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_TestResolution(_in_ CONFLICT*              p_conflict,
                                   _in_ XRCM_SESSION_HANDLE    session_handle,
                                   _out_ XBOOL*                p_is_resolved)
{
    XDEBUG_DEFINE_FUNC(RCC_TestResolution)
    /* Next 3 lines is only for warning removal 'unused variable'*/
    XDEBUG_ASSERT_ZERO("TestResolution is not supported in tuner immediate conflict");
    return X_OK;
}

PRVFUNC E_RCC_TUNER_CONF_STATE RCC_CalculateNewState(_in_ ResCheckConf_t*            p_this,
                                                     _in_ E_RCC_TUNER_CONF_INP       fsm_inp,
                                                     _out_ E_RCC_TUNER_CONF_ACTION*  p_action)
{
    XDEBUG_DEFINE_FUNC(RCC_CalculateNewState)

    E_RCC_TUNER_CONF_STATE    new_state = E_RCC_TUNER_CONF_STATE_UNDEF;

    /* For debug only */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    E_RCC_TUNER_CONF_STATE  old_state = E_RCC_TUNER_CONF_STATE_UNDEF;
    old_state = p_this->state;
#endif

    if(p_action != XNULL)
    {
        *p_action = E_RCC_TUNER_CONF_ACTION_UNDEF;
    }

    switch(fsm_inp)
    {
        case E_RCC_TUNER_CONF_INP_NO_CONFLICT:
            switch(p_this->state)
            {
                case E_RCC_TUNER_CONF_STATE_UNDEF:
                    new_state = E_RCC_TUNER_CONF_STATE_TERMINATED;
                    break;

                default:
                    XDEBUG_ERROR_1(0u, "Input E_RCC_TUNER_CONF_INP_NO_CONFLICT occured while conflict is in state %d", p_this->state);
                    XDEBUG_ASSERT_ZERO("E_RCC_TUNER_CONF_INP_NO_CONFLICT is not expected in current state");
                    break;
            }
            break;

        case E_RCC_TUNER_CONF_INP_CONFLICT_DETECTED:
            switch(p_this->state)
            {
                case E_RCC_TUNER_CONF_STATE_UNDEF:
                    new_state = E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS;
                    break;

                default:
                    XDEBUG_ERROR_1(0u, "Input E_RCC_TUNER_CONF_INP_CONFLICT_DETECTED occured while conflict is in state %d", p_this->state);
                    XDEBUG_ASSERT_ZERO("E_RCC_TUNER_CONF_INP_CONFLICT_DETECTED is not expected in current state");
                    break;
            }
            break;

        case E_RCC_TUNER_CONF_INP_LIVE_TERM:
            switch(p_this->state)
            {
                case E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS:
                    new_state = E_RCC_TUNER_CONF_STATE_REFERENCED_RESOLVED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RCC_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION;
                    break;

                case E_RCC_TUNER_CONF_STATE_REFERENCED_MONITORED:
                    new_state = E_RCC_TUNER_CONF_STATE_REFERENCED_RESOLVED;
                    break;

                case E_RCC_TUNER_CONF_STATE_MONITORED:
                    new_state = E_RCC_TUNER_CONF_STATE_TERMINATED;
                    break;

                default:
                    XDEBUG_ERROR_1(0u, "Input E_RCC_TUNER_CONF_INP_LIVE_TERM occured while conflict is in state %d", p_this->state);
                    XDEBUG_ASSERT_ZERO("E_RCC_TUNER_CONF_INP_LIVE_TERM is not expected in current state");
                    break;
            }
            break;

        case E_RCC_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED:
            switch(p_this->state)
            {
                case E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS:
                    new_state = E_RCC_TUNER_CONF_STATE_REFERENCED_RESOLVED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RCC_TUNER_CONF_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED;
                    XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
                    break;

                case E_RCC_TUNER_CONF_STATE_REFERENCED_MONITORED:
                    new_state = E_RCC_TUNER_CONF_STATE_REFERENCED_RESOLVED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RCC_TUNER_CONF_ACTION_REPROTECT_MONITORED_JOB;
                    XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
                    break;

                case E_RCC_TUNER_CONF_STATE_MONITORED:
                    new_state = E_RCC_TUNER_CONF_STATE_TERMINATED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RCC_TUNER_CONF_ACTION_REPROTECT_MONITORED_JOB;
                    XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
                    break;

                default:
                    XDEBUG_ERROR_1(0u, "Input E_RCC_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED occured while conflict is in state %d", p_this->state);
                    XDEBUG_ASSERT_ZERO("E_RCC_TUNER_CONF_INP_CONFLICT_SITUATION_ENDED is not expected in current state");
                    break;
            }
            break;

        case E_RCC_TUNER_CONF_INP_LIVE_CANCELLED:
            switch(p_this->state)
            {
                case E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS:
                    new_state = E_RCC_TUNER_CONF_STATE_REFERENCED_MONITORED;
                    break;

                case E_RCC_TUNER_CONF_STATE_REFERENCED_RESOLVED:
                    new_state = p_this->state;

                    XDEBUG_LOW_REPORT_1(0u, "Input LIVE_CANCELLED, while the confclict is REFERENCED_RESOLVED new state remains as old state %d", new_state);
                    break;

                default:
                    XDEBUG_ERROR_1(0u, "Input E_RCC_TUNER_CONF_INP_LIVE_CANCELLED occured while conflict is in state %d", p_this->state);
                    XDEBUG_ASSERT_ZERO("E_RCC_TUNER_CONF_INP_LIVE_CANCELLED is not expected in current state");
                    break;
            }
            break;

        case E_RCC_TUNER_CONF_INP_RELEASE_HANDLE:
            switch(p_this->state)
            {
                case E_RCC_TUNER_CONF_STATE_REFERENCED_EXISTS:
                case E_RCC_TUNER_CONF_STATE_REFERENCED_RESOLVED:

                    new_state = E_RCC_TUNER_CONF_STATE_TERMINATED;
                    *p_action = E_RCC_TUNER_CONF_ACTION_UNBOOST_REPROTECT_MONITORED;
                    break;

                case E_RCC_TUNER_CONF_STATE_REFERENCED_MONITORED:
                    new_state = E_RCC_TUNER_CONF_STATE_MONITORED;
                    break;

                default:
                    XDEBUG_ERROR_1(0u, "Input E_RCC_TUNER_CONF_INP_RELEASE_HANDLE occured while conflict is in state %d", p_this->state);
                    XDEBUG_ASSERT_ZERO("E_RCC_TUNER_CONF_INP_RELEASE_HANDLE is not expected in current state");
                    break;
            }
            break;

        default:
            XDEBUG_ERROR_2(0u, "fsm input = %d, current state = %d", fsm_inp, p_this->state);
            break;
    }

    XDEBUG_LOW_REPORT_4(0u,
                        "Conflict 0x%lx, old state = %d, input = %d  new state = %d",
                        p_this->base_conflict.external_handle,
                        old_state,
                        fsm_inp,
                        new_state);
    return new_state;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_OpenNewContext(_in_ RCM_VIEW_ID    view_id,
                                   _in_ void*          p_view_data)
/*!<
   \Description: Opens a new context.The new context will include all the jobs
   in the given view.
   \Parameters:
   \- view_id : Id of the view that contains the jobs for the new context.
   \- p_view_data : Data for the given view_id.
   \Returns: X_OK when no problems occur, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{

    XSTATUS                             stat = X_OK;
    XSTATUS                             ref_stat = X_ERROR;
    XSTATUS                             view_stat = X_ERROR;
    XSTATUS                             itr_stat = X_ERROR;
    OBC                                 obc = XNULL;
    VIEW_REFERENCE*                     p_view_ref = XNULL;
    OBC_READ_ITERATOR                   temp_itr = XNULL;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    resources;
    CONTEXT_REF_POINT                   ref_point = E_CTX_REF_POINT_CURRENT;
    int                                 num_jobs = 0;

    XDEBUG_DEFINE_FUNC(RCC_OpenNewContext)

    stat = RCM_CONTEXT_GetCurrentOBC(&obc);
    XERR_OK_AB(stat);

    /* Get view reference */
    ref_stat = VIEWS_MANAGER_GetViewReference(view_id, &p_view_ref);
    XERR_OK_AB(ref_stat);

    /* Enable the view */
    view_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, p_view_data);
    XERR_OK_AB(view_stat);

    itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &temp_itr);
    XERR_OK_AB(itr_stat);

    stat = OBC_View_GetSize(obc, p_view_ref->view, &num_jobs);
    XERR_OK_AB(stat);

    /* Only the type of the resource and its use is relevant to context*/
    resources.num_assignments = 1;
    resources.resource_assignments[0].num_uses = 1;
    resources.resource_assignments[0].resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
    resources.resource_assignments[0].resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
    resources.resource_assignments[0].use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;

    XDEBUG_LOW_REPORT_1(0u, "num of jobs in new context is %d", num_jobs);
    stat = RCM_CONTEXT_Open(num_jobs, temp_itr, &resources, RCM_FW_UTIL_GetDefRcmClientHandle(), ref_point);
    XERR_OK_AB(stat);

    /* Clean up*/
    if(itr_stat == X_OK)
    {
        OBC_View_ReleaseIterator(temp_itr);
    }

    if(view_stat == X_OK)
    {
        OBC_View_Disable(p_view_ref->view);
    }

    if(ref_stat == X_OK)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
    return stat;
}


/*---------------------------------------------------------------------------*\
   Description: Returns current tuning options taking into considiration events
   one minute ahead (while XRCM_GetTuneOptions is based on current time only)
   Can return NONE or list of jobs (also ones not part of the affecting query)
   Takes into consideration first the current time status, only in case there
   is no tuning limitation in current time then takes into consideration status
   of following minute ahead.
   Will not return channels which will not be viewable in the upcoming minute.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCC_GetRecommendedTuneOptions(_in_ ResCheckConf_t*   p_conf,
										  _out_ RCM_JOB_HANDLE_SET      *p_tuneOptionJobs)
{
	XDEBUG_DEFINE_FUNC(RCC_GetRecommendedTuneOptions)

	XSTATUS stat = X_OK;
	XSTATUS						enable_stat = X_ERROR;
	XRCM_TUNE_OPTIONS			tune_options;
	XRCM_JOB_HANDLE				job_handle;
	VIEW_REFERENCE				*p_view_ref = XNULL;
	OBC_READ_ITERATOR			itr			= XNULL;
	RIC_VIEW_DATA	data;
	int							num_returned;
	XBOOL						is_dirty;
	XBOOL						is_viewable;
	XLOCATOR					dest;

	p_tuneOptionJobs->size = 0;

	/* get first results of XRCM_GetTuneOptions  */
	/* create default decoder */
	stat = RCM_DEST_LOCATOR_MakeFromDestId(0, &dest);
	XERR_OK_AB(stat);

	stat = RCM_PROJ_GetTuneOptions(&dest, &tune_options, p_tuneOptionJobs->handles_arr);
	XERR_OK_AB(stat);

	/* if no tuning limitation in current time check one minute before: */
	if (tune_options.state == E_XRCM_TUNE_OPTION_STATE_ANY)
	{
		/* get affecting jobs sorted by priority */
		data.info_flag		= F_REC_RIC_AFFECTING;
		data.prop_handle	= p_conf->rec_job_prop_handle[p_conf->current_use_handle];

		stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RIC_JOBS_VIEW_ID, &p_view_ref);
		XERR_OK_AB(stat);

		enable_stat = OBC_View_Enable(p_view_ref->view, p_conf->obc, XNULL, &data);
		XERR_OK_AB(enable_stat);

		stat = OBC_View_GetIterator(p_conf->obc, p_view_ref->view, &itr);
		XERR_OK_AB(stat);

		stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
		XERR_OK_AB(stat);

		while (num_returned > 0)
		{
			/* remove jobs which are on same service as exclusive recordings */
			is_viewable = RIC_IsChannelViewable(job_handle);

			if (is_viewable)
			{
				/* job offered as tune option */
				p_tuneOptionJobs->handles_arr[p_tuneOptionJobs->size] = job_handle;
				XERR_OK_AB(stat);
				p_tuneOptionJobs->size++;
				XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Job 0x%lx offered for tune", job_handle);
			}

			stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
			XERR_OK_AB(stat);
		}
	}
	else
	{
		/* return tune options by current time only */
		p_tuneOptionJobs->size = tune_options.tune_options_num;
	}

	XDEBUG_EXIT_POINT;

	if (itr != XNULL)
	{
		OBC_View_ReleaseIterator(itr);
	}

	if (enable_stat == X_OK)
	{
		OBC_View_Disable(p_view_ref->view);
	}

	if (p_view_ref != XNULL)
	{
		VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
	}

	return stat;
}

