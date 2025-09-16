#include "xdebug_ng.h"
#include "rcm_proj_defs.h"
#include "jobs_api.h"
#include "job.h"
#include "conflict_policy.h"
#include "rm_api.h"
#include "views_manager.h"
#include "recording_job.h"
#include "resource_uses.h"
#include "live_job.h"
#include "rcm_fw_utils.h"
#include "ria.h"
#include "ria_prv.h"

XDEBUG_DEFINE_FILE("ria.c", RCM)

#define MAX_IMM_ALGO_CONTEXT    10

typedef struct _ImmAlgorithmContextList
{
    ImmAlgorithmContext imm_algo_context;
    XBOOL               is_occupied;
} ImmAlgorithmContextList;

static ImmAlgorithmContextList  gs_imm_algo_context_list[MAX_IMM_ALGO_CONTEXT];
static int gs_imm_algo_session_id = 1;


PUBFUNC XSTATUS IMM_ALGO_CreateContext(_in_ ImmAlgoContextInitInfo*    p_imm_algo_init_info,
                                       _out_ ImmAlgorithmContext **     pp_imm_algo_context)
{
    XSTATUS stat = X_OK;
    int     i;
	XDEBUG_DEFINE_FUNC(IMM_ALGO_CreateContext);

    *pp_imm_algo_context = 0;

    for(i = 0; i < MAX_IMM_ALGO_CONTEXT; i++)
    {
        if(gs_imm_algo_context_list[i].is_occupied == XFALSE)
        {
            gs_imm_algo_context_list[i].is_occupied = XTRUE;
            *pp_imm_algo_context = &gs_imm_algo_context_list[i].imm_algo_context;
            break;
        }
    }

    if(*pp_imm_algo_context == 0)
    {
        return X_ERROR;
    }

    IMM_ALGO_InitContext(*pp_imm_algo_context, p_imm_algo_init_info);

    stat = IMM_ALGO_PrepareImmAlgoContext(*pp_imm_algo_context);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;

    return X_OK;
}

PUBFUNC XSTATUS IMM_ALGO_DestroyContext(ImmAlgorithmContext*    p_imm_algo_context)
{
    int i;
    XSTATUS stat = X_OK;
	XDEBUG_DEFINE_FUNC(IMM_ALGO_DestroyContext);

    stat = IMM_ALGO_CloseImmAlgoContext(p_imm_algo_context);
    XERR_OK_AB(stat);

    for(i = 0; i < MAX_IMM_ALGO_CONTEXT; i++)
    {
        if(&gs_imm_algo_context_list[i].imm_algo_context == p_imm_algo_context)
        {
            gs_imm_algo_context_list[i].is_occupied = XFALSE;
            break;
        }
    }

    XDEBUG_EXIT_POINT;

    return X_OK;
}

PUBFUNC XSTATUS IMM_ALGO_Run(_out_ ImmAlgorithmContext*  p_imm_algo_context)
{
    XSTATUS stat = X_OK;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_Run);

    stat = p_imm_algo_context->context_info.pfn_preprocess_context(p_imm_algo_context,
                                                                   p_imm_algo_context->context_info.user_data);
    XERR_OK_AB(stat);

    stat = IMM_ALGO_RunAlgorithm(p_imm_algo_context);
    XERR_OK_AB(stat);

    stat = p_imm_algo_context->context_info.pfn_postprocess_context(p_imm_algo_context,
                                                                    p_imm_algo_context->context_info.user_data);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IMM_ALGO_InitContext(_in_ ImmAlgorithmContext*       imm_algo_context,
                                     _in_ ImmAlgoContextInitInfo*    p_imm_algo_init_info)
{
    imm_algo_context->context_info = *p_imm_algo_init_info;

    imm_algo_context->p_fail_reason_info = p_imm_algo_init_info->p_info->construction_info.p_internal_info->p_fail_reason;
    imm_algo_context->conflict_cause_job_handle_parent_ctx = p_imm_algo_init_info->p_info->construction_info.p_internal_info->coordinator_info.job_handle;

    imm_algo_context->conflict_cause_job_handle_clone_ctx = XRCM_JOB_HANDLE_ILLEGAL;

    imm_algo_context->resolution_set.n_resolutions = 0;

    imm_algo_context->participating_set.p_job_list = &imm_algo_context->participating_list[0];
    imm_algo_context->participating_set.job_list_size = MAX_PARTICIPATING_JOBS_IN_RIC;
    imm_algo_context->participating_set.n_jobs = 0;

    imm_algo_context->possible_loser_set.p_job_list = &imm_algo_context->possible_loser_list[0];
    imm_algo_context->possible_loser_set.job_list_size = MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;
    imm_algo_context->possible_loser_set.n_jobs = 0;

    imm_algo_context->current_loser_set.p_job_list = &imm_algo_context->current_loser_list[0];
    imm_algo_context->current_loser_set.job_list_size = MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;
    imm_algo_context->current_loser_set.n_jobs = 0;

    return X_OK;
}

PRVFUNC XSTATUS IMM_ALGO_PrepareImmAlgoContext(_in_ ImmAlgorithmContext*   p_imm_algo_context)
{
    XSTATUS stat = X_OK;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_PrepareImmAlgoContext);

    XDEBUG_LOW_REPORT_1(0u, "opening immediate context [IMM_%d]", gs_imm_algo_session_id);

    stat = IMM_ALGO_OpenNewJobContext(p_imm_algo_context);
    XERR_OK_AB(stat);

    stat = IMM_ALGO_GetAlgorithmSets(p_imm_algo_context);
    XERR_OK_AB(stat);

	if (XRCM_JOB_HANDLE_ILLEGAL != p_imm_algo_context->conflict_cause_job_handle_parent_ctx)
	{
		stat = JOBS_GetJobClonedChild(p_imm_algo_context->conflict_cause_job_handle_parent_ctx, &p_imm_algo_context->conflict_cause_job_handle_clone_ctx);
		XERR_OK_AB(stat);
	}

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IMM_ALGO_RunAlgorithm(_in_ ImmAlgorithmContext*   imm_algo_context)
{

    XSTATUS stat = X_OK;
    int     i = 0;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_RunAlgorithm)

    IMM_ALGO_SortJobs(&imm_algo_context->participating_set);
    IMM_ALGO_SortJobs(&imm_algo_context->possible_loser_set);

    RIC_INTL_DumpSortedSet(&imm_algo_context->participating_set, (XUCHAR*) "participating");
    RIC_INTL_DumpSortedSet(&imm_algo_context->possible_loser_set, (XUCHAR*) "possible losers");

    for(i = 0; i < imm_algo_context->participating_set.n_jobs; ++i)
    {
        XRCM_JOB_HANDLE requesting_job = imm_algo_context->participating_set.p_job_list[i];

        imm_algo_context->current_loser_set.n_jobs = 0;

        stat = IMM_ALGO_RefinePossibleLosers(imm_algo_context, requesting_job);
        XERR_OK_AB(stat);

        stat = IMM_ALGO_RunJob(imm_algo_context, requesting_job);
        XERR_OK_AB(stat);

        stat = IMM_ALGO_UpdateContext(imm_algo_context);
        XERR_OK_AB(stat);

        IMM_ALGO_RemoveLosersInAlgoSet(imm_algo_context);
    }

    XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS IMM_ALGO_CloseImmAlgoContext(_in_ ImmAlgorithmContext*   p_imm_algo_context)
{
    XSTATUS stat = X_OK;
	XDEBUG_DEFINE_FUNC(IMM_ALGO_CloseImmAlgoContext);

    stat = RCM_CONTEXT_Close();
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "closing immediate context [IMM_%d]", gs_imm_algo_session_id);

    ++gs_imm_algo_session_id;

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IMM_ALGO_GetAlgorithmSets(_in_ ImmAlgorithmContext*   imm_algo_context)
{

    XSTATUS                             stat = X_OK;
    XRCM_JOB_HANDLE                     loop_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
    int                                 num_returned = 0;
    XBOOL                               is_dirty = XFALSE;
    OBC_READ_ITERATOR                   itr = XNULL;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    current_resources;
    IteratorToken_t                     iterator_token;
    ImmAlgoJobSet*                      p_participating_set = &imm_algo_context->participating_set;
    ImmAlgoJobSet*                      p_possible_loser_set = &imm_algo_context->possible_loser_set;
    void*                               p_user_data = imm_algo_context->context_info.user_data;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_GetAlgorithmSets);

    p_participating_set->n_jobs = 0;
    p_possible_loser_set->n_jobs = 0;

    stat = RCM_FW_UTIL_GetIteratorForView(E_RCM_DEFAULT_VIEW_ID, XFALSE, 0, &itr, &iterator_token);
    XERR_OK_AB(stat);

    do
    {
        stat = OBC_Iterator_GetNext(itr, 1, &loop_job_hndl, &num_returned, &is_dirty);
        XERR_OK_AB(stat);

        if(num_returned > 0)
        {
            int             j;
            JOB_REQUIREMENT job_requirement;
            RCM_JOB*        p_loop_job = 0;
            XBOOL           is_filtered = XFALSE;

            if(imm_algo_context->context_info.pfn_algorithm_set_job_filter)
            {
                stat = imm_algo_context->context_info.pfn_algorithm_set_job_filter(imm_algo_context,
                                                                                   loop_job_hndl,
                                                                                   p_user_data,
                                                                                   &is_filtered);
            }

            XERR_OK_AB(stat);

            if(XTRUE == is_filtered)
            {
                continue;
            }

            stat = JOBS_GetJobByHandle(loop_job_hndl, &p_loop_job);
            XERR_OK_AB(stat);

            stat = JOB_GetRequirement(p_loop_job, &job_requirement);
            XERR_OK_AB(stat);

            if(job_requirement.num_configs > 0)
            {
                RCM_RESOURCE_USES_ASSIGNMENT_SET*   p_resources;

                XDEBUG_ASSERT(job_requirement.num_configs == 1);

                p_resources = &job_requirement.configs[0].resources;

                for(j = 0; j < p_resources->num_assignments; j++)
                {
                    if(p_resources->resource_assignments[j].resource_identifier.resource_type &
                           imm_algo_context->context_info.req_res_type)
                    {
                        XDEBUG_ASSERT(p_participating_set->n_jobs < p_participating_set->job_list_size);

                        p_participating_set->p_job_list[p_participating_set->n_jobs] = loop_job_hndl;

                        ++(p_participating_set->n_jobs);
                    }
                }
            }

            stat = JOB_GetCurrentAssignment(p_loop_job, &current_resources);
            XERR_OK_AB(stat);

            for(j = 0; j < current_resources.num_assignments; j++)
            {
                int                             i;
                RCM_RESOURCE_USES_ASSIGNMENT*   p_resource = &current_resources.
                    resource_assignments[j];

                if(p_resource->resource_identifier.resource_type & imm_algo_context->
                       context_info.req_res_type)
                {
                    for(i = 0; i < p_resource->num_uses; i++)
                    {
                        RCM_USE_ASSIGNMENT_STATE    use_state = p_resource->use_assignments[i].state;

                        if(use_state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED
                       ||  use_state == E_RCM_USE_ASSIGNMENT_STATE_PENDING)
                        {
                            XDEBUG_ASSERT(p_possible_loser_set->n_jobs < p_possible_loser_set->job_list_size);

                            p_possible_loser_set->p_job_list[p_possible_loser_set->n_jobs] = loop_job_hndl;

                            ++(p_possible_loser_set->n_jobs);

                            break;
                        }
                    }
                }
            }
        }
    } while((num_returned > 0) && (is_dirty == XFALSE));

    XDEBUG_EXIT_POINT;

    RCM_FW_UTIL_CloseIterator(&iterator_token, itr);

    if(stat != X_OK)
    {
        p_possible_loser_set->n_jobs = 0;
        p_participating_set->n_jobs = 0;
    }

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IMM_ALGO_OpenNewJobContext(_in_ ImmAlgorithmContext*   imm_algo_context)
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
    OBC_READ_ITERATOR                   temp_itr = XNULL;
    int                                 num_jobs = 0;
    IteratorToken_t                     iterator_token;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    resources;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_OpenNewJobContext);

    RCM_FW_UTIL_GetIteratorForView(E_RCM_VIEW_ID_PARTICPATING_JOBS_IN_RIC,
                                   XTRUE,
                                   &imm_algo_context->context_info.req_res_type,
                                   &temp_itr,
                                   &iterator_token);

    stat = OBC_Iterator_GetSize(temp_itr, &num_jobs);
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "num of jobs in new context is %d", num_jobs);

    stat = RCM_CONTEXT_Open(num_jobs,
                            temp_itr,
                            &resources,
                            imm_algo_context->context_info.rcm_job_client,
                            E_CTX_REF_POINT_CURRENT);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;

    RCM_FW_UTIL_CloseIterator(&iterator_token, temp_itr);

    XDEBUG_LOW_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC void IMM_ALGO_SortJobs(ImmAlgoJobSet*  p_job_set)
{
    qsort(p_job_set->p_job_list, p_job_set->n_jobs, sizeof(XRCM_JOB_HANDLE), IMM_ALGO_Comparator);
}

PRVFUNC int IMM_ALGO_Comparator(_in_ const void*    p_lhs_elem,
                                _in_ const void*    p_rhs_elem)
{
    XSTATUS             stat = X_OK;

    RCM_JOB*            p_lhs_job = XNULL;
    RCM_JOB*            p_rhs_job = XNULL;
    XRCM_JOB_HANDLE*    p_lhs_handle = (XRCM_JOB_HANDLE*) p_lhs_elem;
    XRCM_JOB_HANDLE*    p_rhs_handle = (XRCM_JOB_HANDLE*) p_rhs_elem;

    int                 result = 0;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_Comparator);

    stat = JOBS_GetJobByHandle(*p_lhs_handle, &p_lhs_job);
    XDEBUG_ASSERT(stat == X_OK);

    stat = JOBS_GetJobByHandle(*p_rhs_handle, &p_rhs_job);
    XDEBUG_ASSERT(stat == X_OK);

    stat = CP_CompareJobs(p_lhs_job, p_rhs_job, E_CP_COMPARISON_TYPE_TUNER_IMM, &result);
    XDEBUG_ASSERT(stat == X_OK);

    USE_STAT(stat);                 /* avoid warning in non-debug version */

    /* Reverse result sign for Descending order sort */
    return (result * -1);
}

PRVFUNC XSTATUS IMM_ALGO_RefinePossibleLosers(_in_ ImmAlgorithmContext*   imm_algo_context,
                                              _in_ XRCM_JOB_HANDLE        requesting_job_hndl)
{
    XSTATUS         stat = X_OK;
    int             comparison_result = 0;
    RCM_JOB*        p_requesting_job = 0;

    ImmAlgoJobSet*  possible_loser_set = &imm_algo_context->possible_loser_set;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_RefinePossibleLosers);

    XDEBUG_HIGH_REPORT_1(0u, "Reference job handle 0x%lx", requesting_job_hndl);

    stat = JOBS_GetJobByHandle(requesting_job_hndl, &p_requesting_job);
    XERR_AB(stat == X_OK);

    /* exit loop when no more jobs or by break */
    while(possible_loser_set->n_jobs > 0)
    {
        if(requesting_job_hndl != possible_loser_set->p_job_list[0])
        {
            RCM_JOB*    p_temp_job = 0;

            /* Get job object */
            stat = JOBS_GetJobByHandle(possible_loser_set->p_job_list[0], &p_temp_job);
            XERR_AB(stat == X_OK);

            XDEBUG_HIGH_REPORT_1(0u, "Next possible loser 0x%lx", possible_loser_set->p_job_list[0]);

            stat = CP_CompareJobs(p_requesting_job,
                                  p_temp_job,
                                  E_CP_COMPARISON_TYPE_TUNER_IMM,
                                  &comparison_result);
            XERR_OK_AB(stat);
        }

        if(comparison_result > 0)
        {
            /* Left hand side is greater than requesting_job_hndl in current index. The set is
               sorted in decreasing order so we break when finding the first
                    matching requesting_job_hndl. */
            XDEBUG_HIGH_REPORT_0(0u, "break");
            break;
        }

        /* Job is of greater or equal priority to reference requesting_job_hndl,
                 as a result actual_num_jobs will be reduced by one */
        IMM_ALGO_CutJob(possible_loser_set, possible_loser_set->p_job_list[0]);
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS IMM_ALGO_UpdateContext(_in_ ImmAlgorithmContext*   imm_algo_context)
{
    return X_OK;
}

PRVFUNC XSTATUS IMM_ALGO_RemoveLosersInAlgoSet(_in_ ImmAlgorithmContext*   imm_algo_context)
{
    int i = 0;

    for(; i < imm_algo_context->current_loser_set.n_jobs; i++)
    {
        IMM_ALGO_CutJob(&imm_algo_context->participating_set,
                        imm_algo_context->current_loser_set.p_job_list[i]);
        IMM_ALGO_CutJob(&imm_algo_context->possible_loser_set,
                        imm_algo_context->current_loser_set.p_job_list[i]);
    }

    return X_OK;
}

PRVFUNC void IMM_ALGO_CutJob(_in_out_ ImmAlgoJobSet*     p_jobs_set,
                             _in_ XRCM_JOB_HANDLE        job_to_cut)
{
    XBOOL   is_job_in_set = XFALSE;
    int     i = 0;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_CutJob);

    for(i = 0; i < p_jobs_set->n_jobs; ++i)
    {
        if(p_jobs_set->p_job_list[i] == job_to_cut)
        {
            is_job_in_set = XTRUE;

            /* Defragment array */
            while(i < (p_jobs_set->n_jobs - 1))
            {
                p_jobs_set->p_job_list[i] = p_jobs_set->p_job_list[i + 1];
                ++i;
            }
            break;
        }
    }

    if(is_job_in_set)
    {
        /* Update set size */
        (p_jobs_set->n_jobs)--;
    }
    else
    {
        XDEBUG_WARNING_1(0u, "Job 0x%lx not found in set", job_to_cut);
    }

    return;
}

PRVFUNC XSTATUS IMM_ALGO_RunJob(_in_ ImmAlgorithmContext*   imm_algo_context,
                                _in_ XRCM_JOB_HANDLE        requesting_job_hndl)
{
    XSTATUS                 stat = X_OK;
    int                     bitmap = 0;
    int                     i;
    EXTENDED_CONFLICT_INFO  extended_info;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_RunJob)

    ImmAlgoJobSet*          p_loser_set = &imm_algo_context->current_loser_set;
    ImmAlgoJobSet*          p_possible_loser_set = &(imm_algo_context->possible_loser_set);

    /* Initialize return value */
    p_loser_set->n_jobs = 0;

    /* Initial bitmap (all 1's) - no jobs are revoked. */
    for(bitmap = (1 << p_possible_loser_set->n_jobs) - 1; bitmap >= 0; --bitmap)
    {
        stat = IMM_ALGO_RevokeResourcesAccordingToBitmap(imm_algo_context, bitmap);
        XERR_OK_AB(stat);

        /* Try to assign requesting job */
        stat = RM_AssignJobResources(requesting_job_hndl, &extended_info);
        XERR_AB(stat == X_OK);

        if(extended_info.rm_info.type == E_RM_CONF_INFO_TYPE_UNDEF)
        {
            XDEBUG_HIGH_REPORT_1(0u, "Assignment succeeded on hex bitmap 0x%x", bitmap);

            stat = IMM_ALGO_HandleConflictWinner(imm_algo_context, requesting_job_hndl);
            XERR_OK_AB(stat);

            stat = IMM_ALGO_HandleConflictLosers(imm_algo_context);
            XERR_OK_AB(stat);

            break;
        }

        for(i = 0; i < p_loser_set->n_jobs; ++i)
        {
            XDEBUG_HIGH_REPORT_1(0u, "Reset job number 0x%lx ", p_loser_set->p_job_list[i]);
            stat = RCM_CONTEXT_ResetJob(p_loser_set->p_job_list[i]);
            XERR_OK_AB(stat);
        }

        p_loser_set->n_jobs = 0;
    }

    if(requesting_job_hndl == imm_algo_context->conflict_cause_job_handle_clone_ctx)
    {
        if(imm_algo_context->context_info.p_info->construction_info.p_internal_info->p_fail_reason != NULL)
        {
	        XBOOL   is_holding = XFALSE;
	
	        stat = RCM_FW_UTIL_IsJobLogicallyHoldingItsResource(requesting_job_hndl, &is_holding);
	        XERR_OK_AB(stat);
	
	        if(is_holding == XFALSE)
	        {
	            stat = IMM_ALGO_HandleDeniedAssignment(imm_algo_context, requesting_job_hndl);
	            XERR_OK_AB(stat);
	        }
    	}
    }

    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

PRVFUNC XSTATUS IMM_ALGO_HandleDeniedAssignment(_in_ ImmAlgorithmContext*   imm_algo_context,
                                                _in_ XRCM_JOB_HANDLE        lost_job_hndl)
{
    XSTATUS                             stat = X_OK;
    XULONG                              resources;
    XUCHAR                              no_of_resources;
    XRCM_JOB_SET                        jobs_with_res_set;
    XRCM_JOB_HANDLE                     res_holders[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
    RCM_JOB_FAIL_REASON_INFO*           p_info;
    RCM_ASSOCIATE_WITH_RESOURCE_DATA    data;
    RCM_VIEW_ID                         ids_list[] = { E_RCM_DEFAULT_VIEW_ID, E_RCM_VIEW_LOGICALLY_HOLDING_RESOURCE_ID };
    void*                               p_views_data[] = { XNULL, XNULL };
    int                                 tail_max_jobs = 0;
    int                                 i;
    XDEBUG_DEFINE_FUNC(IMM_ALGO_HandleDeniedAssignment);

    jobs_with_res_set.p_jobs = res_holders;
    jobs_with_res_set.actual_num_jobs = 0;
    jobs_with_res_set.max_jobs = MAX_JOBS_LOGICALLY_HOLDING_RESOURCE;

    p_info = imm_algo_context->context_info.p_info->construction_info.p_internal_info->p_fail_reason;
    p_info->reason = E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC; //todo-change
    p_info->num_jobs = 0;

    stat = RCM_FW_UTIL_GetRequiredResources(lost_job_hndl, &resources, &no_of_resources);
    XERR_OK_AB(stat);

    data.res_data_check_type = RESOURCE_DATA_CHECK_TYPE_MASK;
    data.resource_type = resources;
    data.use_state_mask = (RCM_USE_STATE)(E_RCM_USE_STATE_ASSIGNED | E_RCM_USE_STATE_PENDING);

    p_views_data[1] = &data;

    stat = VIEWS_MANAGER_GetViewsChainContents(2,
                                               ids_list,
                                               p_views_data,
                                               XFALSE,
                                               jobs_with_res_set.max_jobs,
                                               jobs_with_res_set.p_jobs,
                                               &jobs_with_res_set.actual_num_jobs,
                                               &tail_max_jobs);
    XERR_OK_AB(stat);

    XDEBUG_ASSERT(jobs_with_res_set.actual_num_jobs >= 0);
    XDEBUG_ASSERT(tail_max_jobs <= jobs_with_res_set.max_jobs);

    for(i = 0; i < jobs_with_res_set.actual_num_jobs; i++)
    {
        RCM_JOB*        p_job;
        RCM_JOB_TYPE    job_type;
        XBOOL           add_job = XTRUE;

        stat = JOBS_GetClonedJobParent(jobs_with_res_set.p_jobs[i], &(jobs_with_res_set.p_jobs[i]));
        XERR_OK_AB(stat);

        stat = JOBS_GetJobByHandle(jobs_with_res_set.p_jobs[i], &p_job);
        XERR_OK_AB(stat);

        stat = JOB_GetType(p_job, &job_type);
        XERR_OK_AB(stat);

        switch(job_type)
        {
            case E_RCM_JOB_TYPE_LIVE:
#if defined (XTVSER_FEATURE_STREAMING_SUPPORT)  || defined(XTVSER_FEATURE_LIVE_STREAMING)
			case E_RCM_JOB_TYPE_STREAMING:
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            case E_RCM_JOB_TYPE_TRANSCODE:
#endif
                break;

            case E_RCM_JOB_TYPE_RECORDING:
                {
                    XULONG  record_state;

                    stat = RCM_FW_UTIL_GetUI32Property(p_job, E_REC_PROP_RECORD_STATE, &record_state);
                    XERR_OK_AB(stat);

                    if(record_state != E_RECORD_STATE_BODY)
                    {
                        add_job = XFALSE;
                    }
                }
                break;

            default:
                add_job = XFALSE;
                break;
        }

        if(add_job == XTRUE)
        {
            if(p_info->num_jobs >= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS)
            {
                XDEBUG_ERROR_1(0u, "Too many jobs %d. Suspicion: Late EIT on too many jobs", p_info->num_jobs);
                break;
            }

            p_info->job[p_info->num_jobs] = jobs_with_res_set.p_jobs[i];
            ++(p_info->num_jobs);
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}




/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IMM_ALGO_HandleConflictLosers (_in_ ImmAlgorithmContext * imm_algo_context)
{

    XSTATUS                 stat = X_OK;
    int                     i = 0;  /* Loop variable */
    RCM_JOB_TYPE            job_type = E_RCM_JOB_TYPE_UNDEF;
    ImmAlgoJobSet*          p_losers_set = &imm_algo_context->current_loser_set;
    ResolutionSet*          p_resolution_set = &imm_algo_context->resolution_set;
    ImmAlgoResolutionInfo*  p_resolution;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_HandleConflictLosers);

    /* Denote revoked jobs as conflict losers */
    for(i = 0; i < p_losers_set->n_jobs; ++i)
    {
        XDEBUG_ASSERT(p_resolution_set->n_resolutions < MAX_PARTICIPATING_JOBS_IN_RIC);

        p_resolution = &p_resolution_set->resolution_list[p_resolution_set->n_resolutions];
        ++(p_resolution_set->n_resolutions);

        stat = JOB_GetTypeByHandle(p_losers_set->p_job_list[i], &job_type);
        XERR_OK_AB(stat);

        p_resolution->resolution_type = E_RIC_RESOLUTION_TYPE_LOSER;
        p_resolution->rm_resolution_info.instruction.job = p_losers_set->p_job_list[i];

        switch(job_type)
        {
            case E_RCM_JOB_TYPE_RECORDING:
                {
                    stat = RCM_FW_UTIL_GetDeniedInfoJobs(p_resolution->rm_resolution_info.instruction.info.job, &p_resolution->rm_resolution_info.instruction.info.num_jobs);
                    XERR_OK_AB(stat);
                }
                break;

            case E_RCM_JOB_TYPE_LIVE:
            case E_RCM_JOB_TYPE_REVIEW_BUFFER:
            case E_RCM_JOB_TYPE_DATA_ACQUISITION:
#if defined (XTVSER_FEATURE_STREAMING_SUPPORT)  || defined(XTVSER_FEATURE_LIVE_STREAMING)
			case E_RCM_JOB_TYPE_STREAMING:
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
			case E_RCM_JOB_TYPE_TRANSCODE:
#endif
                break;

            default:
                XDEBUG_ASSERT_ZERO("not expected");
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IMM_ALGO_HandleConflictWinner(_in_ ImmAlgorithmContext*   imm_algo_context,
                                              _in_ XRCM_JOB_HANDLE        requesting_job_hndl)
{

    XSTATUS                             stat = X_OK;
    XRCM_JOB_HANDLE                     parent_job_hndl = XRCM_JOB_HANDLE_ILLEGAL;
    RCM_JOB*                            p_parent_job;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    parent_assignment;
    RCM_RESOURCE_USES_ASSIGNMENT*       p_resource = 0;
    int                                 j;
    XBOOL                               res_found = XFALSE;
    XBOOL                               res_state_required = XFALSE;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_HandleConflictWinner)

    stat = JOBS_GetClonedJobParent(requesting_job_hndl,
                                                                                     &parent_job_hndl);
    XERR_OK_AB(stat);

    stat = JOBS_GetJobByHandle(parent_job_hndl, &p_parent_job);
    XERR_OK_AB(stat);

    stat = JOB_GetCurrentAssignment(p_parent_job, &parent_assignment);
    XERR_OK_AB(stat);

    for(j = 0; j < parent_assignment.num_assignments; j++)
    {
        int                             i;
        RCM_RESOURCE_USES_ASSIGNMENT*   p_resource = &parent_assignment.resource_assignments[j];

        if(p_resource->resource_identifier.resource_type & imm_algo_context->context_info.
               req_res_type)
        {
            res_found = XTRUE;

            for(i = 0; i < p_resource->num_uses; i++)
            {
                RCM_USE_ASSIGNMENT_STATE    use_state = p_resource->use_assignments[i].state;

                if(use_state == E_INTERNAL_RESOURCE_USE_STATE_REQUIRED)
                {
                    res_state_required = XTRUE;
                    break;
                }
            }
        }
    }

    if((!res_found) || (res_state_required))
    {
        ImmAlgoResolutionInfo*  p_resolution_info = &imm_algo_context->resolution_set.
            resolution_list[imm_algo_context->resolution_set.n_resolutions];
        imm_algo_context->resolution_set.n_resolutions++;

        p_resolution_info->resolution_type = E_RIC_RESOLUTION_TYPE_WINNER;
        p_resolution_info->rm_resolution_info.instruction.job = requesting_job_hndl;

        XDEBUG_ASSERT(imm_algo_context->resolution_set.n_resolutions < MAX_PARTICIPATING_JOBS_IN_RIC);
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "Winner resolution for 0x%lx is ignored", parent_job_hndl);
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IMM_ALGO_RevokeResourcesAccordingToBitmap(_in_ ImmAlgorithmContext*   imm_algo_context,
                                                          _in_ int                    bitmap)
{
    XSTATUS         stat = X_OK;
    int             i = 0;  /* Loop variable */
    ImmAlgoJobSet*  p_loser_set = &imm_algo_context->current_loser_set;
    ImmAlgoJobSet*  p_possible_loser_set = &imm_algo_context->possible_loser_set;
    int             num_jobs = p_possible_loser_set->n_jobs;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_RevokeResourcesAccordingToBitmap);

    /* Reset p_losers_set. */
    p_loser_set->n_jobs = 0;

    /* Assert correct size of bitmap */
    XDEBUG_ASSERT((((1 << num_jobs) - 1) >= bitmap) && (bitmap >= 0));

    for(i = 0; i < num_jobs; ++i)
    {
        /* Revoke resources according to bitmap */
        if((bitmap & 1) == 0)
        {
            XDEBUG_LOW_REPORT_1(0u,
                                "Revoking resources from job 0x%lx ",
                                p_possible_loser_set->p_job_list[num_jobs - i - 1]);

            stat = IMM_ALGO_RevokeResources(p_possible_loser_set->p_job_list[num_jobs - i - 1]);
            XERR_AB(stat == X_OK);

            XDEBUG_ASSERT(p_loser_set->n_jobs < p_loser_set->job_list_size);

            /* Update the set of the losers jobs. */
            p_loser_set->p_job_list[p_loser_set->n_jobs] = p_possible_loser_set->p_job_list[num_jobs - i - 1];

            /* Increase the actual number of losers. */
            ++(p_loser_set->n_jobs);
        }

        /*  Right shift to check next job */
        bitmap = bitmap >> 1;
    }

    XDEBUG_EXIT_POINT;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IMM_ALGO_RevokeResources(_in_ XRCM_JOB_HANDLE    job_hndl)
{
    XSTATUS                             stat = X_OK;
    int                                 i = 0;
    XBOOL                               fix_needed = XFALSE;
    RCM_JOB*                            p_job = 0;
    RCM_JOB_TYPE                        job_type;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    assignment_set;

    XDEBUG_DEFINE_FUNC(IMM_ALGO_RevokeResources);

    stat = JOBS_GetJobByHandle(job_hndl, &p_job);
    XERR_AB(stat == X_OK);

    stat = JOB_GetType(p_job, &job_type);
    XERR_AB(stat == X_OK);

    /* if this is a recording job_hndl, getting its record state */
    if(job_type == E_RCM_JOB_TYPE_RECORDING)
    {
        XUCHAR  record_state;

        stat = RCM_FW_UTIL_GetUI8Property(p_job, E_REC_PROP_RECORD_STATE, &record_state);
        XERR_OK_AB(stat);

        XDEBUG_HIGH_REPORT_2(0u, "Job 0x%lx Record state %d", job_hndl, record_state);
        XERR_AB(stat == X_OK);

        if(record_state == E_RECORD_STATE_BODY)
        {
            fix_needed = XTRUE;
        }
    }

    /* In order to revoke job_hndl's resources we declare an assignment update */
    stat = JOB_BeginAssignmentUpdate(p_job);
    XERR_AB(stat == X_OK);

    /* Get resources currently held by job_hndl */
    stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
    XERR_AB(stat == X_OK);

    XDEBUG_HIGH_REPORT_2(0u, "job_hndl handle %d num resources in assignment %d", job_hndl, assignment_set.num_assignments);

    stat = RESOURCES_SET_ReleaseAllAssignment(&assignment_set);
    XERR_OK_AB(stat);

    if(fix_needed == XTRUE)
    {
        stat = RESOURCES_SET_RestoreResourceUse(F_RCM_RESOURCE_TYPE_DISK, E_RCM_USE_TYPE_DISK_SPACE, &assignment_set);
        XERR_OK_AB(stat);
    }

    for(i = 0; i < assignment_set.num_assignments; ++i)
    {
        if(assignment_set.resource_assignments[i].num_uses > 0)
        {
            stat = JOB_SetResourceAssignment(p_job, &(assignment_set.resource_assignments[i]));
        }

        XERR_OK_AB(stat);
    }

    stat = JOB_EndAssignmentUpdate(p_job);
    XERR_AB(stat == X_OK);

    XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

/*---------------------------------------------------------------------------*/
PRVFUNC void RIC_INTL_DumpSortedSet(ImmAlgoJobSet*  p_set,
                                    XUCHAR*         p_setName)
{
    XDEBUG_DEFINE_FUNC(DumpSortedSet)

    XSTATUS   stat = X_OK;

    int                                         i;
    int                                         num_job_instances = 0;

    XRCM_JOB_HANDLE                             current_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    XRCM_JOB_HANDLE                             parent_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

    char                                        str_to_print[80];
    char                                        temp_str[25];

    XDEBUG_LOW_REPORT_1(0u, "The order of jobs that %s in Imm algorithm", p_setName);

    for(i = 0; i < p_set->n_jobs; ++i)
    {
        /* Init of string */
        sprintf(str_to_print, "Job 0x%lx ", p_set->p_job_list[i]);

        current_job_handle = p_set->p_job_list[i];
        num_job_instances = 1;

        /* Get jobs ancestors and continue filling array */
        while(num_job_instances < RCM_MAX_CONTEXTS)
        {
            stat = JOBS_GetClonedJobParent(current_job_handle, &parent_job_handle);
            if((parent_job_handle == XRCM_JOB_HANDLE_ILLEGAL) || (stat != X_OK))
            {
                break;
            }

            /* Add job to string */
            sprintf(temp_str, "parent[%d] 0x%lx ", num_job_instances, parent_job_handle);
            strcat(str_to_print, temp_str);

            current_job_handle = parent_job_handle;
            num_job_instances++;
        }   /* while */

        XDEBUG_LOW_REPORT_1(0u, "%s", str_to_print);
    }
}
#endif /* DEBUG*/
