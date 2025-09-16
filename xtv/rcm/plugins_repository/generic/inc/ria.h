#ifndef __RIA_H__
#define __RIA_H__

#include "rcm.h"
#include "rcm_common.h"
#include "conflict.h"
typedef enum
{
    E_RIC_RESOLUTION_TYPE_WINNER,
    E_RIC_RESOLUTION_TYPE_LOSER
} E_RIC_RESOLUTION_TYPE;

typedef struct _ImmAlgoResolutionInfo
{
    E_RIC_RESOLUTION_TYPE           resolution_type;
    RM_COMMIT_RESOLUTION_JOB_INFO   rm_resolution_info;
} ImmAlgoResolutionInfo;

typedef struct _ResolutionSet
{
    ImmAlgoResolutionInfo   resolution_list[MAX_PARTICIPATING_JOBS_IN_RIC];
    XUSHORT                 n_resolutions;
} ResolutionSet;

typedef struct _ImmAlgoJobSet
{
    XRCM_JOB_HANDLE*    p_job_list;
    XUSHORT             n_jobs;
    XUSHORT             job_list_size;
} ImmAlgoJobSet;

typedef XSTATUS (*cfn_preprocess_context) (_in_ void *p_imm_algo_context, _in_ void *p_user_data);
typedef XSTATUS (*cfn_postprocess_context) (_in_ void *p_imm_algo_context, _in_ void *p_user_data);
typedef XSTATUS (*cfn_algorithm_set_job_filter)
    (
        _in_ void *p_imm_algo_context,
        _in_ XRCM_JOB_HANDLE job_handle,
        _in_ void *p_user_data,
        _in_ XBOOL * p_is_filtered
    );

typedef struct _ImmAlgoContextInitInfo
{
    CONFLICT_CONSTRUCTION_INFO*     p_info;
    void*                           user_data;
    RCM_CLIENT_HANDLE               rcm_job_client;
    RCM_RESOURCE_TYPE               req_res_type;

    cfn_preprocess_context          pfn_preprocess_context;
    cfn_postprocess_context         pfn_postprocess_context;
    cfn_algorithm_set_job_filter    pfn_algorithm_set_job_filter;
} ImmAlgoContextInitInfo;

typedef struct _ImmAlgorithmContext
{
    ImmAlgoContextInitInfo      context_info;

    XRCM_JOB_HANDLE             participating_list[MAX_PARTICIPATING_JOBS_IN_RIC];
    XRCM_JOB_HANDLE             possible_loser_list[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];
    XRCM_JOB_HANDLE             current_loser_list[MAX_JOBS_LOGICALLY_HOLDING_RESOURCE];

    ResolutionSet               resolution_set;
    ImmAlgoJobSet               participating_set;
    ImmAlgoJobSet               possible_loser_set;
    ImmAlgoJobSet               current_loser_set;
    RCM_JOB_FAIL_REASON_INFO*   p_fail_reason_info;
    XRCM_JOB_HANDLE             conflict_cause_job_handle_parent_ctx;
    XRCM_JOB_HANDLE             conflict_cause_job_handle_clone_ctx;

} ImmAlgorithmContext;

PUBFUNC XSTATUS IMM_ALGO_CreateContext(_in_ ImmAlgoContextInitInfo* p_imm_algo_init_info, _out_ ImmAlgorithmContext ** pp_imm_algo_context);
PUBFUNC XSTATUS IMM_ALGO_DestroyContext(_in_ ImmAlgorithmContext* p_imm_algo_context);
PUBFUNC XSTATUS IMM_ALGO_Run(_out_ ImmAlgorithmContext* p_imm_algo_context);

#endif /*__RIA_H__*/
