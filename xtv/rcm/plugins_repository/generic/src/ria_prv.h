#ifndef __RS_PRV_H__
#define __RS_PRV_H__

PRVFUNC XSTATUS IMM_ALGO_OpenNewJobContext(_in_ ImmAlgorithmContext* imm_algo_context);
PRVFUNC XSTATUS IMM_ALGO_RunAlgorithm(_in_ ImmAlgorithmContext* imm_algo_context);
PRVFUNC void    IMM_ALGO_SortJobs(ImmAlgoJobSet* p_job_set);
PRVFUNC int     IMM_ALGO_Comparator(_in_ const void* p_lhs_elem, _in_ const void* p_rhs_elem);
PRVFUNC void    IMM_ALGO_CutJob(_in_out_ ImmAlgoJobSet* p_jobs_set, _in_ XRCM_JOB_HANDLE job_to_cut);
PRVFUNC XSTATUS IMM_ALGO_RefinePossibleLosers(_in_ ImmAlgorithmContext* imm_algo_context, _in_ XRCM_JOB_HANDLE requesting_job_hndl);
PRVFUNC XSTATUS IMM_ALGO_RemoveLosersInAlgoSet(_in_ ImmAlgorithmContext* imm_algo_context);
PRVFUNC XSTATUS IMM_ALGO_RunJob(_in_ ImmAlgorithmContext* imm_algo_context, _in_ XRCM_JOB_HANDLE requesting_job);
PRVFUNC XSTATUS IMM_ALGO_UpdateContext(_in_ ImmAlgorithmContext* imm_algo_context);

PRVFUNC XSTATUS IMM_ALGO_GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE jobs_list[], _out_ int* p_num_jobs);
PRVFUNC XSTATUS IMM_ALGO_HandleConflictLosers(_in_ ImmAlgorithmContext* imm_algo_context);
PRVFUNC XSTATUS IMM_ALGO_HandleConflictWinner(_in_ ImmAlgorithmContext* imm_algo_context, _in_ XRCM_JOB_HANDLE requesting_job_hndl);
PRVFUNC XSTATUS IMM_ALGO_RevokeResources(_in_ XRCM_JOB_HANDLE job_hndl);
PRVFUNC XSTATUS IMM_ALGO_RevokeResourcesAccordingToBitmap(_in_ ImmAlgorithmContext* imm_algo_context, _in_ int bitmap);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
PRVFUNC void    RIC_INTL_DumpSortedSet(ImmAlgoJobSet* p_set, XUCHAR* p_setName);
#else
#define RIC_INTL_DumpSortedSet(a, b)
#endif

PRVFUNC XSTATUS IMM_ALGO_HandleDeniedAssignment(_in_ ImmAlgorithmContext* imm_algo_context, _in_ XRCM_JOB_HANDLE losed_job_hndl);
PRVFUNC XSTATUS IMM_ALGO_InitContext(_in_ ImmAlgorithmContext* imm_algo_context, _in_ ImmAlgoContextInitInfo* p_imm_algo_init_info);

PRVFUNC XSTATUS IMM_ALGO_PrepareImmAlgoContext(_in_ ImmAlgorithmContext* p_imm_algo_context);
PRVFUNC XSTATUS IMM_ALGO_CloseImmAlgoContext(_in_ ImmAlgorithmContext* p_imm_algo_context);
PRVFUNC XSTATUS IMM_ALGO_GetAlgorithmSets(_in_ ImmAlgorithmContext* imm_algo_context);

#endif /*__RS_PRV_H__*/
