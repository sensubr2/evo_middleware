/* project include files */
#include "xdebug_ng.h"
#include "xtvtypes.h"
#include "xtvser_common.h"
#include "rcm.h"
#include "resolve_instructions.h"
#include "cm_api.h"
#include "live_job.h"
#include "streaming_job.h"
#include "recording_job.h"
#include "rcm_proj_defs.h"
#include "rcm_common.h"
#include "resource_uses.h"
#include "disk_resource_instance.h"
#include "tuner_resource_instance.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "job.h"
#include "jobs_api.h"
#include "rcm_if.h"
#include "rcm_fw_utils.h"
#include "conflict_policy.h"
#include <memory.h>
#include "tuner_imm_conf.h"
#include "ric.h"
#include "ric_prv.h"

XDEBUG_DEFINE_FILE("ric.c", RCM)

static RCM_CLIENT_HANDLE    gs_ric_client_hndl;
static XCLIENT_ID           gs_ric_epg_client_id = XCLIENT_ILLEGAL_ID;
static XLOCATOR             gs_ric_dest_locator;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
static int  gs_FF_session_id = 0;
#endif

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char*                p_rcm_un_used_var;
extern XULONG               rcm_un_used_var;

/* Indicates the current system mode.
   The coordinator updates this global.*/
extern XSYSTEM_MODE_BITMASK rcm_current_mode;

/* Indicates whether the time is available in the system.
   The coordinator updates this global.*/
XBOOL                       RIC_TimeIsAvailable = XFALSE;


PUBFUNC void RIC_Init(_out_ CONFLICT_VIRTUAL_TABLE*   p_res_imm_conf_vt)
{
    XSTATUS         stat = XSTATUS_OK;
    RCM_CLIENT_EX   rcm_client_info;
    XDEBUG_DEFINE_FUNC(RIC_Init);

    /* Safe init */
    memset(p_res_imm_conf_vt, 0, sizeof(CONFLICT_VIRTUAL_TABLE));

    p_res_imm_conf_vt->construct = RIC_INTL_VT_FUNC_Construct;
    p_res_imm_conf_vt->destruct = RIC_INTL_VT_FUNC_Destruct;
    p_res_imm_conf_vt->update = RIC_INTL_VT_FUNC_UpdateConflict;
    p_res_imm_conf_vt->is_resolved = RIC_INTL_VT_FUNC_IsResolved;
    p_res_imm_conf_vt->get_info = RIC_INTL_VT_FUNC_GetInfo;
    p_res_imm_conf_vt->get_string_info = RIC_INTL_VT_FUNC_GetStringInfo;
    p_res_imm_conf_vt->release_handle = RIC_INTL_VT_FUNC_ReleaseHandle;

    p_res_imm_conf_vt->query_init = RIC_INTL_VT_FUNC_QueryInit;
    p_res_imm_conf_vt->query_term = RIC_INTL_VT_FUNC_QueryTerm;
    p_res_imm_conf_vt->open_query = CONF_COMMON_OpenQuery;
    p_res_imm_conf_vt->close_query = CONF_COMMON_CloseQuery;
    p_res_imm_conf_vt->query_get_next_jobs = RIC_INTL_VT_FUNC_QueryGetNextJobs;
    p_res_imm_conf_vt->query_get_prev_jobs = CONF_COMMON_QueryGetPrevJobs;
    p_res_imm_conf_vt->query_get_num_jobs = CONF_COMMON_QueryGetNumJobs;

    p_res_imm_conf_vt->update_resolution = CONF_COMMON_UpdateResolution;
    p_res_imm_conf_vt->reset_resolution = CONF_COMMON_ResetResolution;
    p_res_imm_conf_vt->test_resolution = RIC_INTL_VT_FUNC_TestResolution;
    p_res_imm_conf_vt->commit_resolution = RIC_INTL_VT_FUNC_CommitResolution;
    p_res_imm_conf_vt->get_resolution_buffer = RIC_INTL_VT_FUNC_GetResolutionBuffer;
    p_res_imm_conf_vt->release_resolution_buffer = RIC_INTL_VT_FUNC_ReleaseResolutionBuffer;

    p_res_imm_conf_vt->is_open = RIC_INTL_VT_FUNC_IsOpen;

    rcm_client_info.perform_instructions = RIC_INTL_PerformInstruction;
    rcm_client_info.retry_assignment = RIC_INTL_RetryAssignment;

    strcpy(rcm_client_info.name, "res_imm_conf");

    stat = RCM_AddClient_Ex(&rcm_client_info, &gs_ric_client_hndl);
    XERR_OK_AB(stat);

    /* Initialize the FF. */
    FF_Init();

    stat = RCM_RegisterIoClient(RIC_INTL_ReceiveMsg);
    XERR_OK_AB(stat);

    gs_ric_epg_client_id = XCLIENT_ILLEGAL_ID;

    XDEBUG_EXIT_POINT;
    return;
}

/*-----------------------------------VT Funcs--------------------------------------------------------*/
PRVFUNC XSTATUS RIC_INTL_VT_FUNC_Construct(_in_out_ CONFLICT*                  p_conflict,
                                           _in_ CONFLICT_CONSTRUCTION_INFO*    p_info)
{
    XSTATUS             stat = XSTATUS_OK;
    XBOOL               is_info_relevant;
    XSTATUS             disable_disk_stat = X_ERROR;
    ResImmConf_t*       p_this = (ResImmConf_t*) p_conflict;
    XRCM_JOB_HANDLE     new_live_in_cc_same_service = XRCM_JOB_HANDLE_ILLEGAL;
    XBOOL               ff_is_active = XFALSE;
    MONITORED_JOB_SET   monitored_job_set;
    XRCM_JOB_HANDLE     force_tune_live_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
    XBOOL               is_conflict_raised = XFALSE;
    int                 i;

    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_Construct);

    stat = RIC_INTL_IsInfoRelevant(p_this, p_info, &is_info_relevant);
    XERR_OK_AB(stat);

    stat = RIC_INTL_InitConflict(p_this, p_info);
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "is_relevant = %d", is_info_relevant);

    ff_is_active = FF_IsFastForwardActive();

    if(RIC_INTL_IsLiveAssign(p_this))
    {
        XBOOL   is_live_logically_holder = XFALSE;

        stat = RCM_FW_UTIL_IsJobLogicallyHoldingItsResource(p_this->ric_info.job_in_assign, &is_live_logically_holder);
        XERR_OK_AB(stat);

        if(is_live_logically_holder == XTRUE)
        {
            /* Set the flag of E_LIVE_PROP_FORCE_PROCESSED in case the assigned job is has force-tune'
              strategy this flag has to be set. If the live job isn't a force-tune it doesn't matter if
                   we set this flag for it*/
            stat = RCM_FW_UTIL_UpdateJobBoolProp(p_this->ric_info.job_in_assign, E_LIVE_PROP_FORCE_PROCESSED, XTRUE);
            XERR_OK_AB(stat);

            if(!ff_is_active && FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING))
            {
                stat = RIC_INTL_NotifyToCheckFutureConflicts();
                XERR_OK_AB(stat);
                XDEBUG_LOW_REPORT_0(0u, "Sending notification for self checking, without running conflict");
            }

            XDEBUG_LOW_REPORT_1(0u, "skip conflict check for live 0x%lx", p_this->ric_info.job_in_assign);
            is_info_relevant = XFALSE;
        }
    }

    if(!is_info_relevant)
    {
        XDEBUG_HIGH_REPORT_1(0u,
                             "conf_handle = 0x%x is closed irrelevant reason",
                             p_this->abstract_conflict.internal_handle);
        p_this->ric_info.state = RIC_INTL_CalculateNewState(p_this, E_RIC_INP_NO_CONFLICT, 0);
        return X_OK;
    }

    disable_disk_stat = DISK_EnableBlindAssignment();
    XERR_OK_AB(stat);

    if(RIC_INTL_IsChannelChange(p_this))
    {
        XBOOL   is_same_service = XFALSE;

        XDEBUG_LOW_REPORT_0(0u, "is channel change");

        stat = JOBS_IsSameService(p_this->ric_info.job_in_assign,
                                  p_this->ric_info.prev_live_in_channel_change,
                                  &is_same_service);
        XERR_OK_AB(stat);

        if(is_same_service)
        {
            new_live_in_cc_same_service = p_this->ric_info.job_in_assign;

            /* Fake boost the priority of the new live for the duration of the as part of the late EIT patch */
            stat = RCM_FW_UTIL_UpdateJobBoolProp(new_live_in_cc_same_service, E_LIVE_PROP_IS_FAKE_BOOSTED, XTRUE);
            XERR_OK_AB(stat);

            XDEBUG_LOW_REPORT_1(0u, "Fake boosting new live 0x%lx in CC to same service", new_live_in_cc_same_service);
        }
    }

    stat = RIC_INTL_CheckIsConflictForMonitoredJob(p_this,
                                                   &monitored_job_set,
                                                   &force_tune_live_job_hndl,
                                                   &is_conflict_raised);
    XERR_OK_AB(stat);

    /* Boost the priority of a non-processed force tune live */
    if(force_tune_live_job_hndl != XRCM_JOB_HANDLE_ILLEGAL)
    {
        XDEBUG_HIGH_REPORT_0(0u, "CQ 80932: boost force tune live");
        stat = RCM_FW_UTIL_UpdateJobBoolProp(force_tune_live_job_hndl, E_LIVE_PROP_IS_FAKE_BOOSTED, XTRUE);
        XERR_OK_AB(stat);
    }

    stat = RIC_FindAndResolve(p_this, p_info);
    XERR_OK_AB(stat);

    /* Unboost protected-monitored job. */
    for(i = 0; i < monitored_job_set.num_jobs; i++)
    {
        RCM_JOB_TYPE    job_type;

        stat = JOB_GetTypeByHandle(monitored_job_set.jobs[i], &job_type);
        XERR_OK_AB(stat);

        if(job_type == E_RCM_JOB_TYPE_LIVE)
        {
            stat = RCM_FW_UTIL_UpdateJobBoolProp(monitored_job_set.jobs[i], E_LIVE_PROP_IS_FAKE_BOOSTED, XFALSE);
            XERR_OK_AB(stat);
        }

    }

    /* Unboost force tune job. */
    if(force_tune_live_job_hndl != XRCM_JOB_HANDLE_ILLEGAL)
    {
        XDEBUG_HIGH_REPORT_0(0u, "CQ 80932: unboost force tune live");
        stat = RCM_FW_UTIL_UpdateJobBoolProp(force_tune_live_job_hndl, E_LIVE_PROP_IS_FAKE_BOOSTED, XFALSE);

        stat = RCM_FW_UTIL_UpdateJobBoolProp(force_tune_live_job_hndl, E_LIVE_PROP_FORCE_PROCESSED, XTRUE);
        XERR_OK_AB(stat);
    }

    /* Unboost new live if channel change on same service */
    if(new_live_in_cc_same_service != XRCM_JOB_HANDLE_ILLEGAL)
    {
        stat = RCM_FW_UTIL_UpdateJobBoolProp(new_live_in_cc_same_service, E_LIVE_PROP_IS_FAKE_BOOSTED, XFALSE);
        XERR_OK_AB(stat);
    }

    if(is_conflict_raised)
    {
        p_this->ric_info.state = RIC_INTL_CalculateNewState(p_this, E_RIC_INP_CONFLICT_DETECTED, 0);
    }
    else
    {
        p_this->ric_info.state = RIC_INTL_CalculateNewState(p_this, E_RIC_INP_NO_CONFLICT, 0);
        XDEBUG_LOW_REPORT_1(0u,
                            "conf_handle = 0x%x is closed EPG wasn't notified [immediate conflict]",
                            p_this->abstract_conflict.internal_handle);
    }

    /* within real live assign context */
    if(!ff_is_active
   &&  RIC_INTL_IsLiveAssign(p_this)
   &&  FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING))
    {
        /* Send notification to check future conflict on the new live.
          It is possible to have future conflict since the RCM does not check
          future conflict at assignment time. A future conflict may exist either
          because the EPG did not check for conflict or when it did check but
               missed a coming conflict due to race condition. */
        stat = RIC_INTL_NotifyToCheckFutureConflicts();
        XERR_OK_AB(stat);
        XDEBUG_LOW_REPORT_0(0u, "Sending notification for self checking");
    }

    XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG,
                        "There is %s conflict with following monitored jobs and external conf_handle = 0x%x internal conf_handle = 0x%x",
                    ((is_conflict_raised == XTRUE) ? "a" : "NO"),
                        p_this->abstract_conflict.external_handle,
                        p_this->abstract_conflict.internal_handle);

    for(i = 0; i < monitored_job_set.num_jobs; i++)
    {
        XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "[0x%lx] ", monitored_job_set.jobs[i]);
    }

    XDEBUG_EXIT_POINT;

    if(disable_disk_stat == X_OK)
    {
        DISK_DisableBlindAssignment();
    }

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_Destruct(_in_out_ CONFLICT*  p_conflict)
{

    ResImmConf_t*   p_this = (ResImmConf_t*) p_conflict;
    XSTATUS         stat = X_OK;
    JOB_PROP_INFO   job_prop_info;

    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_Destruct)

    XDEBUG_LOW_REPORT_2(0u,
                                                                      "Destroy external conf_handle 0x%x internal conf_handle 0x%x",
                                                                      p_conflict->external_handle,
                                                                      p_conflict->internal_handle);

    /* Release the use handles */
    job_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    job_prop_info.prop = E_REC_PROP_TUNER_CONF_DATA;

    job_prop_info.propItemHandle = p_this->ric_info.rec_job_prop_handle[0];
    stat = JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);

    job_prop_info.propItemHandle = p_this->ric_info.rec_job_prop_handle[1];
    stat = JOBS_ReleasePropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
    return stat;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_UpdateConflict(_in_ CONFLICT*                  p_conflict,
                                                _in_ EXTENDED_CONFLICT_INFO*    p_info)
{
    return RIC_INTL_UpdateInternal(p_conflict, p_info, XFALSE);
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_IsOpen(_in_ CONFLICT*  p_conflict,
                                        _out_ XBOOL*    p_is_open)
{
    XDEBUG_DEFINE_FUNC(IsOpen)

    ResImmConf_t*    p_this = (ResImmConf_t*) p_conflict;

    if(p_this->ric_info.state == E_RIC_STATE_TERMINATED)
    {
        *p_is_open = XFALSE;
    }
    else
    {
        *p_is_open = XTRUE;
    }

    XDEBUG_LOW_REPORT_4(0u,
                        "Conflict external 0x%x internal 0x%x Current state = %d, *p_is_open = %d",
                        p_conflict->external_handle,
                        p_conflict->internal_handle,
                        p_this->ric_info.state,
                        *p_is_open);

    return X_OK;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_GetInfo(_in_ CONFLICT*          p_conflict,
                                         _out_ CONFLICT_INFO*    p_info)
{
    p_info->conflict_type = E_XRCM_TYPE_TUNER_IMMEDIATE;
    return X_OK;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_GetStringInfo(_in_ CONFLICT*  p_conflict,
                                               _out_ char*     p_string_info)
{
    XSTATUS         stat = X_OK;

    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_GetStringInfo)

    sprintf(p_string_info,
                                                               "id: 0x%lx(TIC) | %d cycles",
                                                               p_conflict->external_handle,
                                                               p_conflict->num_of_cycles++);

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryInit(_in_ CONFLICT*                  p_conflict,
                                           _in_ XRCM_QUERY_TYPE            type,
                                           _in_ XRCM_QUERY_PARAMETERS*     query_parameters,
                                           _in_ XRCM_SESSION_HANDLE        session_handle,
                                           _in_ XRCM_QUERY_HANDLE          query_handle)
{
    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_QueryInit)

    XSTATUS  stat = X_OK;
    XSTATUS                                                 itr_stat = X_ERROR;
    XSTATUS                                                 ref_stat = X_ERROR;

    /* OBC reference */
    ResImmConf_t*                                           p_this = (ResImmConf_t*) p_conflict;
    QUERY_INIT_DATA                                         qdata;
    VIEW_REFERENCE*                                         p_view_ref = XNULL;
    RIC_VIEW_DATA                                           data;

    /* Next line is only for warning removal 'unused variable'*/
    rcm_un_used_var = (XULONG) session_handle;

    /* Initialize query data fields with default values that are common to most conflict queries.
	   Specific queries may override these values */
    qdata.set.type = E_QUERY_SET_TYPE_UNDEF;
    qdata.data_size = 0;
    qdata.filterFunc = XNULL;
    qdata.p_data = XNULL;

    switch(type)
    {
        case E_XRCM_QUERY_TYPE_MONITORING_AFFECTING:
            {
                ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RIC_JOBS_VIEW_ID, &p_view_ref);
                XERR_OK_AB(ref_stat);

                data.prop_handle = p_this->ric_info.rec_job_prop_handle[p_this->ric_info.current_use_handle];
                data.info_flag = F_REC_RIC_AFFECTING;

                p_this->ric_info.p_affecting_jobs_view_ref = p_view_ref;
                p_this->ric_info.open_views |= F_OPEN_VIEW_AFFECTING_JOBS;

                stat = OBC_View_Enable(p_view_ref->view, p_this->ric_info.obc, XNULL, &data);
                XERR_OK_AB(stat);

                /* Set the query iterator with the relevant view.  */
                qdata.set.type = E_QUERY_SET_TYPE_ITR;
                itr_stat = OBC_View_GetIterator(p_this->ric_info.obc, p_view_ref->view, &qdata.set.src.itr);
                XERR_OK_AB(itr_stat);
            }
            break;

        case E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT:
            {
                XRCM_JOB_HANDLE monitored_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

                ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RIC_JOBS_VIEW_ID, &p_view_ref);
                XERR_OK_AB(ref_stat);

                data.prop_handle = p_this->ric_info.rec_job_prop_handle[p_this->ric_info.current_use_handle];
                data.info_flag = F_REC_RIC_DEPENDENT;
                p_this->ric_info.p_dependent_jobs_view_ref = p_view_ref;
                p_this->ric_info.open_views |= F_OPEN_VIEW_DEPENDENT_JOBS;

                stat = OBC_View_Enable(p_view_ref->view, p_this->ric_info.obc, XNULL, &data);
                XERR_OK_AB(stat);

                /* Set the query iterator with the relevant view.  */
                qdata.set.type = E_QUERY_SET_TYPE_ITR;
                itr_stat = OBC_View_GetIterator(p_this->ric_info.obc, p_view_ref->view, &qdata.set.src.itr);
                XERR_OK_AB(itr_stat);

                if(query_parameters != XNULL)
                {
                    monitored_job_handle = query_parameters->params.tuner_imm_param.job_handle;
                }

                if(monitored_job_handle != XRCM_JOB_HANDLE_ILLEGAL)
                {
                    /* Set the query additional filter */
                    qdata.filterFunc = RIC_IsDependantWithMonitoredLive;
                    qdata.p_data = &monitored_job_handle;
                    qdata.data_size = sizeof(monitored_job_handle);
                }
            }
            break;

        case E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS:
            {
                p_this->ric_info.tune_option_jobs.handles_arr = p_this->ric_info.tune_option_buff;
                p_this->ric_info.tune_option_jobs.size = 0;
                stat = RIC_INTL_GetRecommendedTuneOptions(p_this, &p_this->ric_info.tune_option_jobs);

                /* Set query data */
                qdata.set.type = E_QUERY_SET_TYPE_LIST;
                qdata.set.src.p_list = &p_this->ric_info.tune_option_jobs;
            }
            break;

        case E_XRCM_QUERY_TYPE_MONITORING_MONITORED:
            {
                p_this->ric_info.query_handle = query_handle;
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

                data.prop_handle = p_this->ric_info.rec_job_prop_handle[p_this->ric_info.current_use_handle];
                data.info_flag = F_REC_RIC_AFFECTING;
                p_this->ric_info.p_affecting_jobs_view_ref = p_view_ref;
                p_this->ric_info.open_views |= F_OPEN_VIEW_AFFECTING_JOBS;

                stat = OBC_View_Enable(p_view_ref->view, p_this->ric_info.obc, XNULL, &data);
                XERR_OK_AB(stat);

                /* Set the query iterator with the relevant view.  */
                qdata.set.type = E_QUERY_SET_TYPE_ITR;
                itr_stat = OBC_View_GetIterator(p_this->ric_info.obc, p_view_ref->view, &qdata.set.src.itr);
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

                p_this->ric_info.p_active_recordings_view_ref = p_view_ref;
                p_this->ric_info.open_views |= F_OPEN_VIEW_ACTIVE_RECORDINGS;

                /* Set the query iterator with the relevant view.  */
                qdata.set.type = E_QUERY_SET_TYPE_ITR;
                itr_stat = OBC_View_GetIterator(p_this->ric_info.obc, p_view_ref->view, &qdata.set.src.itr);
                XERR_OK_AB(itr_stat);

                if(query_parameters != XNULL)
                {
                    monitored_job_handle = query_parameters->params.tuner_imm_param.job_handle;
                }
                else
                {
                    if(p_this->ric_info.monitored_job_set.num_jobs > 0)
                    {
                        monitored_job_handle = p_this->ric_info.monitored_job_set.jobs[0];
                    }
                }

                if(monitored_job_handle != XRCM_JOB_HANDLE_ILLEGAL)
                {
                    /* Set the query additional filter */
                    qdata.filterFunc = RIC_IsActiveRecSharingWithMonitoredLive;
                    qdata.p_data = &monitored_job_handle;
                    qdata.data_size = sizeof(monitored_job_handle);
                }
            }
            break;

        default:
            XDEBUG_ASSERT_ZERO("Illegal query type");
    }

    /* Set the fields of qdata */
    if(type != E_XRCM_QUERY_TYPE_MONITORING_MONITORED)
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

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryTerm(_in_ CONFLICT*          p_conflict,
                                           _in_ XRCM_QUERY_HANDLE  query_handle)
{
    XSTATUS stat = X_OK;

    XDEBUG_DEFINE_FUNC(QueryTerm)

    ResImmConf_t*     p_this = (ResImmConf_t*) p_conflict;

    /* Closed query's data */
    QUERY_INIT_DATA                                 query_data;
    XULONG                                          invert_flag = 0;
    VIEW_REFERENCE*                                 p_view_ref = XNULL;
    OBC_VIEW                                        view = XNULL;

    /* If the query is about the monitored job, the termination is simple.*/
    if(query_handle == p_this->ric_info.query_handle)
    {
        p_this->ric_info.query_handle = XRCM_QUERY_HANDLE_ILLEGAL;
        return X_OK;
    }

    /* Close query iterator */
    stat = QUERY_GetData(query_handle, &query_data);
    XERR_AB(stat == X_OK);

    if(query_data.set.type == E_QUERY_SET_TYPE_ITR)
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
        if(p_this->ric_info.open_views & F_OPEN_VIEW_AFFECTING_JOBS)
        {
            p_view_ref = p_this->ric_info.p_affecting_jobs_view_ref;
            view = p_this->ric_info.p_affecting_jobs_view_ref->view;
            invert_flag = (XULONG)~F_OPEN_VIEW_AFFECTING_JOBS;
        }
        else if(p_this->ric_info.open_views & F_OPEN_VIEW_DEPENDENT_JOBS)
        {
            p_view_ref = p_this->ric_info.p_dependent_jobs_view_ref;
            view = p_this->ric_info.p_dependent_jobs_view_ref->view;
            invert_flag = (XULONG)~F_OPEN_VIEW_DEPENDENT_JOBS;
        }
        else if(p_this->ric_info.open_views & F_OPEN_VIEW_ACTIVE_RECORDINGS)
        {
            p_view_ref = p_this->ric_info.p_active_recordings_view_ref;
            invert_flag = (XULONG)~F_OPEN_VIEW_ACTIVE_RECORDINGS;
        }

        /* Disable the view if it is not NULL.
		   The "sharing with live" view is a shared view and should not be disabled,
		   in which case 'view' field will be null */
        if(view != NULL)
        {
            stat = OBC_View_Disable(view);
            XERR_OK_AB(stat);
        }

        /* Turn off the bit that indicates that a view is opened. */
        if(invert_flag != 0)
        {
            p_this->ric_info.open_views &= invert_flag;
        }

        /* Release the view reference. */
        stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_CommitResolution(_in_ CONFLICT*              p_conflict,
                                                  _in_ XRCM_SESSION_HANDLE    session_handle,
                                                  _in_ XBOOL                  only_if_resolved,
                                                  _out_ XBOOL*                p_is_resolved)
{

    XSTATUS         stat = X_OK;

    XSTATUS         blind_assign_stat = X_OK;
    ResImmConf_t*   p_ric = (ResImmConf_t*) p_conflict;
    RESOLUTION*     p_resolution;
    RCM_JOB*        p_job;
    RCM_JOB_TYPE    job_type;
    XBOOL           is_valid = XFALSE;
    int             i = 0;
    int             resolution_index = 0;

    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_CommitResolution)
    /* Get resolution from session */
    stat = SESSION_GetResolution(session_handle, &p_resolution);
    XERR_AB(stat == X_OK);

    /* Cancel jobs in the resolution */
    for(resolution_index = 0; resolution_index < p_resolution->num_items; ++resolution_index)
    {
        XRCM_JOB_HANDLE canceled_job = p_resolution->jobs_info_arr[resolution_index].job;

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
                {
                    /* If user canceled live, then as far as he's concerned the conflict
               is resolved (but needs to remain Open in order to detect resolution of
               conflict state). */
                    XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_ric->ric_info.state);
                    p_ric->ric_info.state = RIC_INTL_CalculateNewState(p_ric, E_RIC_INP_LIVE_CANCELLED, 0);
                    XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_ric->ric_info.state);

                    /*Unboost the live job.*/
                    stat = RCM_FW_UTIL_UpdateJobBoolProp(canceled_job, E_LIVE_PROP_IS_BOOSTED, XFALSE);
                    XERR_OK_AB(stat);

                    /* Now that the live job is not boost it should lose in a tuner
                  conflict. RIC_INTL_NotifyToCheckFutureConflicts trigger RCM to create a
                  new tuner conflict, in case there is a current recording waiting to start. */
                    stat = RIC_INTL_NotifyToCheckFutureConflicts();
                    XERR_OK_AB(stat);
                }
                break;

            case E_RCM_JOB_TYPE_RECORDING:
                {
                    RM_COMMIT_RESOLUTION_JOB_INFO   res_job_info;
                    int                             num_of_holders = 0;
                    XRCM_JOB_HANDLE                 tuner_holders[RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS];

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
                                                                          &res_job_info,
                                                                          &is_valid);
                    XERR_OK_AB(stat);

                    stat = RM_CommitResolution(&res_job_info);
                    XERR_OK_AB(stat);
                }
                break;

            default:
                XDEBUG_ASSERT_ZERO("Illegal job type");
                break;
        }
    }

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

    /* If live was cancelled there is no need for updateInternal p_ric->state may changed in UpdateInternal */
    if(p_ric->ric_info.state == E_RIC_STATE_REFERENCED_EXISTS)
    {
        stat = RIC_INTL_UpdateInternal((CONFLICT*) p_ric, 0, XTRUE);
        XERR_OK_AB(stat);
    }

    XDEBUG_LOW_REPORT_1(0u, "p_ric->state == %d", p_ric->ric_info.state);

    *p_is_resolved = (p_ric->ric_info.state == E_RIC_STATE_REFERENCED_EXISTS) ? XFALSE : XTRUE;

    /* Reset the resolution. */
    p_resolution->num_items = 0;

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_TestResolution(_in_ CONFLICT*              p_conflict,
                                                _in_ XRCM_SESSION_HANDLE    session_handle,
                                                _out_ XBOOL*                p_is_resolved)
{
    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_TestResolution)

    XDEBUG_ASSERT_ZERO("TestResolution is not supported in res immediate conflict");

    return X_OK;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_GetResolutionBuffer(_in_ CONFLICT*      p_conflict,
                                                     _out_ RESOLUTION*   p_resolution)
{
    XSTATUS         stat = X_OK;
    int             i = 0;
    ResImmConf_t*   p_ric = (ResImmConf_t*) p_conflict;

    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_GetResolutionBuffer)

    for(i = 0; i < MAX_CONF_SESSIONS; ++i)
    {
        if(p_ric->ric_info.resolution_list[i].is_occupied == XFALSE)
        {
            /* Found a free buffer */
            p_ric->ric_info.resolution_list[i].is_occupied = XTRUE;
            p_resolution->num_items = 0;
            p_resolution->jobs_info_arr = p_ric->ric_info.resolution_list[i].res_instruction_list;
            p_resolution->size = MAX_JOBS_IN_RIC_RESOLUTION;
            break;
        }
    }

    /* Assert if no resolution buffer was found. */
    XDEBUG_ASSERT(i < MAX_CONF_SESSIONS);

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));
    return stat;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_ReleaseResolutionBuffer(_in_ CONFLICT*      p_conflict,
                                                         _out_ RESOLUTION*   p_resolution)
{
    int             i = 0;
    ResImmConf_t*   p_ric = (ResImmConf_t*) p_conflict;

    XDEBUG_DEFINE_FUNC(ReleaseResolutionBuffer)

    for(i = 0; i < MAX_CONF_SESSIONS; ++i)
    {
        if(p_ric->ric_info.resolution_list[i].res_instruction_list == p_resolution->jobs_info_arr)
        {
            p_ric->ric_info.resolution_list[i].is_occupied = XFALSE;
            break;
        }
    }

    /* Check that a buffer was de-allocated successfully */
    XDEBUG_ASSERT(i < MAX_CONF_SESSIONS);

    return X_OK;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_IsResolved(_in_ CONFLICT*  p_conflict,
                                            _out_ XBOOL*    p_is_resolved)
{
    ResImmConf_t*   p_this = (ResImmConf_t*) p_conflict;
    XDEBUG_DEFINE_FUNC(IsResolved)

    * p_is_resolved =
        (p_this->ric_info.state == E_RIC_STATE_REFERENCED_EXISTS) ? XFALSE : XTRUE;

    XDEBUG_LOW_REPORT_4(0u,
                        "Conflict external 0x%x internal 0x%x Current state = %d,  *p_is_resolved = %d",
                        p_conflict->external_handle,
                        p_conflict->internal_handle,
                        p_this->ric_info.state,
                        *p_is_resolved);

    return X_OK;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryGetNextJobs(_in_ CONFLICT*              p_conflict,
                                                  _in_ XRCM_SESSION_HANDLE    session_handle,
                                                  _in_ XRCM_QUERY_HANDLE      query_handle,
                                                  _in_out_ XRCM_JOB_SET*      p_jobs)
{
    XSTATUS         stat = X_OK;
    ResImmConf_t*   p_this = (ResImmConf_t*) p_conflict;
    XUSHORT         loop;

    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_QueryGetNextJobs)

    if(p_this->ric_info.query_handle == query_handle)
    {
        XDEBUG_ASSERT(p_jobs);
        XDEBUG_ASSERT(p_jobs->p_jobs);
        XDEBUG_ASSERT(p_jobs->max_jobs > 0);

        p_jobs->is_all = XTRUE;
        p_jobs->actual_num_jobs = 0;

        for(loop = 0; loop < p_this->ric_info.monitored_job_set.num_jobs; loop++)
        {
            p_jobs->p_jobs[loop] = p_this->ric_info.monitored_job_set.jobs[loop];
            p_jobs->actual_num_jobs++;
        }
    }
    else
    {
        stat = CONF_COMMON_QueryGetNextJobs(p_conflict, session_handle, query_handle, p_jobs);
    }

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_ReleaseHandle(_in_ CONFLICT*  p_conflict,
                                               _in_ XCLIENT_ID client,
                                               _out_ XBOOL*    p_unregister)
{
    XSTATUS         stat = X_OK;
    ResImmConf_t*   p_this = (ResImmConf_t*) p_conflict;
    E_RIC_ACTION    action;
    RCM_JOB*        p_job;
    XUSHORT         loop = 0;
    XRCM_JOB_HANDLE job_handle;

    XDEBUG_DEFINE_FUNC(RIC_INTL_VT_FUNC_ReleaseHandle)
    /* Safe init. */
    * p_unregister = XTRUE;

    p_this->ric_info.state = RIC_INTL_CalculateNewState(p_this, E_RIC_INP_RELEASE_HANDLE, &action);

    if(action == E_RIC_ACTION_UNBOOST_REPROTECT_MONITORED)
    {
        for(loop = 0; loop < p_this->ric_info.monitored_job_set.num_jobs; loop++)
        {
            XBOOL   is_terminated;

            job_handle = p_this->ric_info.monitored_job_set.jobs[loop];

            /* Check if monitored job still exists */
            stat = JOBS_GetJobByHandle(job_handle, &p_job);

            if(stat == X_OK)
            {
                RCM_JOB_TYPE    job_type;

                stat = JOB_GetType(p_job, &job_type);
                XERR_OK_AB(stat);

                if(job_type == E_RCM_JOB_TYPE_LIVE)
                {
                    /* Unboosting the monitored job*/
                    XDEBUG_LOW_REPORT_1(0u, "Unboosting monitored job 0x%lx", job_handle);
                    stat = RCM_FW_UTIL_UpdateJobBoolProp(job_handle, E_LIVE_PROP_IS_BOOSTED, XFALSE);
                    XERR_OK_AB(stat);

                    /* Reprotect live job only if it is not terminated */
                    stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &is_terminated);
                    XERR_AB(stat == X_OK);
                    XDEBUG_LOW_REPORT_2(0u, "Job 0x%lx is terminated == %d", job_handle, is_terminated);

                    /* Only if the live is not terminated reprotect it. */
                    if(XFALSE == is_terminated)
                    {
                        XDEBUG_LOW_REPORT_1(0u, "Reprotecting monitored job 0x%lx", job_handle);
                        stat = RCM_FW_UTIL_UpdateJobBoolProp(job_handle, E_LIVE_PROP_IS_PROTECTED, XTRUE);
                        XERR_OK_AB(stat);
                    }
                }
            }
            else if(stat == XSTATUS_OK_NO_SUCH_JOB)
            {
                XDEBUG_LOW_REPORT_1(0u, "Monitored job 0x%lx does not exist any more", job_handle);
                stat = X_OK;
            }
            else
            {
                /* This is unexpexted error */
                XERR_OK_AB(stat);
            }
        }
    }

    *p_unregister = (p_this->ric_info.state == E_RIC_STATE_MONITORED) ? XFALSE : XTRUE;

    XDEBUG_EXIT_POINT;

    XDEBUG_LOW_REPORT_3(0u,
                        "ConflictHandle => external[0x%x] internal [0x%x] is released, *p_unregister = %d",
                        p_conflict->external_handle,
                        p_conflict->internal_handle,
                        *p_unregister);

    return stat;
}

/*-----------------------------------Private Funcs--------------------------------------------------------*/
PRVFUNC void RIC_INTL_PerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR   instruction_iterator)
{
}

PRVFUNC void RIC_INTL_RetryAssignment(_in_ XRCM_JOB_HANDLE    job)
{
}

PRVFUNC XSTATUS RIC_INTL_ReceiveMsg(_in_ XMSG*  p_msg)
{

    XSTATUS                 stat = X_OK;
    EXTENDED_CONFLICT_INFO  extended_info;

    XDEBUG_DEFINE_FUNC(RIC_INTL_ReceiveMsg)

    switch(p_msg->XTYPE)
    {
        case E_RCM_NOTIFY_INTERNAL_SELF_CHECKING:
            extended_info.coordinator_info.cause = F_RCM_CONFLICT_CAUSE_SELF_CHECKING;
            extended_info.coordinator_info.job_handle = XRCM_JOB_HANDLE_ILLEGAL;
            stat = CM_Notify(&extended_info);
            XERR_OK_AB(stat);
            break;

        default:
            /* the coordinator sends RCM_IO messages to all its client so we
                 should ignore irrelevant messages, but we can't assert it.*/
            break;
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XBOOL RIC_INTL_IsInterestingResourcesReleased(_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET*  p_released_set)
{
    XSTATUS             stat = XSTATUS_OK;
    OBC_READ_ITERATOR   itr;
    int                 num_returned;
    XBOOL               is_dirty;
    XRCM_JOB_HANDLE     job_handle;
    XBOOL               result = XFALSE;
    int                 i;
    XBOOL               interesting_res_exist = XFALSE;
    IteratorToken_t     iterator_token = { 0 };

    XDEBUG_DEFINE_FUNC(RIC_INTL_IsInterestingResourcesReleased)

    for(i = 0; i < p_released_set->num_assignments; i++)
    {
        RCM_RESOURCE_TYPE   res_type = p_released_set->resource_assignments[i].resource_identifier.resource_type;

        if(res_type == F_RCM_RESOURCE_TYPE_TUNER
#if defined(XTVSER_FEATURE_SIDELOADING_SUPPORT)       \
       ||  defined(XTVSER_FEATURE_STREAMING_SUPPORT) \
       ||  defined(XTVSER_FEATURE_LIVE_STREAMING)    \
       ||  res_type == F_RCM_RESOURCE_TYPE_DECODER
   #endif
        )
        {
            interesting_res_exist = XTRUE;
            break;
        }
    }

    if(!interesting_res_exist)
    {
        return XFALSE;
    }

    stat = RCM_FW_UTIL_GetIteratorForView(E_RCM_DEFAULT_VIEW_ID, XFALSE, 0, &itr, &iterator_token);
    XERR_OK_AB(stat);

    do
    {
        stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
        XERR_OK_AB(stat);

        if(num_returned > 0)
        {
            int             config_idx;
            JOB_REQUIREMENT job_requirement;
            RCM_JOB*        p_job;

            stat = JOBS_GetJobByHandle(job_handle, &p_job);
            XERR_OK_AB(stat);

            stat = JOB_GetRequiredResourcesOnly(p_job, &job_requirement);
            XERR_OK_AB(stat);

            for(config_idx = 0; config_idx < job_requirement.num_configs; ++config_idx)
            {
                RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_resources = &job_requirement.configs[config_idx].resources;

                for(i = 0; i < p_resources->num_assignments; i++)
                {
                    RCM_RESOURCE_TYPE   res_type = p_resources->resource_assignments[i].resource_identifier.
                        resource_type;

                    if(res_type == F_RCM_RESOURCE_TYPE_TUNER

#if defined(XTVSER_FEATURE_SIDELOADING_SUPPORT)                   \
                   ||  defined(XTVSER_FEATURE_STREAMING_SUPPORT) \
                   ||  defined(XTVSER_FEATURE_LIVE_STREAMING)
                                   ||  res_type == F_RCM_RESOURCE_TYPE_DECODER
#endif
                    )
                    {
                        XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG,
                                            "Job 0x%lx is waiting for resource type [%d]",
                                            job_handle,
                                            res_type);
                        result = XTRUE;
                        break;
                    }
                }
            }
        }
    } while(num_returned > 0 && result == XFALSE);

    XDEBUG_EXIT_POINT;

    stat = RCM_FW_UTIL_CloseIterator(&iterator_token, itr);
    XERR_OK_AB(stat);

    if(stat != XSTATUS_OK)
    {
        result = XFALSE;
    }

    return result;
}

PRVFUNC XSTATUS RIC_INTL_IsBeyondNominalEndTime(_in_ RCM_JOB*   p_job,
                                                _out_ XBOOL*    p_is_beyon_nominal_end_time)
{
    XTIME                   currentTime;
    XULONG                  startTime;
    XULONG                  endTime;
    XSTATUS                 stat = X_OK;
    RCM_JOB_PROPERTY_VALUE  propValue;

    XDEBUG_DEFINE_FUNC(IsBeyondNominalEndTime)

    stat = TDATE_GetCurrent(&currentTime);
    XERR_OK_AB(stat);

    /* get the time scale of the conflict -
	   the new booked event start and end time */
    stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
    XERR_OK_AB(stat);
    startTime = propValue.value.ulongVal;

    stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
    XERR_OK_AB(stat);
    endTime = startTime + MSEC_DURATION_TO_SEC(propValue.value.ulongVal);

    if((currentTime.time + MSEC_DURATION_TO_SEC(currentTime.milli)) > endTime)
    {
        *p_is_beyon_nominal_end_time = XTRUE;
    }
    else
    {
        *p_is_beyon_nominal_end_time = XFALSE;
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL RIC_INTL_IsChannelChange(_in_ ResImmConf_t*  p_this)
/*!<
   \Description: returns TRUE if the conflict triggering involved channel
   change rule violation, FALSE otherwise
   \Parameters:
   \- p_this : The conflict
   \Returns: XTRUE or XFALSE
 \*---------------------------------------------------------------------------*/
{
    return CAST2BOOL(p_this->ric_info.prev_live_in_channel_change != XRCM_JOB_HANDLE_ILLEGAL);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL RIC_INTL_IsLiveAssign(_in_ ResImmConf_t*  p_this)
/*!<
   \Description: returns TRUE if the conflict was triggered by trying to assign
                                resources to a live job, XFALSE otherwise
   \Parameters:
   \- p_this : The conflict
   \Returns: XTRUE or XFALSE
 \*---------------------------------------------------------------------------*/
{
    return CAST2BOOL(p_this->ric_info.job_in_assign_type == E_RCM_JOB_TYPE_LIVE);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RIC_INTL_GetMonitoredJobs(_in_ ResImmConf_t*          p_this,
                                          _out_ MONITORED_JOB_SET*    p_monitored_job_set,
                                          _out_ XRCM_JOB_HANDLE*      p_forceTune_job)
{

    XSTATUS                 stat = X_OK;
    XSTATUS                 itr_stat = X_ERROR;
    XSTATUS                 ref_stat = X_ERROR;
    RCM_JOB_PROPERTY_VALUE  job_prop_val;
    RCM_JOB*                p_job = 0;
    XRCM_JOB_HANDLE         monitored_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
    VIEW_REFERENCE*         p_view_ref = 0;
    OBC_READ_ITERATOR       itr = XNULL;
    int                     num_returned = 0;
	XULONG					temp_ulong = 0;
    XBOOL                   is_dirty = XFALSE;
    XBOOL                   temp_bool_property = XFALSE;
    RCM_JOB_TYPE            job_type;

    XDEBUG_DEFINE_FUNC(RIC_INTL_GetMonitoredJobs)
    /* Safe init*/
    p_monitored_job_set->num_jobs = 0;
    *p_forceTune_job = XRCM_JOB_HANDLE_ILLEGAL;

    ref_stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_LIVE_JOBS_VIEW_ID, &p_view_ref);
    XERR_OK_AB(ref_stat);

    itr_stat = OBC_View_GetIterator(p_this->ric_info.obc, p_view_ref->view, &itr);
    XERR_OK_AB(itr_stat);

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

        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);

        switch(job_type)
        {
            case E_RCM_JOB_TYPE_LIVE:
                {
                    stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_PROTECTED, PROP_USE_ILLEGAL, &temp_bool_property);
                    XERR_OK_AB(stat);

                    if(!temp_bool_property)
                    {
                        break;
                    }

                    stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &temp_bool_property);
                    XERR_OK_AB(stat);

                    if(temp_bool_property)
                    {
                        break;
                    }

                    stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &temp_bool_property);
                    XERR_OK_AB(stat);

                    if(temp_bool_property)
                    {
                        break;
                    }

                    stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &job_prop_val);
                    XERR_OK_AB(stat);

                    if((job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR) == 0)
                    {
                        break;
                    }

                    if(job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_FORCE_TUNE)
                    {
                        stat = JOB_GetPropBool(p_job, E_LIVE_PROP_FORCE_PROCESSED, PROP_USE_ILLEGAL, &temp_bool_property);
                        XERR_OK_AB(stat);

                        if(!temp_bool_property)
                        {
                            *p_forceTune_job = monitored_job_hndl;
                        }
                    }

                    p_monitored_job_set->jobs[p_monitored_job_set->num_jobs] = monitored_job_hndl;
                    p_monitored_job_set->num_jobs++;
                }
                break;

#if defined(XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_LIVE_STREAMING)
            case E_RCM_JOB_TYPE_STREAMING:
                {
                    RCM_STREAMING_TYPE  streaming_type = E_RCM_STREAMING_TYPE_UNDEF;

                    stat = RCM_FW_UTIL_GetUI32Property(p_job,
                                                       E_STREAMING_JOB_PROP_STREAMING_TYPE,
                                                       &temp_ulong);
					streaming_type = (RCM_STREAMING_TYPE)temp_ulong;
					
                    XERR_OK_AB(stat);

                    if(streaming_type == E_RCM_STREAMING_TYPE_RAW_LIVE
                   ||  streaming_type == E_RCM_STREAMING_TYPE_ENCODED_LIVE)
                    {
                        p_monitored_job_set->jobs[p_monitored_job_set->num_jobs] = monitored_job_hndl;
                        p_monitored_job_set->num_jobs++;
                    }
                }
                break;
#endif
            default:
                break;
        }

    } while(num_returned > 0);

    /* Clean up */
    if(itr_stat == X_OK)
    {
        OBC_View_ReleaseIterator(itr);
    }

    if(ref_stat == X_OK)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RIC_INTL_NotifyToCheckFutureConflicts(void)
{
    XSTATUS stat = X_OK;
    XMSG    xmsg;

    XDEBUG_DEFINE_FUNC(RIC_INTL_NotifyToCheckFutureConflicts)

    xmsg.XCLASS = XTVSER_MSG_CLASS;
    xmsg.XTYPE = E_RCM_NOTIFY_INTERNAL_SELF_CHECKING;

    /* Send notification to RCM */
    stat = RCM_SendMessage(&xmsg);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RIC_INTL_NotifyEPG(_in_ ResImmConf_t*          p_this,
                                   _in_ XRCM_CONFLICT_HANDLE   conf_handle,
                                   _in_ XNOTIFY_TYPE           notify_type)
{
    XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(RIC_INTL_NotifyEPG)

    stat = RIC_INTL_GetEPGInfo(p_this);
    XERR_OK_AB(stat);

    stat = RCM_FW_UTIL_NotifyEpg(conf_handle, notify_type, gs_ric_epg_client_id, &gs_ric_dest_locator);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RIC_INTL_GetEPGInfo(_in_ ResImmConf_t*  p_this)
{
    XSTATUS     stat = X_OK;
    RCM_JOB*    p_monitored_job = 0;
    XULONG      epg_dest_id = 0;

    XDEBUG_DEFINE_FUNC(RIC_INTL_GetEPGInfo)
    /* Check if conflict already got the EPG client ID */
    if(gs_ric_epg_client_id == XCLIENT_ILLEGAL_ID)
    {
        XRCM_RESOLVER_PARAMS_HANDLE Resolver_params;

        /* Get the destination of the monitored job. That is also the destination
		   of the EPG that will be notified of the conflict.
		   There must be a valid monitored job that is about to lose, otherwise we wouldn't
		        be sending a conflict notification to the EPG. */
        XDEBUG_ASSERT(p_this->ric_info.monitored_job_set.num_jobs > 0);

        stat = JOBS_GetJobByHandle(p_this->ric_info.monitored_job_set.jobs[0], &p_monitored_job);
        XERR_OK_AB(stat);

        /* Set file global DestLocator */
        stat = JOB_GetAssociatedDisplay(p_monitored_job, &gs_ric_dest_locator);
        XERR_OK_AB(stat);

        /* Get EPG destination */
        stat = RCM_DEST_LOCATOR_ReadDestination(&gs_ric_dest_locator, &epg_dest_id);
        XERR_OK_AB(stat);

        /* Set file globals EpgClientId and Resolver_params */
        stat = RCM_GetResolverByDestination(epg_dest_id, &gs_ric_epg_client_id, &Resolver_params);
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RIC_INTL_IsUpdateDue2ChannleChangeOnSameService(_in_ XRCM_JOB_HANDLE            monitored_hndl,
                                                                _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                                                _out_ XBOOL*                    p_cc_same_service)
{

    XSTATUS                 stat = X_OK;
    RCM_JOB_TYPE            job_type;
    RCM_JOB*                p_job;
    int                     i = 0;
    RCM_JOB_PROPERTY_VALUE  job_prop_val;

    XDEBUG_DEFINE_FUNC(RIC_INTL_IsUpdateDue2ChannleChangeOnSameService)

    * p_cc_same_service = XFALSE;

    if((p_info->coordinator_info.cause == F_RCM_CONFLICT_CAUSE_ASSIGN)
   &&  (p_info->rm_info.type == E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES))
    {
        /* Check if this is a live job.*/
        stat = JOBS_GetJobByHandle(p_info->coordinator_info.job_handle, &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);

        if(job_type == E_RCM_JOB_TYPE_LIVE)
        {
            for(i = 0; i < p_info->rm_info.info.violated_set.num_violated_rules; i++)
            {
                if(p_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_CHANNEL_CHANGE)
                {
                    /* Get monitored information.*/
                    stat = JOB_GetProp(p_job, E_LIVE_PROP_STRATEGY, PROP_USE_ILLEGAL, &job_prop_val);
                    XERR_OK_AB(stat);

                    if((job_prop_val.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR) != 0)
                    {
                        stat = JOBS_IsSameService(monitored_hndl,
                                                  p_info->coordinator_info.job_handle,
                                                  p_cc_same_service);
                        XERR_OK_AB(stat);

                        XDEBUG_LOW_REPORT_2(0u,
                                            "current monitored job 0x%lx new live job on same service 0x%lx",
                                            monitored_hndl,
                                            p_info->coordinator_info.job_handle);
                    }
                }
            }
        }

    }

    XDEBUG_EXIT_POINT;
    return stat;
}   /* if p_info->rm_info.info.violated_set.violated_rules[i].rule_id == E_AP_CONFLICT_CHANNEL_CHANGE*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RIC_INTL_UpdateConflictWithNewLiveOnSameService(_in_ XRCM_JOB_HANDLE    old_live_job,
                                                                _in_ XRCM_JOB_HANDLE    new_live_job)
{

    XSTATUS     stat = X_OK;
    XBOOL       is_protected = XFALSE;
    XBOOL       is_boosted = XFALSE;
    XBOOL       is_terminated = XFALSE;
    XBOOL       is_force_processed = XFALSE;
    RCM_JOB*    p_job = 0;

    XDEBUG_DEFINE_FUNC(RIC_INTL_UpdateConflictWithNewLiveOnSameService)
    /* CQ93810, The PROTECTED property of the new live should be the same as of the old live.
	   Later CQs - New live job on same tuner should copy other attributes of the
	   old live. Copy "Boosted", "Force Processed" and "Term".
	 */
    stat = JOBS_GetJobByHandle(old_live_job, &p_job);
    XERR_OK_AB(stat);

    /* Copy "Terminated" flag from old live */
    stat = JOB_GetPropBool(p_job, E_LIVE_JR_TERM, PROP_USE_ILLEGAL, &is_terminated);
    XERR_OK_AB(stat);
    stat = RCM_FW_UTIL_UpdateJobBoolProp(new_live_job, E_LIVE_JR_TERM, is_terminated);
    XERR_OK_AB(stat);

    /* Copy "Force processed" flag from old live */
    stat = JOB_GetPropBool(p_job, E_LIVE_PROP_FORCE_PROCESSED, PROP_USE_ILLEGAL, &is_force_processed);
    XERR_OK_AB(stat);
    stat = RCM_FW_UTIL_UpdateJobBoolProp(new_live_job, E_LIVE_PROP_FORCE_PROCESSED, is_force_processed);
    XERR_OK_AB(stat);

    /* Copy "boosted" flag from old live */
    stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_BOOSTED, PROP_USE_ILLEGAL, &is_boosted);
    XERR_OK_AB(stat);
    stat = RCM_FW_UTIL_UpdateJobBoolProp(new_live_job, E_LIVE_PROP_IS_BOOSTED, is_boosted);
    XERR_OK_AB(stat);

    /* Copy "protected" flag from old live */
    stat = JOB_GetPropBool(p_job, E_LIVE_PROP_IS_PROTECTED, PROP_USE_ILLEGAL, &is_protected);
    XERR_OK_AB(stat);
    stat = RCM_FW_UTIL_UpdateJobBoolProp(new_live_job, E_LIVE_PROP_IS_PROTECTED, is_protected);
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_6(0u,
                        "old live 0x%lx new live 0x%lx jr_term %d force processed %d boosted %d protected %d",
                        old_live_job,
                        new_live_job,
                        is_terminated,
                        is_force_processed,
                        is_boosted,
                        is_protected);

    if(is_protected == XTRUE)
    {
        /* set old live to not protected */
        stat = RCM_FW_UTIL_UpdateJobBoolProp(old_live_job, E_LIVE_PROP_IS_PROTECTED, XFALSE);
        XERR_OK_AB(stat);

        /* CQ 95595 - ensure that the old live is not boosted anymore,
		   in case that EPG will close the conflict session without commit any
		   resolution.*/
        stat = RCM_FW_UTIL_UpdateJobBoolProp(old_live_job, E_LIVE_PROP_IS_BOOSTED, XFALSE);
        XERR_OK_AB(stat);
        XDEBUG_LOW_REPORT_1(0u, "old job 0x%lx is not protected and not boosted any more", old_live_job);
    }

    stat = RCM_FW_UTIL_UpdateJobBoolProp(new_live_job, E_LIVE_PROP_IS_CC_SAME_SERVICE, XTRUE);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RIC_INTL_IsInfoRelevant(ResImmConf_t*                   res_imm_conf,
                                        CONFLICT_CONSTRUCTION_INFO*     p_info,
                                        XBOOL*                          p_is_info_relevant)
{
    XSTATUS stat = XSTATUS_OK;
    XDEBUG_DEFINE_FUNC(RIC_INTL_IsInfoRelevant)

    * p_is_info_relevant = XFALSE;

    if(p_info->construction_type == E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL)
    {
        stat = RIC_INTL_IsInternalConfCauseInfoRelevant(res_imm_conf,
                                                        p_info->construction_info.p_internal_info,
                                                        p_is_info_relevant);
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;
    if(stat != XSTATUS_OK)
    {
        *p_is_info_relevant = XFALSE;
    }

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_IsInternalConfCauseInfoRelevant(ResImmConf_t*               res_imm_conf,
                                                         EXTENDED_CONFLICT_INFO*     p_conf_cause_info,
                                                         XBOOL*                      p_is_info_relevant)
{
    XSTATUS stat = XSTATUS_OK;
    XDEBUG_DEFINE_FUNC(RIC_INTL_IsInternalConfCauseInfoRelevant);

    *p_is_info_relevant = XFALSE;

    switch(p_conf_cause_info->coordinator_info.cause)
    {
        case F_RCM_CONFLICT_CAUSE_ASSIGN:
            {

                switch(p_conf_cause_info->rm_info.type)
                {
                    case E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES:
                        {
                            *p_is_info_relevant = XTRUE;

        #ifdef XTVSER_FEATURE_SHARING_FRONTEND_IN_B2B_RECORDING
                            int                             i;
                            PRE_ASSIGN_RULE_VIOLATION_SET*  violated_set = &p_conf_cause_info->rm_info.info.violated_set;

                            for(i = 0; i < violated_set->num_violated_rules; i++)
                            {
                                if(violated_set->violated_rules[i].rule_id == E_AP_CONFLICT_SPECIAL_RULE_2_RECORDING_IN_STANDBY)
                                {
                                    *p_is_info_relevant = XFALSE;
                                }
                            }
        #endif
                        }
                        break;

                    case E_RM_CONF_INFO_TYPE_NO_RESOURCES:
                        {
                            RM_RESOURCE_CONFIGURATION_CONFLICT_INFO*    p_configs = &p_conf_cause_info->rm_info.info.
                                conf_configs.configurations[0];
                            int                                         i = 0;
                            XUCHAR                                      no_of_resources;

                            XULONG                                      req_resources = F_RCM_RESOURCE_TYPE_NONE;
                            RCM_JOB_TYPE                                job_type;

                            stat = JOB_GetTypeByHandle(p_conf_cause_info->coordinator_info.job_handle, &job_type);
                            XERR_OK_AB(stat);

                            switch(job_type)
                            {

            #if defined(XTVSER_FEATURE_LIVE_STREAMING) || defined(XTVSER_FEATURE_STREAMING_SUPPORT)

                                case E_RCM_JOB_TYPE_STREAMING:
                                    break;
            #endif

                                default:
                                    {
                                        stat = RCM_FW_UTIL_GetRequiredResources(p_conf_cause_info->coordinator_info.job_handle,
                                                                                &req_resources,
                                                                                &no_of_resources);
                                        XERR_OK_AB(stat);

                                        for(; i < p_configs[0].list_size; ++i)
                                        {
                                            if((req_resources & p_configs[0].resources_list[i]) != 0)
                                            {
                                                *p_is_info_relevant = XTRUE;
                                                break;
                                            }
                                        }
                                    }
                            }
                        }
                        break;

                    case E_RM_CONF_INFO_TYPE_UNDEF:
                        {
                            RCM_JOB_TYPE    job_type;

                            stat = JOB_GetTypeByHandle(p_conf_cause_info->coordinator_info.job_handle, &job_type);
                            XERR_OK_AB(stat);

                            /* CODE REVIEW: this comes to simulate the old code, but I don't understand why should
							   the conflict be interesting if E_RM_CONF_INFO_TYPE_UNDEF is returned from the RM (i.e. no
							   conflict). Should be checked if in the old code we could not have ignored this case instead
									of defining E_TUNER_IMM_CONFLICT_REASON_ASSIGN_NEW_LIVE*/
                            if(job_type == E_RCM_JOB_TYPE_LIVE)
                            {
                                *p_is_info_relevant = XTRUE;
                            }
                        }
                        break;

                    default:
                        break;
                }
            }
            break;

        case F_RCM_CONFLICT_CAUSE_RELEASE:
            {
                if(RIC_INTL_IsInterestingResourcesReleased(p_conf_cause_info->coordinator_info.p_released_resources) == XTRUE)
                {
                    *p_is_info_relevant = XTRUE;
                }
            }
            break;

        case F_RCM_CONFLICT_CAUSE_JOB_DESTROYED:
            {
                switch(p_conf_cause_info->coordinator_info.destruction_code)
                {
                    case E_DESTROY_JOB_CODE_RECORDING:
        #ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

                    case E_DESTROY_JOB_CODE_TRANSCODE:
        #endif
        #if defined(XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_LIVE_STREAMING)

                    case E_DESTROY_JOB_CODE_STREAMING:
        #endif
                        {
                            *p_is_info_relevant = XTRUE;
                        }
                        break;

                    default:
                        break;
                }
            }
            break;

        case F_RCM_CONFLICT_CAUSE_JOBS_UPDATE:
        case F_RCM_CONFLICT_CAUSE_JOB_CREATED:
        case F_RCM_CONFLICT_CAUSE_SELF_CHECKING:
        case F_RCM_CONFLICT_CAUSE_WATCHER:
        case F_RCM_CONFLICT_CAUSE_SET_PRIORITY:
            {
                *p_is_info_relevant = XTRUE;
            }
            break;

        case F_RCM_CONFLICT_CAUSE_RESOURCE_UPDATE:
        case F_RCM_CONFLICT_CAUSE_SYSTEM_UPDATE:
            break;

        default:
            break;
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RIC_INTL_IsExternalInfoRelevant(ResImmConf_t*                           res_imm_conf,
                                                CONFLICT_EXTERNAL_CONSTRUCTION_INFO*    p_external_info,
                                                XBOOL*                                  p_is_info_relevant)
{
    XSTATUS stat = XSTATUS_OK;
    XDEBUG_DEFINE_FUNC(RIC_INTL_IsExternalInfoRelevant);

    *p_is_info_relevant = XFALSE;

    switch(p_external_info->p_info->conflict_type)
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

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_InitConflict(ResImmConf_t*                   res_imm_conf,
                                      CONFLICT_CONSTRUCTION_INFO*     p_info)
{
    XSTATUS                     stat = XSTATUS_OK;
    JOB_PROP_INFO               job_prop_info;
    EXTENDED_CONFLICT_INFO*     p_extended_info = p_info->construction_info.p_internal_info;

    XDEBUG_DEFINE_FUNC(RIC_INTL_InitConflict);

    res_imm_conf->ric_info.query_handle = XRCM_QUERY_HANDLE_ILLEGAL;
    res_imm_conf->ric_info.state = E_RIC_STATE_UNDEF;
    res_imm_conf->ric_info.res_denied = XFALSE;
    res_imm_conf->ric_info.same_service_with_live = XFALSE;
    res_imm_conf->ric_info.job_in_assign = XRCM_JOB_HANDLE_ILLEGAL;
    res_imm_conf->ric_info.prev_live_in_channel_change = XRCM_JOB_HANDLE_ILLEGAL;
    res_imm_conf->ric_info.job_in_assign_type = E_RCM_JOB_TYPE_UNDEF;
    res_imm_conf->ric_info.p_affecting_jobs_view_ref = 0;
    res_imm_conf->ric_info.p_dependent_jobs_view_ref = 0;
    res_imm_conf->ric_info.p_active_recordings_view_ref = 0;

    //	res_imm_conf->ric_info.p_imm_algo_context->req_resource_type = F_RCM_RESOURCE_TYPE_TUNER;
    //res_imm_conf->ric_info.open_views = F_OPEN_VIEWS_NONE;
    res_imm_conf->ric_info.monitored_job_set.num_jobs = 0;

    stat = RCM_CONTEXT_GetCurrentOBC(&res_imm_conf->ric_info.obc);
    XERR_OK_AB(stat);

    /* Set the use handles for E_REC_PROP_TUNER_CONF_DATA property.*/
    job_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    job_prop_info.prop = E_REC_PROP_TUNER_CONF_DATA;

    stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);
    res_imm_conf->ric_info.rec_job_prop_handle[0] = job_prop_info.propItemHandle;

    stat = JOBS_GetPropItemHandle(E_RCM_JOB_TYPE_RECORDING, &job_prop_info);
    XERR_OK_AB(stat);
    res_imm_conf->ric_info.rec_job_prop_handle[1] = job_prop_info.propItemHandle;

    /* set the selector variable to 0.*/
    res_imm_conf->ric_info.current_use_handle = 0;

    switch(p_extended_info->coordinator_info.cause)
    {
        case F_RCM_CONFLICT_CAUSE_ASSIGN:
            {
                XUCHAR      no_of_resources;
                RCM_JOB*    p_job;

                res_imm_conf->ric_info.job_in_assign = p_extended_info->coordinator_info.job_handle;

                XDEBUG_ASSERT(res_imm_conf->ric_info.job_in_assign != XRCM_JOB_HANDLE_ILLEGAL);

                stat = JOBS_GetJobByHandle(res_imm_conf->ric_info.job_in_assign, &p_job);
                XERR_OK_AB(stat);

                stat = JOB_GetType(p_job, &(res_imm_conf->ric_info.job_in_assign_type));
                XERR_OK_AB(stat);

                stat = RCM_FW_UTIL_GetRequiredResources(p_extended_info->coordinator_info.job_handle,
                                                        &res_imm_conf->ric_info.req_resource_type,
                                                        &no_of_resources);

                switch(p_extended_info->rm_info.type)
                {
                    case E_RM_CONF_INFO_TYPE_PRE_ASSIGN_RULES:
                        {
                            int i;

                            res_imm_conf->ric_info.res_denied = XTRUE;

                            for(i = 0; i < p_extended_info->rm_info.info.violated_set.num_violated_rules; i++)
                            {
                                if(p_extended_info->rm_info.info.violated_set.violated_rules[i].rule_id ==
                                       E_AP_CONFLICT_CHANNEL_CHANGE)
                                {
                                    res_imm_conf->ric_info.prev_live_in_channel_change = p_extended_info->rm_info.info.violated_set.violated_rules[i].jobs[0];
                                }
                                else if(p_extended_info->rm_info.info.violated_set.violated_rules[i].rule_id ==
                                            E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE)
                                {
                                    res_imm_conf->ric_info.same_service_with_live = XTRUE;
                                    XDEBUG_LOW_REPORT_0(0u, "E_AP_CONFLICT_SPECIAL_RULE_2_RECORDINGS_SAME_SERVICE_WITH_LIVE");
                                }
                            }
                        }
                        break;

                    case E_RM_CONF_INFO_TYPE_NO_RESOURCES:
                        {
                            res_imm_conf->ric_info.res_denied = XTRUE;
                        }
                        break;

                    default:
                        break;
                }
            }   //F_RCM_CONFLICT_CAUSE_ASSIGN
            break;

        case F_RCM_CONFLICT_CAUSE_RELEASE:
            {
                RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_resources_released = p_extended_info->coordinator_info.
                    p_released_resources;
                int                                 i;

                for(i = 0; i < p_resources_released->num_assignments; i++)
                {
                    RCM_RESOURCE_TYPE   res_type = p_resources_released->resource_assignments[i].resource_identifier.
                        resource_type;

                    res_imm_conf->ric_info.req_resource_type |= res_type;
                }
            }   //F_RCM_CONFLICT_CAUSE_RELEASE
            break;

        case F_RCM_CONFLICT_CAUSE_SET_PRIORITY:
            {
                XUCHAR  no_of_resources;

                stat = RCM_FW_UTIL_GetRequiredResources(p_extended_info->coordinator_info.job_handle,
                                                        &res_imm_conf->ric_info.req_resource_type,
                                                        &no_of_resources);
            }
            break;

        case F_RCM_CONFLICT_CAUSE_JOB_DESTROYED:
        case F_RCM_CONFLICT_CAUSE_JOB_CREATED:
        case F_RCM_CONFLICT_CAUSE_JOBS_UPDATE:
        case F_RCM_CONFLICT_CAUSE_SELF_CHECKING:
        case F_RCM_CONFLICT_CAUSE_WATCHER:
            {
    #if defined(XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined(XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_LIVE_STREAMING)
                res_imm_conf->ric_info.req_resource_type = F_RCM_RESOURCE_TYPE_TUNER | F_RCM_RESOURCE_TYPE_DECODER;
    #else
                res_imm_conf->ric_info.req_resource_type = F_RCM_RESOURCE_TYPE_TUNER;
    #endif
            }
            break;

        default:
            break;

    }

    XDEBUG_EXIT_POINT;
    return X_OK;
}

PRVFUNC XSTATUS RIC_INTL_CheckIsConflictForMonitoredJob(_in_ ResImmConf_t*          p_this,
                                                        _out_ MONITORED_JOB_SET*    p_monitored_job_set,
                                                        _out_ XRCM_JOB_HANDLE*      p_forceTune_job,
                                                        _out_ XBOOL*                p_is_conflict_raised)
{
    XSTATUS         stat = X_OK;
    int             i;
    RCM_JOB_TYPE    job_type;

    XDEBUG_DEFINE_FUNC(RIC_INTL_CheckIsConflictForMonitoredJob)
    /* Safe init*/
    * p_is_conflict_raised = XFALSE;

    stat = RIC_INTL_GetMonitoredJobs(p_this, p_monitored_job_set, p_forceTune_job);
    XERR_OK_AB(stat);

    if(p_monitored_job_set->num_jobs > 0 && !RIC_INTL_IsLiveAssign(p_this) && !FF_IsFastForwardActive())
    {
        p_this->ric_info.monitored_job_set = *p_monitored_job_set;

        /* Check if there is a conflict with the monitored job in the next FF_TIME_PERIOD + FF_MARGIN */
        stat = RIC_RunFastForwardAlgorithm(p_monitored_job_set,
                                           p_this->ric_info.rec_job_prop_handle[p_this->ric_info.current_use_handle],
                                           p_this->ric_info.obc,
                                           XFALSE,
                                           XNULL,   /* XNULL if dummy_job_needed = XFALSE */
                                           FF_TIME_PERIOD + FF_MARGIN,
                                           p_is_conflict_raised);
        XERR_OK_AB(stat);

        if(*p_is_conflict_raised == XTRUE)
        {
            /* Set job to not-protected. This is done when the conflict arises,
	            * so if EPG cancels live, the job is unboosted and not protected.
	            * It can return to be protected if the conflict is resolved.
	            */
            for(i = 0; i < p_monitored_job_set->num_jobs; i++)
            {
                stat = JOB_GetTypeByHandle(p_monitored_job_set->jobs[i], &job_type);
                XERR_OK_AB(stat);

                if(job_type == E_RCM_JOB_TYPE_LIVE)
                {
                    stat = RCM_FW_UTIL_UpdateJobBoolProp(p_monitored_job_set->jobs[i],
                                                         E_LIVE_PROP_IS_PROTECTED,
                                                         XFALSE);
                    XERR_OK_AB(stat);
                }
            }

            /*Register the conflict in the CM. This function gives the
             		 conflict its external handle that will be send to the EPG. */
            stat = CONFLICT_RegisterInCM((CONFLICT*) p_this);
            XERR_OK_AB(stat);

            stat = RIC_INTL_NotifyEPG(p_this, p_this->abstract_conflict.external_handle, E_XRCM_NOTIFY_CONFLICT_OPENED);
            XERR_OK_AB(stat);

            for(i = 0; i < p_monitored_job_set->num_jobs; i++)
            {
                stat = JOB_GetTypeByHandle(p_monitored_job_set->jobs[i], &job_type);
                XERR_OK_AB(stat);

                if(job_type == E_RCM_JOB_TYPE_LIVE)
                {
                    stat = RCM_FW_UTIL_UpdateJobBoolProp(p_monitored_job_set->jobs[i], E_LIVE_PROP_IS_BOOSTED, XTRUE);
                    XERR_OK_AB(stat);
                }
            }
        }
        else
        {
            for(i = 0; i < p_monitored_job_set->num_jobs; i++)
            {
                stat = JOB_GetTypeByHandle(p_monitored_job_set->jobs[i], &job_type);
                XERR_OK_AB(stat);

                if(job_type == E_RCM_JOB_TYPE_LIVE)
                {
                    stat = RCM_FW_UTIL_UpdateJobBoolProp(p_monitored_job_set->jobs[i],
                                                         E_LIVE_PROP_IS_FAKE_BOOSTED,
                                                         XTRUE);
                    XERR_OK_AB(stat);
                }
            }
        }
    }

    XDEBUG_EXIT_POINT;

    return X_OK;
}

PRVFUNC XSTATUS RIC_INTL_UpdateInternal(_in_ CONFLICT*                  p_conflict,
                                        _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                        _in_ XBOOL                      suppress_msg)
{

    XSTATUS         stat = X_OK;
    ResImmConf_t*   p_this = (ResImmConf_t*) p_conflict;
    XBOOL           is_conflicted = XFALSE;
    XBOOL           affecting_view_changed = XFALSE;
    XBOOL           dependent_view_changed = XFALSE;
    XNOTIFY_TYPE    notify_type = E_XNOTIFY_TYPE_EXTERNAL_FIRST;
    XBOOL           notification_required = XFALSE;
    int             current_use_handle = 0;
    int             other_use_handle = 0;
    XBOOL           is_update_relevant = XTRUE;
    XBOOL           is_live_still_relevant = XTRUE;
    XBOOL           cc_same_service = XFALSE;
    XSTATUS         disable_disk_stat = X_ERROR;
    E_RIC_ACTION    action = E_RIC_ACTION_UNDEF;
    XUSHORT         loop = 0;

    XDEBUG_DEFINE_FUNC(RIC_INTL_UpdateInternal)

    if((p_this->ric_info.state == E_RIC_STATE_UNDEF)
                                               ||  (p_this->ric_info.state == E_RIC_STATE_REFERENCED_RESOLVED)
                                               ||  (p_this->ric_info.state == E_RIC_STATE_TERMINATED))
    {
        XDEBUG_LOW_REPORT_3(0u,
                            "UpdateInternal is not relevant for conflict handle external 0x%x internal 0x%x State = %d",
                            p_conflict->external_handle,
                            p_conflict->internal_handle,
                            p_this->ric_info.state);
        return X_OK;
    }

    if(p_info != XNULL)
    {
        XDEBUG_LOW_REPORT_1(0u, "The cause for the update is 0x%x", p_info->coordinator_info.cause);

        stat = RIC_INTL_IsUpdateDue2ChannleChangeOnSameService(p_this->ric_info.monitored_job_set.jobs[0],
                                                               p_info,
                                                               &cc_same_service);
        XERR_OK_AB(stat);

        if(cc_same_service == XTRUE)
        {
            stat = RIC_INTL_UpdateConflictWithNewLiveOnSameService(p_this->ric_info.monitored_job_set.jobs[0],
                                                                   p_info->coordinator_info.job_handle);
            XERR_OK_AB(stat);

            /* Set the new live as the monitor-live-job of this open conflict */
            p_this->ric_info.monitored_job_set.jobs[0] = p_info->coordinator_info.job_handle;

            XDEBUG_LOW_REPORT_2(0u,
                                "Channel change conflict replace monitored job is replaced by a new live on same service. monitored job =  0x%lx new live = 0x%lx",
                            p_this->ric_info.monitored_job_set.jobs[0],
                                p_info->coordinator_info.job_handle);

            /* There is no need to continue with the update */
            is_update_relevant = XFALSE;
        }   /* is same service. */

        /* if it is not channel change on same service*/
        else
        {
            if(FF_IsFastForwardActive() == XTRUE)
            {
                is_update_relevant = XFALSE;
            }
            else
            {
                if(p_info->coordinator_info.cause == F_RCM_CONFLICT_CAUSE_JOBS_UPDATE)
                {
                    int i = 0;

                    for(i = 0; i < p_info->jobs_info.p_update_session->actual_size; ++i)
                    {
                        if(p_info->jobs_info.p_update_session->update[i].effect != E_JOB_PRIORTY_EFFECT_UNCHANGED)
                        {
                            break;
                        }
                    }

                    /* If all update effects are E_JOB_PRIORTY_EFFECT_UNCHANGED then
		   there is no need to continue processing this function.*/
                    if(i == p_info->jobs_info.p_update_session->actual_size)
                    {
                        is_update_relevant = XFALSE;
                    }
                }
            }

            for(loop = 0; loop < p_this->ric_info.monitored_job_set.num_jobs; loop++)
            {
                RCM_JOB*        p_job;
                XRCM_JOB_HANDLE job_handle = p_this->ric_info.monitored_job_set.jobs[loop];

                stat = JOBS_GetJobByHandle(job_handle, &p_job);

                if(stat == XSTATUS_OK_NO_SUCH_JOB)
                {
                    XDEBUG_LOW_REPORT_1(0u, "job 0x%lx does not exists any more", job_handle);
                    is_live_still_relevant = XFALSE;
                    stat = X_OK;
                    break;
                }
                else
                {
                    XBOOL   is_holding = XFALSE;

                    stat = RCM_FW_UTIL_IsJobLogicallyHoldingItsResource(job_handle, &is_holding);
                    XERR_OK_AB(stat);

                    /* If the monitored job doesn't hold a tuner logically - the conflict is resolved. */
                    if(!is_holding)
                    {
                        XDEBUG_LOW_REPORT_1(0u, "monitored job 0x%lx doesn't hold a tuner any more", job_handle);
                        is_live_still_relevant = XFALSE;
                        break;
                    }
                }
            }
        }
    }

    if(is_live_still_relevant == XFALSE)
    {
        XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->ric_info.state);
        p_this->ric_info.state = RIC_INTL_CalculateNewState(p_this, E_RIC_INP_LIVE_TERM, &action);
        XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->ric_info.state);

        if(action == E_RIC_ACTION_SEND_RESOLVED_NOTIFICATION)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sending resolve notification");

            stat = RIC_INTL_NotifyEPG(p_this,
                                      p_this->abstract_conflict.external_handle,
                                      E_XRCM_NOTIFY_CONFLICT_RESOLVED);
            XERR_OK_AB(stat);
        }
        else
        {
            XDEBUG_ASSERT(action == E_RIC_ACTION_UNDEF);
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

    current_use_handle = p_this->ric_info.current_use_handle;
    other_use_handle = (current_use_handle + 1) % 2;

    /* Set p_this to use the other_handle in the FF algorithm */
    p_this->ric_info.current_use_handle = other_use_handle;

    disable_disk_stat = DISK_EnableBlindAssignment();

    XDEBUG_ASSERT(FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING));

    /* The FF algorithm will update the affecting/dependent views if needed.*/
    stat = RIC_RunFastForwardAlgorithm(&p_this->ric_info.monitored_job_set,
                                       p_this->ric_info.rec_job_prop_handle[p_this->ric_info.current_use_handle],
                                       p_this->ric_info.obc,
                                       XFALSE,
                                       XNULL,   /* XNULL if dummy_job_needed = XFALSE */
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
        XDEBUG_LOW_REPORT_1(0u, "Current state is %d", p_this->ric_info.state);
        p_this->ric_info.state = RIC_INTL_CalculateNewState(p_this, E_RIC_INP_CONFLICT_SITUATION_ENDED, &action);
        XDEBUG_LOW_REPORT_1(0u, "New state is %d", p_this->ric_info.state);

        if(action == E_RIC_ACTION_REPROTECT_MONITORED_JOB)
        {
            for(loop = 0; loop < p_this->ric_info.monitored_job_set.num_jobs; loop++)
            {
                stat = RCM_FW_UTIL_UpdateJobBoolProp(p_this->ric_info.monitored_job_set.jobs[loop],
                                                     E_LIVE_PROP_IS_PROTECTED,
                                                     XTRUE);
                XDEBUG_LOW_REPORT_1(0u, "Reprotect monitored job 0x%lx", p_this->ric_info.monitored_job_set.jobs[loop]);
            }
        }
        else if(action == E_RIC_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sending resolve notification");
            notify_type = E_XRCM_NOTIFY_CONFLICT_RESOLVED;
            notification_required = XTRUE;

            for(loop = 0; loop < p_this->ric_info.monitored_job_set.num_jobs; loop++)
            {
                /* Unboosting the monitored job*/
                XDEBUG_LOW_REPORT_1(0u,
                                    "Unboosting and reprotecting monitored job 0x%lx",
                                    p_this->ric_info.monitored_job_set.jobs[loop]);
                stat = RCM_FW_UTIL_UpdateJobBoolProp(p_this->ric_info.monitored_job_set.jobs[loop],
                                                     E_LIVE_PROP_IS_BOOSTED,
                                                     XFALSE);
                XERR_OK_AB(stat);

                stat = RCM_FW_UTIL_UpdateJobBoolProp(p_this->ric_info.monitored_job_set.jobs[loop],
                                                     E_LIVE_PROP_IS_PROTECTED,
                                                     XTRUE);
                XERR_OK_AB(stat);
            }
        }
        else
        {
            XDEBUG_ASSERT_ZERO("CONFLICT SITUATION ENDED must cause an action");
        }
    }
    else
    {
#if 0
        RIC_VIEW_DATA   data_1;
        RIC_VIEW_DATA   data_2;
        RCM_VIEW_ID     views_list[2];
        void*           p_view_data_1[2];
        void*           p_view_data_2[2];

        XDEBUG_LOW_REPORT_0(0u, "There is still a conflict with monitored jobs");

        for(loop = 0; loop < p_this->ric_info.monitored_job_set.num_jobs; loop++)
        {
            XDEBUG_LOW_REPORT_1(0u, "[0x%lx ]", p_this->ric_info.monitored_job_set.jobs[loop]);
        }

        /**** initializations for both affecting and dependent views ****/
        views_list[0] = E_RCM_DEFAULT_VIEW_ID;
        views_list[1] = E_RCM_VIEW_TIC_JOBS_VIEW_ID;

        p_view_data_1[0] = XNULL;
        data_1.prop_handle = p_this->ric_info.rec_job_prop_handle[current_use_handle];
        p_view_data_1[1] = &data_1;

        p_view_data_2[0] = XNULL;
        data_2.prop_handle = p_this->ric_info.rec_job_prop_handle[other_use_handle];
        p_view_data_2[1] = &data_2;

        /**** Check if affecting view had been changed. ****/
        data_1.info_flag = F_REC_RIC_AFFECTING;
        data_2.info_flag = F_REC_RIC_AFFECTING;

        stat = RCM_FW_UTIL_CompareViews(views_list,
                                        p_view_data_1,
                                        2,
                                        views_list,
                                        p_view_data_2,
                                        2,
                                        &affecting_view_changed);
        XERR_OK_AB(stat);

        /**** Check if dependent view had been changed. ****/
        data_1.info_flag = F_REC_RIC_DEPENDENT;
        data_2.info_flag = F_REC_RIC_DEPENDENT;

        stat = RCM_FW_UTIL_CompareViews(views_list,
                                        p_view_data_1,
                                        2,
                                        views_list,
                                        p_view_data_2,
                                        2,
                                        &dependent_view_changed);
        XERR_OK_AB(stat);
#endif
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
    }               /* conflict still exists */

    if(notification_required && !suppress_msg)
    {
        stat = RIC_INTL_NotifyEPG(p_this, p_this->abstract_conflict.external_handle, notify_type);
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS RIC_FindAndResolve(_in_ ResImmConf_t*                      p_res_imm_conf,
                                   _in_out_ CONFLICT_CONSTRUCTION_INFO*    p_info)
{
    XSTATUS                 stat = X_OK;
    ImmAlgoContextInitInfo  imm_algo_init_info;

    XDEBUG_DEFINE_FUNC(RIC_FindAndResolve);

    stat = RIC_INTL_Prepare(p_res_imm_conf, p_info);
    XERR_OK_AB(stat);

    imm_algo_init_info.p_info = p_info;
    imm_algo_init_info.rcm_job_client = gs_ric_client_hndl;
    imm_algo_init_info.user_data = p_res_imm_conf;
    imm_algo_init_info.req_res_type = p_res_imm_conf->ric_info.req_resource_type;
    imm_algo_init_info.pfn_preprocess_context = RIC_PreProcessImmAlgoContext;
    imm_algo_init_info.pfn_postprocess_context = RIC_PostProcessImmAlgoContext;
    imm_algo_init_info.pfn_algorithm_set_job_filter = NULL;

    stat = IMM_ALGO_CreateContext(&imm_algo_init_info, &p_res_imm_conf->ric_info.p_imm_algo_context);
    XERR_OK_AB(stat);

    stat = IMM_ALGO_Run(p_res_imm_conf->ric_info.p_imm_algo_context);
    XERR_OK_AB(stat);

    stat = RIC_ExecuteResolutions(p_res_imm_conf);
    XERR_OK_AB(stat);

    stat = IMM_ALGO_DestroyContext(p_res_imm_conf->ric_info.p_imm_algo_context);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS RIC_INTL_Prepare(_in_ ResImmConf_t*                      p_res_imm_conf,
                                 _in_out_ CONFLICT_CONSTRUCTION_INFO*    p_info)
{
    p_res_imm_conf->ric_info.old_live_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;

    return X_OK;
}

PRVFUNC XSTATUS RIC_ExecuteResolutions(_in_ ResImmConf_t*  p_res_imm_conf)
{
    XSTATUS stat = X_OK;
    int     i;
    XSTATUS blind_assign_stat = X_OK;

    XDEBUG_DEFINE_FUNC(RIC_ExecuteResolutions)

    ResolutionSet*   p_resolution_set = &
        (p_res_imm_conf->ric_info.p_imm_algo_context->resolution_set);

    for(i = 0; i < p_resolution_set->n_resolutions; i++)
    {
        RCM_JOB*                        p_job;
        RCM_JOB_TYPE                    job_type;
        XRCM_JOB_HANDLE                 parent_job_hndl;
        ImmAlgoResolutionInfo*          p_resolution = &p_resolution_set->resolution_list[i];
        XRCM_JOB_HANDLE                 job_hndl = p_resolution->rm_resolution_info.instruction.job;
        RM_COMMIT_RESOLUTION_JOB_INFO*  p_rm_resolution_info = &p_resolution->rm_resolution_info;

        stat = JOBS_GetClonedJobParent(job_hndl, &parent_job_hndl);
        XERR_OK_AB(stat);

        stat = JOBS_GetJobByHandle(job_hndl, &p_job);
        XERR_OK_AB(stat);

        switch(p_resolution->resolution_type)
        {
            case E_RIC_RESOLUTION_TYPE_WINNER:
                {
                    RCM_RESOURCE_USES_ASSIGNMENT_SET    winning_job_assignment;
                    JR_CONFIG_REQUIREMENT_ID            config_id = E_JR_CONFIG_REQUIREMENT_ID_UNDEF;

                    stat = JOB_GetCurrentAssignment(p_job, &winning_job_assignment);
                    XERR_OK_AB(stat);

                    stat = JOB_GetActiveConfigurationId(p_job, &config_id);
                    XERR_OK_AB(stat);

                    stat = RESOLVE_INSTRUCT_BuildWinInstruction(parent_job_hndl,
                                                                (XBOOL) (parent_job_hndl == p_res_imm_conf->ric_info.job_in_assign),
                                                                &winning_job_assignment,
                                                                config_id,
                                                                p_rm_resolution_info);
                    XERR_OK_AB(stat);
                }
                break;

            case E_RIC_RESOLUTION_TYPE_LOSER:
                {
                    stat = JOB_GetType(p_job, &job_type);
                    XERR_OK_AB(stat);

                    switch(job_type)
                    {
                        case E_RCM_JOB_TYPE_RECORDING:
                            {
                                RCM_CONFLICT_TYPE   conf_type = E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_INTERNAL;
                                XBOOL               isBeyond = XFALSE;
                                XBOOL               is_valid;

                                if(p_res_imm_conf->ric_info.same_service_with_live)
                                {
                                    stat = RIC_INTL_IsBeyondNominalEndTime(p_job, &isBeyond);
                                    XERR_OK_AB(stat);

                                    if(isBeyond == XFALSE)
                                    {
                                        conf_type = E_RCM_CONFLICT_TYPE_TUNER_IMMEDIATE_B2B_SAME_SERVICE_WITH_LIVE;
                                    }
                                }

                                stat = RESOLVE_INSTRUCT_BuildStopRecordingInstruction(parent_job_hndl,
                                                                                      E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
                                                                                      p_rm_resolution_info->instruction.info.job,
                                                                                      p_rm_resolution_info->instruction.info.num_jobs,
                                                                                      conf_type,
                                                                                      p_rm_resolution_info,
                                                                                      &is_valid);
                                XERR_OK_AB(stat);
                            }
                            break;

                        case E_RCM_JOB_TYPE_LIVE:
                            {
                                if(p_res_imm_conf->ric_info.prev_live_in_channel_change != XRCM_JOB_HANDLE_ILLEGAL)
                                {
                                    stat = RESOLVE_INSTRUCT_BuildChannelChangeInstruction(parent_job_hndl,
                                                                                          E_RCM_JOB_FAIL_REASON_REPLACE_LIVE,
                                                                                          p_rm_resolution_info);
                                    XERR_OK_AB(stat);
                                }
                                else
                                {
                                    stat = RESOLVE_INSTRUCT_BuildStopLiveInstruction(parent_job_hndl,
                                                                                     E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
                                                                                     XFALSE /* force_snatch */,
                                                                                     p_rm_resolution_info);
                                    XERR_OK_AB(stat);
                                }
                            }
                            break;

                        case E_RCM_JOB_TYPE_REVIEW_BUFFER:
                            {
                                stat = RESOLVE_INSTRUCT_BuildStopRBInstruction(parent_job_hndl,
                                                                               E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
                                                                               p_rm_resolution_info);
                                XERR_OK_AB(stat);
                            }
                            break;

                        case E_RCM_JOB_TYPE_DATA_ACQUISITION:
                            {
                                stat = RESOLVE_INSTRUCT_BuildStopDAInstruction(parent_job_hndl,
                                                                               E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
                                                                               p_rm_resolution_info);
                                XERR_OK_AB(stat);
                            }
                            break;

        #ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

                        case E_RCM_JOB_TYPE_TRANSCODE:
                            {
                                XBOOL   is_valid;

                                stat = RESOLVE_INSTRUCT_BuildStopTranscodeInstruction(parent_job_hndl,
                                                                                      E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC,
                                                                                      0,
                                                                                      0,
                                                                                      E_RCM_CONFLICT_TYPE_DECODER_IMMEDIATE_INTERNAL,
                                                                                      p_rm_resolution_info,
                                                                                      &is_valid);
                                XERR_OK_AB(stat);
                            }
                            break;
        #endif
        #if defined(XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_LIVE_STREAMING)

                        case E_RCM_JOB_TYPE_STREAMING:
                            {
                                stat = RESOLVE_INSTRUCT_BuildStopStreamInstruction(parent_job_hndl,
                                                                                   E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC,
                                                                                   p_rm_resolution_info);
                                XERR_OK_AB(stat);
                            }
                            break;
        #endif

                       default:
                           break;
                    }
                }
                break;
        }

        stat = RM_CommitResolution(p_rm_resolution_info);
        XERR_OK_AB(stat);
    }

    /*Complete the resolution. RM_CompleteResolution refers to the job's client that is existed in the resolution buffer.*/
    /*(The client is the client of the original job) */
    /* Disable blind assignment as RM_CompleteResolution checks assignment feasibility before sending retry notifications */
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
    return stat;
}

PRVFUNC XSTATUS RIC_PreProcessImmAlgoContext(_in_ void*  p_imm_ctx,
                                             void*       p_user_data)
{
    XSTATUS         stat = X_OK;
    int             i = 0;
    ResImmConf_t*   p_res_imm_conf = (ResImmConf_t*) p_user_data;

    XDEBUG_DEFINE_FUNC(RIC_PreProcessImmAlgoContext);

    /* If there is more than one live job in the participating set, mark the
        old live as degraded. This may happen only if the conflict was created
        because the new live failed to assign resources. */
    if(p_res_imm_conf->ric_info.job_in_assign_type == E_RCM_JOB_TYPE_LIVE)
    {
        ImmAlgoJobSet*  p_participating_set = &p_res_imm_conf->ric_info.p_imm_algo_context->participating_set;

        for(i = 0; i < p_participating_set->n_jobs; ++i)
        {
            XRCM_JOB_HANDLE job_parent_hndl;

            stat = JOBS_GetClonedJobParent(p_participating_set->p_job_list[i], &job_parent_hndl);
            XERR_OK_AB(stat);

            if(job_parent_hndl != p_res_imm_conf->ric_info.job_in_assign)
            {
                RCM_JOB*        p_temp_job = 0;
                RCM_JOB_TYPE    temp_job_type = E_RCM_JOB_TYPE_UNDEF;

                stat = JOBS_GetJobByHandle(job_parent_hndl, &p_temp_job);
                XERR_OK_AB(stat);

                stat = JOB_GetType(p_temp_job, &temp_job_type);
                XERR_OK_AB(stat);

                if(E_RCM_JOB_TYPE_LIVE == temp_job_type)
                {
                    XBOOL   is_same_dest = XTRUE;

                    stat = JOBS_IsSameAssociatedDisplay(p_res_imm_conf->ric_info.job_in_assign,
                                                        job_parent_hndl,
                                                        &is_same_dest);
                    XERR_OK_AB(stat);

                    if(is_same_dest == XTRUE)
                    {
                        /* This must be the old (cloned) live. Set it as degraded for the algorithm run. */
                        stat = JOBS_GetJobByHandle(p_participating_set->p_job_list[i], &p_temp_job);
                        XERR_OK_AB(stat);

                        stat = JOB_SetPropBool(p_temp_job, E_LIVE_PROP_IS_DEGRADED, PROP_USE_ILLEGAL, XTRUE);
                        XERR_OK_AB(stat);

                        p_res_imm_conf->ric_info.old_live_job_hndl = job_parent_hndl;

                        XDEBUG_LOW_REPORT_1(0u,
                                            "Set (cloned) old live 0x%lx as degraded",
                                            p_participating_set->p_job_list[i]);
                        break;
                    }
                    else if(XFALSE == FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_SINGLE_EPG))
                    {
                        /* Set old live as degraded only if on same display as new live */
                        continue;
                    }
                }
            }
        }
    }

    XDEBUG_EXIT_POINT;

    return X_OK;
}

PRVFUNC XSTATUS RIC_PostProcessImmAlgoContext(_in_ void*  p_imm_ctx,
                                              void*       p_user_data)
{

    XSTATUS         stat = X_OK;
    XBOOL           is_new_live_holding = XFALSE;
    XBOOL           ignore_resolution = XFALSE;

    ResImmConf_t*   p_res_imm_conf = (ResImmConf_t*) p_user_data;

    XDEBUG_DEFINE_FUNC(RIC_PostProcessImmAlgoContext);

    if(XRCM_JOB_HANDLE_ILLEGAL != p_res_imm_conf->ric_info.old_live_job_hndl)
    {
        XRCM_JOB_HANDLE cloned_new_live = XRCM_JOB_HANDLE_ILLEGAL;

        /* Failed assignment of new live context. Check if new live won a tuner
           in the oonflict by checking its clone (the "real" live job's assignment
                is changed only after committing the resolution */
        stat = JOBS_GetJobClonedChild(p_res_imm_conf->ric_info.job_in_assign, &cloned_new_live);
        XERR_OK_AB(stat);

        XDEBUG_ASSERT(XRCM_JOB_HANDLE_ILLEGAL != cloned_new_live);

        stat = RCM_FW_UTIL_IsJobLogicallyHoldingItsResource(cloned_new_live, &is_new_live_holding);
        XERR_OK_AB(stat);

        if(XFALSE == is_new_live_holding)
        {
            RCM_JOB_PROPERTY_VALUE  live_prop_val;
            RCM_JOB*                p_job_in_assign = 0;

            stat = JOBS_GetJobByHandle(p_res_imm_conf->ric_info.job_in_assign, &p_job_in_assign);
            XERR_OK_AB(stat);

            /* Get the new live job's priority */
            stat = JOB_GetProp(p_job_in_assign, E_LIVE_PROP_PRIORITY, PROP_USE_ILLEGAL, &live_prop_val);
            XERR_OK_AB(stat);

            if(live_prop_val.value.ulongVal > E_JOB_PRIORITY_EPG_SCREENS)
            {
                /* Live job on live viewing failed - reset the resolution so that old live job is not affected */
                p_res_imm_conf->ric_info.p_imm_algo_context->resolution_set.n_resolutions = 0;
                ignore_resolution = XTRUE;
            }
            else
            {
                ResolutionSet*  p_resolution_set = &p_res_imm_conf->ric_info.p_imm_algo_context->resolution_set;
                int             i = 0;

                /* CQ100604
                 New live failed and is deferred.
                 Check if old live lost in the conflict and replace instruction which is currently REPLACE_LIVE with END_LIVE */
                for(i = 0; i < p_resolution_set->n_resolutions; ++i)
                {
                    if(p_resolution_set->resolution_list[i].rm_resolution_info.instruction.job == p_res_imm_conf->
                           ric_info.old_live_job_hndl)
                    {
                        /* Replace instruction for live job to END_LIVE.
                       Ignore F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH so old live
                       is actually stopped (assuming snatching is allowed once
                            a new live is in play. */
                        stat = RESOLVE_INSTRUCT_BuildStopLiveInstruction(p_res_imm_conf->ric_info.old_live_job_hndl,
                                                                         E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,
                                                                         XTRUE /* force_snatch */,
                                                                         &(p_resolution_set->resolution_list[i].rm_resolution_info));
                        XERR_OK_AB(stat);
                        XDEBUG_LOW_REPORT_1(0u,
                                            "replacing instruction for live 0x%lx",
                                            p_res_imm_conf->ric_info.old_live_job_hndl);
                        break;
                    }
                }   /* for */
            }       /* else */
        }           /* New live failed to assign resources despite the conflict */

        if(XFALSE == ignore_resolution)
        {
            RCM_JOB*    p_temp_job = 0;

            /* Set the "real" old live as degraded */
            stat = JOBS_GetJobByHandle(p_res_imm_conf->ric_info.old_live_job_hndl, &p_temp_job);

            /*in case of only single live in the system there is no old live */
            if(stat == X_OK)
            {
                stat = JOB_SetPropBool(p_temp_job, E_LIVE_PROP_IS_DEGRADED, PROP_USE_ILLEGAL, XTRUE);
                XDEBUG_LOW_REPORT_1(0u,
                                    "Set (real) old live 0x%lx as degraded",
                                    p_res_imm_conf->ric_info.old_live_job_hndl);
            }
            else if(stat == XSTATUS_OK_NO_SUCH_JOB)
            {
                XDEBUG_WARNING_0(0u, "There is no old live, in assign live context");
            }
            else    /* other values make assert */
            {
                XERR_OK_AB(stat);
            }
        }           /* New live succeeded in assigning resources */
    }               /* new_live is valid --> Conflict reason is failed assignment to live */

    XDEBUG_EXIT_POINT;
    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC E_RIC_STATE RIC_INTL_CalculateNewState(_in_ ResImmConf_t*      p_this,
                                               _in_ E_RIC_INP          fsm_inp,
                                               _out_ E_RIC_ACTION*     p_action)
{
    E_RIC_STATE new_state = E_RIC_STATE_UNDEF;

    XDEBUG_DEFINE_FUNC(RIC_INTL_CalculateNewState)
    /* For debug only */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    E_RIC_STATE old_state = E_RIC_STATE_UNDEF;
    old_state = p_this->ric_info.state;
#endif

    if(p_action != XNULL)
    {
        *p_action = E_RIC_ACTION_UNDEF;
    }

    switch(fsm_inp)
    {
        case E_RIC_INP_NO_CONFLICT:
            switch(p_this->ric_info.state)
            {
                case E_RIC_STATE_UNDEF:
                    new_state = E_RIC_STATE_TERMINATED;
                    break;

                default:
                    XDEBUG_ERROR_1(0u,
                                   "Input E_RIC_INP_NO_CONFLICT occured while conflict is in state %d",
                                   p_this->ric_info.state);
                    XDEBUG_ASSERT_ZERO("E_RIC_INP_NO_CONFLICT is not expected in current state");
                    break;
            }
            break;

        case E_RIC_INP_CONFLICT_DETECTED:
            switch(p_this->ric_info.state)
            {
                case E_RIC_STATE_UNDEF:
                    new_state = E_RIC_STATE_REFERENCED_EXISTS;
                    break;

                default:
                    XDEBUG_ERROR_1(0u,
                                   "Input E_RIC_INP_CONFLICT_DETECTED occured while conflict is in state %d",
                                   p_this->ric_info.state);
                    XDEBUG_ASSERT_ZERO("E_RIC_INP_CONFLICT_DETECTED is not expected in current state");
                    break;
            }
            break;

        case E_RIC_INP_LIVE_TERM:
            switch(p_this->ric_info.state)
            {
                case E_RIC_STATE_REFERENCED_EXISTS:
                    new_state = E_RIC_STATE_REFERENCED_RESOLVED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RIC_ACTION_SEND_RESOLVED_NOTIFICATION;
                    break;

                case E_RIC_STATE_REFERENCED_MONITORED:
                    new_state = E_RIC_STATE_REFERENCED_RESOLVED;
                    break;

                case E_RIC_STATE_MONITORED:
                    new_state = E_RIC_STATE_TERMINATED;
                    break;

                default:
                    XDEBUG_ERROR_1(0u,
                                   "Input E_RIC_INP_LIVE_TERM occured while conflict is in state %d",
                                   p_this->ric_info.state);
                    XDEBUG_ASSERT_ZERO("E_RIC_INP_LIVE_TERM is not expected in current state");
                    break;
            }
            break;

        case E_RIC_INP_CONFLICT_SITUATION_ENDED:
            switch(p_this->ric_info.state)
            {
                case E_RIC_STATE_REFERENCED_EXISTS:
                    new_state = E_RIC_STATE_REFERENCED_RESOLVED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RIC_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED;
                    XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
                    break;

                case E_RIC_STATE_REFERENCED_MONITORED:
                    new_state = E_RIC_STATE_REFERENCED_RESOLVED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RIC_ACTION_REPROTECT_MONITORED_JOB;
                    XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
                    break;

                case E_RIC_STATE_MONITORED:
                    new_state = E_RIC_STATE_TERMINATED;
                    XDEBUG_ASSERT(p_action != XNULL);
                    *p_action = E_RIC_ACTION_REPROTECT_MONITORED_JOB;
                    XDEBUG_LOW_REPORT_2(0u, "new state %d action %d", new_state, *p_action);
                    break;

                default:
                    XDEBUG_ERROR_1(0u,
                                   "Input E_RIC_INP_CONFLICT_SITUATION_ENDED occured while conflict is in state %d",
                                   p_this->ric_info.state);
                    XDEBUG_ASSERT_ZERO("E_RIC_INP_CONFLICT_SITUATION_ENDED is not expected in current state");
                    break;
            }
            break;

        case E_RIC_INP_LIVE_CANCELLED:
            switch(p_this->ric_info.state)
            {
                case E_RIC_STATE_REFERENCED_EXISTS:
                    new_state = E_RIC_STATE_REFERENCED_MONITORED;
                    break;

                case E_RIC_STATE_REFERENCED_RESOLVED:
                    new_state = p_this->ric_info.state;

                    XDEBUG_LOW_REPORT_1(0u,
                                        "Input LIVE_CANCELLED, while the confclict is REFERENCED_RESOLVED new state remains as old state %d",
                                    new_state);
                    break;

                default:
                    XDEBUG_ERROR_1(0u,
                                   "Input E_RIC_INP_LIVE_CANCELLED occured while conflict is in state %d",
                                   p_this->ric_info.state);
                    XDEBUG_ASSERT_ZERO("E_RIC_INP_LIVE_CANCELLED is not expected in current state");
                    break;
            }
            break;

        case E_RIC_INP_RELEASE_HANDLE:
            switch(p_this->ric_info.state)
            {
                case E_RIC_STATE_REFERENCED_EXISTS:
                case E_RIC_STATE_REFERENCED_RESOLVED:

                    new_state = E_RIC_STATE_TERMINATED;
                    *p_action = E_RIC_ACTION_UNBOOST_REPROTECT_MONITORED;
                    break;

                case E_RIC_STATE_REFERENCED_MONITORED:
                    new_state = E_RIC_STATE_MONITORED;
                    break;

                default:
                    XDEBUG_ERROR_1(0u,
                                   "Input E_RIC_INP_RELEASE_HANDLE occured while conflict is in state %d",
                                   p_this->ric_info.state);
                    XDEBUG_ASSERT_ZERO("E_RIC_INP_RELEASE_HANDLE is not expected in current state");
                    break;
            }
            break;

        default:
            XDEBUG_ERROR_2(0u, "fsm input = %d, current state = %d", fsm_inp, p_this->ric_info.state);
            break;
    }

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    XDEBUG_LOW_REPORT_4(0u,
                        "Conflict 0x%lx, old state = %d, input = %d  new state = %d",
                        p_this->abstract_conflict.external_handle,
                        old_state,
                        fsm_inp,
                        new_state);
#endif
    return new_state;
}

PUBFUNC XBOOL RIC_ParticipatingJobFilter(_in_ OBC_OBJECT obj,
                                         _in_ void*      p_data)
{
    XSTATUS                             stat = X_OK;
    XBOOL                               logically_hold = XFALSE;
    XBOOL                               wait = XFALSE;
    RCM_RESOURCE_TYPE                   resource_type = *(RCM_RESOURCE_TYPE*) p_data;
    RCM_JOB_TYPE                        job_type;
    RCM_JOB*                            p_job = (RCM_JOB*) obj;
    XBOOL                               enter_job = XFALSE;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    resource_set;
    int                                 i = 0;
    JOB_REQUIREMENT                     temp_job_req;
    XBOOL                               isDummy;

    XDEBUG_DEFINE_FUNC(RIC_ParticipatingJobFilter);

    stat = JOB_GetCurrentAssignment(p_job, &resource_set);
    XERR_AB(stat == X_OK);

    for(; i < resource_set.num_assignments; i++)
    {
        if(resource_set.resource_assignments[i].resource_identifier.resource_type & resource_type)
        {
            logically_hold = XTRUE;
            break;
        }
    }

    /* Gets the resources that the job requires and doesn't logically holds them. */
    stat = JOB_GetRequiredResourcesOnly(p_job, &temp_job_req);
    XERR_AB(stat == X_OK);

    if(temp_job_req.num_configs > 0)
    {
        for(i = 0; i < temp_job_req.configs[0].resources.num_assignments; i++)
        {
            if(temp_job_req.configs[0].resources.resource_assignments[i].resource_identifier.resource_type &
                   resource_type)
            {
                wait = XTRUE;
                break;
            }
        }
    }

    enter_job = CAST2BOOL(logically_hold || wait);

    stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);

    switch(job_type)
    {

        case E_RCM_JOB_TYPE_LIVE:
            {
                /* Live job is relevant only if it is the required live job (dummy or real)*/
                stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &isDummy);
                XERR_OK_AB(stat);

                if(isDummy)
                {
                    enter_job = XFALSE;
                }
            }
            break;

        case E_RCM_JOB_TYPE_RECORDING:
            {
                /* relevant only for E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING !! */
                stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MONITORED, PROP_USE_ILLEGAL, &isDummy);
                XERR_OK_AB(stat);

                if(isDummy)
                {
                    enter_job = XTRUE;
                }
            }
            break;

#if defined(XTVSER_FEATURE_STREAMING_SUPPORT) || defined(XTVSER_FEATURE_LIVE_STREAMING)
        case E_RCM_JOB_TYPE_STREAMING:
            {
                enter_job = XTRUE;
            }
            break;
#endif
        default:
            break;
    }

    XDEBUG_EXIT_POINT;
    return enter_job;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RIC_RunFastForwardAlgorithm(_in_ MONITORED_JOB_SET*     p_monitored_job_set,
                                            _in_ PROP_USE_HANDLE        rec_job_prop_handle,
                                            _in_ OBC                    conf_obc,
                                            _in_ XBOOL                  dummy_job_needed,
                                            _in_ XLOCATOR*              p_dummy_job_decoder_locator,
                                            _in_ int                    monitored_period,
                                            _out_ XBOOL*                p_is_job_conflicted)
{
    XDEBUG_DEFINE_FUNC(RIC_RunFastForwardAlgorithm)

    XSTATUS stat = X_OK;
    OBC_READ_ITERATOR                                       itr = XNULL;
    VIEW_REFERENCE*                                         p_view_ref = XNULL;
    int                                                     num_participants;
    int                                                     num_enabled_tuners = 0;
    XUSHORT                                                 loop = 0;

    /* return value init */
    *p_is_job_conflicted = XFALSE;

    /* Run FF algorithm only when time is available in the system and current system mode is FULL_PVR.*/
    if((rcm_current_mode != SYSTEM_MODE_FULL_PVR) || (RIC_TimeIsAvailable == XFALSE))
    {

        for(loop = 0; loop < p_monitored_job_set->num_jobs; loop++)
        {
            XDEBUG_LOW_REPORT_1(0u, "[0x%x] ", p_monitored_job_set->jobs[loop]);
        }

        return stat;
    }

    stat = RIC_GetRelevantJobsInFF(p_monitored_job_set,
                                   conf_obc,
                                   dummy_job_needed,
                                   p_dummy_job_decoder_locator,
                                   &p_view_ref,
                                   &itr);
    XERR_OK_AB(stat);

    stat = OBC_View_GetSize(conf_obc, p_view_ref->view, &num_participants);
    XERR_OK_AB(stat);

    /*to get the no of enabled tuners, since there are more than one monitored jobs,
	   we need to get the min number of tuners out of all kinds of monitred jobs,
	   previous code was just considering only one monitored job, after ingrating PIP
	   feature we have more than one monitired jobs*/
    for(; loop < p_monitored_job_set->num_jobs; loop++)
    {
        RCM_JOB*        p_job;

        XFRONTEND_TYPE  job_frontendType;

        int             num_tuners = 0;
        RCM_JOB_TYPE    job_type;

        stat = JOBS_GetJobByHandle(p_monitored_job_set->jobs[loop], &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);

        if(job_type == E_RCM_JOB_TYPE_LIVE)
        {
            stat = JOB_GetFrontEndType(p_job, &job_frontendType);
            XERR_OK_AB(stat);

            stat = RCM_PROJ_GetNumOfSROnFrontendType(job_frontendType, &num_tuners);
            if((num_enabled_tuners == 0) || (num_enabled_tuners > num_tuners))
            {
                num_enabled_tuners = num_tuners;
            }
        }
    }

    if(num_participants > num_enabled_tuners)
    {
        stat = RIC_ClearAffectingDependentFlagsOfRecoringJobs(conf_obc, rec_job_prop_handle);
        XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
        XDEBUG_LOW_REPORT_1(0u, "opening FF context [FF_%d]", gs_FF_session_id);
#endif

        /* p_this->conf_info.conf_info_monitored_job_set got its value in the construct function
		          (if this is not getConflcit context or in the if(dummy_needed) clause above in
		          this function.*/
        stat = FF_RunFastForward(itr,
                                 p_monitored_job_set,
                                 monitored_period,
                                 rec_job_prop_handle,
                                 dummy_job_needed /* When checking dummy live late EIT is considered */,
                                 p_is_job_conflicted);
        XERR_OK_AB(stat);

        XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG,
                            "There is %s conflict in FF, for time period %d seconds - With monitored jobs",
                            ((*p_is_job_conflicted == XTRUE) ? "a" : "NO"),
                            monitored_period);

        for(loop = 0; loop < p_monitored_job_set->num_jobs; loop++)
        {
            XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "[0x%x] ", p_monitored_job_set->jobs[loop]);
        }

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
        XDEBUG_LOW_REPORT_1(0u, "closing FF context [FF_%d]", gs_FF_session_id);
#endif
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
        ++gs_FF_session_id;
#endif
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "FF Skipped only %d participant(s)", num_participants);
    }

    XDEBUG_EXIT_POINT;

    if(itr)
    {
        stat = OBC_View_ReleaseIterator(itr);
    }

    if(p_view_ref)
    {
        OBC_View_Disable(p_view_ref->view);
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RIC_GetRelevantJobsInFF(_in_ MONITORED_JOB_SET*     p_monitored_job_set,
                                        _in_ OBC                    conf_obc,
                                        _in_ XBOOL                  dummy_job_relevant,
                                        _in_ XLOCATOR*              p_dummy_job_decoder_locator,
                                        _out_ VIEW_REFERENCE **      p_view_ref_addr,
                                        _out_ OBC_READ_ITERATOR*    p_itr)
{
    XDEBUG_DEFINE_FUNC(RIC_GetRelevantJobsInFF)

    XSTATUS stat = X_OK;
    RIC_FF_VIEW_DATA                                    view_data;
    void*                                               p_data;
    XTIME                                               current;

    stat = TDATE_GetCurrent(&current);
    XERR_OK_AB(stat);

    view_data.is_dummy_exists = dummy_job_relevant;
    view_data.time_of_ff = FF_TIME_PERIOD;
    view_data.ff_view_data_monitored_job_set = *p_monitored_job_set;
    view_data.start_time = current.time;

    /* When checking new live, late EIT is considered */
    view_data.consider_eit = dummy_job_relevant;

    if(dummy_job_relevant == XTRUE)
    {
        stat = XMW_LOCATOR_Copy(&view_data.decoder_id, p_dummy_job_decoder_locator);
        XERR_OK_AB(stat);
    }

    p_data = &view_data;

    XDEBUG_LOW_REPORT_2(0u, "Checking FF at time %d %s", current.time, ((dummy_job_relevant) ? "EIT" : " "));

    stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RELEVANT_JOBS_FOR_FF_ALGORITHM_VIEW_ID, p_view_ref_addr);
    XERR_OK_AB(stat);

    /* Enable the view */
    stat = OBC_View_Enable((*p_view_ref_addr)->view, conf_obc, XNULL, p_data);
    XERR_OK_AB(stat);

    stat = OBC_View_GetIterator(conf_obc, (*p_view_ref_addr)->view, p_itr);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RIC_ClearAffectingDependentFlagsOfRecoringJobs(_in_ OBC                conf_obc,
                                                               _in_ PROP_USE_HANDLE    rec_job_prop_handle)
{
    XDEBUG_DEFINE_FUNC(RIC_ClearAffectingDependentFlagsOfRecoringJobs)

    XSTATUS  stat = X_OK;
    XSTATUS                                                                     itr_stat = X_ERROR;

    int                                                                         num_returned = 0;
    XRCM_JOB_HANDLE                                                             current_job;
    XBOOL                                                                       is_dirty = XFALSE;
    JOB_UPDATE_INFO                                                             update_info;
    OBC_READ_ITERATOR                                                           itr;
    RCM_JOB*                                                                    p_job;
    RCM_JOB_TYPE                                                                job_type;

    /* When using XNULL instead of view then the iterator is over the default-
	   view, which is all the jobs in the RCM.*/
    itr_stat = OBC_View_GetIterator(conf_obc, XNULL, &itr);
    XERR_OK_AB(itr_stat);

    /* Set the update info in order to clear the property that contains the
	   information about affecting and dependent jobs. The use-handle is set by
	   the caller of this function*/
    update_info.type = E_JOB_UPDATE_TYPE_SET_PROPERTY;
    update_info.info.prop_info.prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    update_info.info.prop_info.prop_info.prop = E_REC_PROP_TUNER_CONF_DATA;
    update_info.info.prop_info.prop_info.propItemHandle = rec_job_prop_handle;

    /* set all flags to 0 */
    update_info.info.prop_info.prop_value.value.charVal = F_RIC_QUERY_DATA_UNDEF;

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

            if(job_type == E_RCM_JOB_TYPE_RECORDING)
            {
                stat = JOBS_UpdateJob(current_job, &update_info, XNULL);
                XERR_OK_AB(stat);
            }
        }
    } while((num_returned > 0) && (is_dirty == XFALSE));

    /* Release the iterator.*/
    if(itr_stat == X_OK)
    {
        OBC_View_ReleaseIterator(itr);
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RIC_IsTunerLogicallyHolding(_in_ XRCM_JOB_HANDLE    job_handle,
                                            _out_ XBOOL*            p_is_logically_holding)
/*!<
   \Description: Checks if the given job logically holds a tuner, i.e. has a
                                tuner in either ASSIGNED or PENDING state.
   \Parameters:
   \- job_handle : Handle to the job to be checked.
   \- p_is_logically_holding : True if the job holds a tuner logically,
                                                                false otherwise.
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
        \Assumption: job_handle points to a valid job
 \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RIC_IsTunerLogicallyHolding)

    XSTATUS stat = X_OK;

    RCM_JOB*                                                p_job;
    JOB_ASSOCIATION_WITH_RESOURCE                           res_association;

    /* data for checking whether job is assigned or pending on a tuner */
    res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
    res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
    res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
    res_association.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
    res_association.num_states = 2;

    /* see assumptions - it is assumed that the handle is of a valid job */
    stat = JOBS_GetJobByHandle(job_handle, &p_job);
    XERR_OK_AB(stat);

    stat = JOB_IsAssociatedWithResource(p_job, &res_association, p_is_logically_holding, XNULL, XNULL);

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XBOOL RIC_IsNotLogicallyHoldingTuner(_in_ XRCM_JOB_HANDLE    job_handle,
                                             _in_ void*              p_data)
/*!<
   \Description: Returns XTRUE if job is not logically holding a tuner, XFALSE otherwise.
   \Parameters:
   \- job_handle : Job to check.
   \- p_Data : Filter additional data.
   \Returns: See description
 \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RIC_IsNotLogicallyHoldingTuner)

    XBOOL    is_logically_holding = XFALSE;

    XSTATUS                                                     stat = X_OK;

    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_data;

    stat = RIC_IsTunerLogicallyHolding(job_handle, &is_logically_holding);
    XDEBUG_ASSERT(X_OK == stat);

    USE_STAT(stat)  /* avoid warning in non-debug version */

    /* If job is logically holding a tuner we want it filtered out */
    return CAST2BOOL(XFALSE == is_logically_holding);
}

/*!<

\*---------------------------------------------------------------------------*/
PUBFUNC XBOOL RIC_IsDependantWithMonitoredLive(_in_ XRCM_JOB_HANDLE    job_handle,
                                               _in_ void*              p_data)
{
    XDEBUG_DEFINE_FUNC(RIC_IsDependantWithMonitoredLive)

    XSTATUS    stat = X_OK;
    XBOOL                                                           canShare = XFALSE;
    XRCM_JOB_HANDLE                                                 monitored_job_handle = *
        ((XRCM_JOB_HANDLE*) p_data);

    if(XRCM_JOB_HANDLE_ILLEGAL == monitored_job_handle)
    {
        XDEBUG_WARNING_0(0u, "Invalid monitored live handle");
    }
    else
    {
        stat = TUNER_INSTANCE_CanShareInstance(job_handle, monitored_job_handle, &canShare);
        XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;

    return canShare;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XBOOL RIC_IsActiveRecSharingWithMonitoredLive(_in_ XRCM_JOB_HANDLE    job_handle,
                                                      _in_ void*              p_data)
/*!<
        \Description: Returns XTRUE if active recording in BODY is sharing its tuner with
        the monitored live viewing, XFALSE otherwise. RB is not consider as active
        recording in BODY and it is filtered out.If the live is dummy than  it has
        no tuner and the function returns XFALSE.
        \Parameters:
   \- job_handle : Job to check.
   \- p_Data : Filter additional data.
        \Returns: See description
 \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RIC_IsActiveRecSharingWithMonitoredLive)

    XSTATUS stat = X_OK;

    RCM_JOB*                                                            p_job = XNULL;
    RCM_RESOURCE_USES_ASSIGNMENT_SET                                    job_assignment;
    RCM_RESOURCE_USES_ASSIGNMENT*                                       p_resource = XNULL;

    RCM_RESOURCE_INSTANCE_ID                                            job_tuner_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
    RCM_RESOURCE_INSTANCE_ID                                            live_tuner_id =
        RCM_RESOURCE_INSTANCE_ID_ILLEGAL;

    XBOOL                                                               result = XFALSE;

    RCM_JOB_PROPERTY_VALUE                                              propValue;

    RCM_JOB_TYPE                                                        job_type = E_RCM_JOB_TYPE_UNDEF;
    XRCM_JOB_HANDLE                                                     monitored_job_handle = *
        ((XRCM_JOB_HANDLE*) p_data);
    RCM_RESOURCE_IDENTIFIER                                             any_tuner_id =
    {
        F_RCM_RESOURCE_TYPE_TUNER,
        RCM_HOST_ID_ILLEGAL,
        RCM_RESOURCE_INSTANCE_ID_ILLEGAL
    };

    if(XRCM_JOB_HANDLE_ILLEGAL == monitored_job_handle)
    {
        XDEBUG_WARNING_0(0u, "Invalid monitored live handle");
    }
    else
    {
        /* Implementation of 15196. If job is not in BODY then it is not relevant.*/
        stat = JOBS_GetJobByHandle(job_handle, &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);

        if(job_type == E_RCM_JOB_TYPE_RECORDING)
        {
            stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &propValue);
            XERR_OK_AB(stat);

            if((int) (propValue.value.ucharVal) == E_RECORD_STATE_BODY)
            {
                /* Get the tuner id used by the job to check */
                stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
                XERR_OK_AB(stat);

                stat = RESOURCES_SET_FindResource(&job_assignment, &any_tuner_id, &p_resource);
                XERR_OK_AB(stat);

                XDEBUG_ASSERT((XNULL != p_resource) && (1 == p_resource->num_uses)
                          &&  (E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == p_resource->use_assignments[0].state));

                job_tuner_id = p_resource->resource_identifier.instance_id;

                /* Get the tuner id used by the monitored live */
                stat = JOBS_GetJobByHandle(monitored_job_handle, &p_job);
                XERR_OK_AB(stat);

                stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
                XERR_OK_AB(stat);

                stat = RESOURCES_SET_FindResource(&job_assignment, &any_tuner_id, &p_resource);
                XERR_OK_AB(stat);
                if(p_resource == XNULL)
                {
                    XBOOL   is_dummy = XFALSE;
                    stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
                    XERR_OK_AB(stat);
                    XDEBUG_LOW_REPORT_1(0u, "Dummy monitored job 0x%lx has no tuner", monitored_job_handle);

                    /* Regular monitored job must have a tuner */
                    XDEBUG_ASSERT(XTRUE == is_dummy);
                }
                else
                {
                    live_tuner_id = p_resource->resource_identifier.instance_id;
                }

                /* Job is an active recording. Let it pass through the filter if it is sharing with live */
                result = (live_tuner_id == job_tuner_id) ? XTRUE : XFALSE;
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "Job 0x%lx is not in body", job_handle);
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_2(0u, "Job 0x%lx is not a recording job job type = %d", job_handle, job_type);
        }
    }

    XDEBUG_EXIT_POINT;
    return result;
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
PRVFUNC XSTATUS RIC_INTL_GetRecommendedTuneOptions(_in_ ResImmConf_t*          p_conf,
                                                   _out_ RCM_JOB_HANDLE_SET*   p_tuneOptionJobs)
{
    XDEBUG_DEFINE_FUNC(RIC_INTL_GetRecommendedTuneOptions)

    XSTATUS  stat = X_OK;
    XSTATUS                                                         enable_stat = X_ERROR;
    XRCM_TUNE_OPTIONS                                               tune_options;
    XRCM_JOB_HANDLE                                                 job_handle;
    VIEW_REFERENCE*                                                 p_view_ref = XNULL;
    OBC_READ_ITERATOR                                               itr = XNULL;
    RIC_VIEW_DATA                                                   data;
    int                                                             num_returned;
    XBOOL                                                           is_dirty;
    XBOOL                                                           is_viewable;
    XLOCATOR                                                        dest;

    p_tuneOptionJobs->size = 0;

    /* get first results of XRCM_GetTuneOptions  */
    /* create default decoder */
    stat = RCM_DEST_LOCATOR_MakeFromDestId(0, &dest);
    XERR_OK_AB(stat);

    stat = RCM_PROJ_GetTuneOptions(&dest, &tune_options, p_tuneOptionJobs->handles_arr);
    XERR_OK_AB(stat);

    /* if no tuning limitation in current time check one minute before: */
    if(tune_options.state == E_XRCM_TUNE_OPTION_STATE_ANY)
    {
        /* get affecting jobs sorted by priority */
        data.info_flag = F_REC_RIC_AFFECTING;
        data.prop_handle = p_conf->ric_info.rec_job_prop_handle[p_conf->ric_info.current_use_handle];

        stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_RIC_JOBS_VIEW_ID, &p_view_ref);
        XERR_OK_AB(stat);

        enable_stat = OBC_View_Enable(p_view_ref->view, p_conf->ric_info.obc, XNULL, &data);
        XERR_OK_AB(enable_stat);

        stat = OBC_View_GetIterator(p_conf->ric_info.obc, p_view_ref->view, &itr);
        XERR_OK_AB(stat);

        stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
        XERR_OK_AB(stat);

        while(num_returned > 0)
        {
            /* remove jobs which are on same service as exclusive recordings */
            is_viewable = RIC_IsChannelViewable(job_handle);

            if(is_viewable)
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

    if(itr != XNULL)
    {
        OBC_View_ReleaseIterator(itr);
    }

    if(enable_stat == X_OK)
    {
        OBC_View_Disable(p_view_ref->view);
    }

    if(p_view_ref != XNULL)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    return stat;
}

/*---------------------------------------------------------------------------*
   Description: returns whether the recording channel is viewable or not.
   Channel is considered not viewable if the recording is exclusive i.e. can't
   share a tuner with other jobs (manual rec, BG in DD)
   or if there is other current recording on that channel which is exclusive.
*---------------------------------------------------------------------------*/
PUBFUNC XBOOL RIC_IsChannelViewable(_in_ XRCM_JOB_HANDLE    tuneOptionJob)
{
    XDEBUG_DEFINE_FUNC(RIC_IsChannelViewable)

    XSTATUS   stat = X_OK;
    XSTATUS                                             enable_stat = X_ERROR;
    OBC                                                 obc = XNULL;
    VIEW_REFERENCE*                                     p_view_ref = XNULL;
    OBC_READ_ITERATOR                                   itr = XNULL;
    int                                                 num_returned;
    XBOOL                                               is_dirty;
    XBOOL                                               not_viewable = XTRUE;
    XBOOL                                               use_dummy = XFALSE;
    XBOOL                                               is_exclusive;
    XBOOL                                               same_service;
    XRCM_JOB_HANDLE                                     current_rec;
    RCM_JOB*                                            p_job = XNULL;
    RCM_JOB*                                            p_rec = XNULL;
    RCM_JOB_TYPE                                        job_type;
    XTIME                                               current_time;
    XULONG                                              currentTime;
    XULONG                                              startTime;
    XULONG                                              endTime;
    RCM_JOB_PROPERTY_VALUE                              propValue;

    stat = JOBS_GetJobByHandle(tuneOptionJob, &p_job);
    XERR_OK_AB(stat);

    not_viewable = TUNER_IsExclusiveRecording(p_job);
    XERR_OK_AB(stat);

    if(!not_viewable)
    {
        stat = RCM_CONTEXT_GetCurrentOBC(&obc);
        XERR_OK_AB(stat);

        /* Get view reference */
        stat = VIEWS_MANAGER_GetViewReference(E_RCM_VIEW_ID_PARTICPATING_JOBS_IN_RIC, &p_view_ref);
        XERR_OK_AB(stat);

        /* Enable the view */
        enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &use_dummy);
        XERR_OK_AB(enable_stat);

        stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
        XERR_OK_AB(stat);

        stat = OBC_Iterator_GetNext(itr, 1, &current_rec, &num_returned, &is_dirty);
        XERR_OK_AB(stat);

        while(num_returned > 0)
        {
            stat = JOBS_GetJobByHandle(current_rec, &p_rec);
            XERR_OK_AB(stat);

            stat = JOB_GetType(p_rec, &job_type);
            XERR_OK_AB(stat);

            if(job_type == E_RCM_JOB_TYPE_RECORDING)
            {
                stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &propValue);
                XERR_OK_AB(stat);
                startTime = propValue.value.ulongVal;

                stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &propValue);
                XERR_OK_AB(stat);
                endTime = startTime + MSEC_DURATION_TO_SEC(propValue.value.ulongVal);

                stat = TDATE_GetCurrent(&current_time);
                XERR_OK_AB(stat);
                currentTime = current_time.time + MSEC_DURATION_TO_SEC(current_time.milli);

                /* current recording */
                if((startTime <= currentTime) && (endTime > currentTime))
                {
                    XDEBUG_LOW_REPORT_1(0u, "0x%lx is current recording", current_rec);

                    is_exclusive = TUNER_IsExclusiveRecording(p_rec);
                    XERR_OK_AB(stat);

                    if(is_exclusive)
                    {
                        stat = JOBS_IsSameService(tuneOptionJob, current_rec, &same_service);
                        XERR_OK_AB(stat);

                        if(same_service)
                        {
                            XDEBUG_LOW_REPORT_2(0u,
                                                "Job 0x%lx in same service with exclusive 0x%lx",
                                                tuneOptionJob,
                                                current_rec);
                            not_viewable = XTRUE;
                        }
                    }
                }
            }

            stat = OBC_Iterator_GetNext(itr, 1, &current_rec, &num_returned, &is_dirty);
            XERR_OK_AB(stat);
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "job  0x%lx is exclusive", tuneOptionJob);
    }

    XDEBUG_EXIT_POINT;

    if(itr != XNULL)
    {
        OBC_View_ReleaseIterator(itr);
    }

    if(enable_stat == X_OK)
    {
        OBC_View_Disable(p_view_ref->view);
    }

    if(p_view_ref != XNULL)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
    }

    return CAST2BOOL(XFALSE == not_viewable);
}
