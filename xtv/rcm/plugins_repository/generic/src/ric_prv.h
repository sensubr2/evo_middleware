#ifndef __RIC_PRV_H__
#define __RIC_PRV_H__

PRVFUNC void    RIC_INTL_PerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator);
PRVFUNC void    RIC_INTL_RetryAssignment(_in_ XRCM_JOB_HANDLE job);
PRVFUNC XSTATUS RIC_INTL_ReceiveMsg(_in_ XMSG* p_msg);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_Construct(_in_out_ CONFLICT* p_conflict, _in_ CONFLICT_CONSTRUCTION_INFO* p_info);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_Destruct(_in_out_ CONFLICT* p_conflict);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_UpdateConflict(_in_ CONFLICT* p_conflict, _in_ EXTENDED_CONFLICT_INFO* p_info);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_IsOpen(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_open);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_GetInfo(_in_ CONFLICT* p_conflict, _out_ CONFLICT_INFO* p_info);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_GetStringInfo(_in_ CONFLICT* p_conflict, _out_ char* p_string_info);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryInit(_in_ CONFLICT*                  p_conflict,
                                           _in_ XRCM_QUERY_TYPE            type,
                                           _in_ XRCM_QUERY_PARAMETERS*     query_parameters,
                                           _in_ XRCM_SESSION_HANDLE        session_handle,
                                           _in_ XRCM_QUERY_HANDLE          query_handle);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryTerm(_in_ CONFLICT* p_conflict, _in_ XRCM_QUERY_HANDLE query_handle);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_CommitResolution(_in_ CONFLICT*              p_conflict,
                                                  _in_ XRCM_SESSION_HANDLE    session_handle,
                                                  _in_ XBOOL                  only_if_resolved,
                                                  _out_ XBOOL*                p_is_resolved);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_TestResolution(_in_ CONFLICT* p_conflict, _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL* p_is_resolved);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_GetResolutionBuffer(_in_ CONFLICT* p_conflict, _out_ RESOLUTION* p_resolution);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_ReleaseResolutionBuffer(_in_ CONFLICT* p_conflict, _out_ RESOLUTION* p_resolution);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_IsResolved(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_resolved);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryGetNextJobs(_in_ CONFLICT*              p_conflict,
                                                  _in_ XRCM_SESSION_HANDLE    session_handle,
                                                  _in_ XRCM_QUERY_HANDLE      query_handle,
                                                  _in_out_ XRCM_JOB_SET*      p_jobs);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryGetPrevJobs(_in_ CONFLICT*              p_conflict,
                                                  _in_ XRCM_SESSION_HANDLE    session_handle,
                                                  _in_ XRCM_QUERY_HANDLE      query_handle,
                                                  _in_out_ XRCM_JOB_SET*      p_jobs);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryGetNumSets(_in_ CONFLICT*              p_conflict,
                                                 _in_ XRCM_SESSION_HANDLE    session_handle,
                                                 _in_ XRCM_QUERY_HANDLE      query_handle,
                                                 _out_ int*                  p_num_sets);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_QueryGetNumJobs(_in_ CONFLICT*              p_conflict,
                                                 _in_ XRCM_SESSION_HANDLE    session_handle,
                                                 _in_ XRCM_QUERY_HANDLE      query_handle,
                                                 _in_ int                    set_index,
                                                 _out_ int*                  p_num_jobs);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_UpdateResolution(_in_ CONFLICT*              p_conflict,
                                                  _in_ XRCM_SESSION_HANDLE    session_handle,
                                                  _in_ XRCM_JOB_HANDLE        job,
                                                  _in_ RESOLUTION_ACTION      action,
                                                  _in_ CONFLICT_CANCEL_INFO*  p_info);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_ResetResolution(_in_ CONFLICT* p_conflict, _in_ XRCM_SESSION_HANDLE session_handle);

PRVFUNC XSTATUS RIC_INTL_VT_FUNC_ReleaseHandle(_in_ CONFLICT* p_conflict, _in_ XCLIENT_ID client, _out_ XBOOL* p_unregister);

PRVFUNC XSTATUS RIC_INTL_Prepare(_in_ ResImmConf_t* p_res_imm_conf, _in_out_ CONFLICT_CONSTRUCTION_INFO* p_info);
PRVFUNC XSTATUS RIC_ExecuteResolutions(_in_ ResImmConf_t* p_res_imm_conf);
PRVFUNC XSTATUS RIC_RunImmAlgorithm(_in_ ResImmConf_t* p_res_imm_conf);
PRVFUNC XSTATUS RIC_PreProcessImmAlgoContext(void*p_imm_algo_context, void*p_user_data);
PRVFUNC XSTATUS RIC_PostProcessImmAlgoContext(void*p_imm_algo_context, void*p_user_data);
PRVFUNC XSTATUS RIC_CloseImmAlgoContext(_in_ ResImmConf_t* p_res_imm_conf);
PRVFUNC XSTATUS RIC_PrepareImmAlgoContext(_in_ ResImmConf_t* p_res_imm_conf, _in_out_ CONFLICT_CONSTRUCTION_INFO* p_info);

PRVFUNC XSTATUS RIC_INTL_IsBeyondNominalEndTime(_in_ RCM_JOB* p_job, _out_ XBOOL* p_is_beyon_nominal_end_time);
PRVFUNC XBOOL   RIC_INTL_IsInterestingResourcesReleased(_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET* p_released_set);

PRVFUNC XBOOL   RIC_INTL_IsChannelChange(_in_ ResImmConf_t* p_this);
PRVFUNC XBOOL   RIC_INTL_IsLiveAssign(_in_ ResImmConf_t* p_this);

PRVFUNC XSTATUS RIC_INTL_GetMonitoredJobs(_in_ ResImmConf_t*          p_this,
                                          _out_ MONITORED_JOB_SET*    p_monitored_job_set,
                                          _out_ XRCM_JOB_HANDLE*      p_forceTune_job);

PRVFUNC XSTATUS RIC_INTL_NotifyToCheckFutureConflicts(void);
PRVFUNC XSTATUS RIC_INTL_NotifyEPG(_in_ ResImmConf_t*          p_this,
                                   _in_ XRCM_CONFLICT_HANDLE   conf_handle,
                                   _in_ XNOTIFY_TYPE           notify_type);
PRVFUNC XSTATUS RIC_INTL_GetEPGInfo(_in_ ResImmConf_t*  p_this);
PRVFUNC XSTATUS RIC_INTL_IsUpdateDue2ChannleChangeOnSameService(_in_ XRCM_JOB_HANDLE            monitored_hndl,
                                                                _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                                                _out_ XBOOL*                    p_cc_same_service);
PRVFUNC XSTATUS RIC_INTL_UpdateConflictWithNewLiveOnSameService(_in_ XRCM_JOB_HANDLE    old_live_job,
                                                                _in_ XRCM_JOB_HANDLE    new_live_job);
PRVFUNC XSTATUS RIC_INTL_IsInfoRelevant(ResImmConf_t*               res_imm_conf,
                                        CONFLICT_CONSTRUCTION_INFO*     p_info,
                                        XBOOL*                          p_is_info_relevant);
PRVFUNC XSTATUS RIC_INTL_IsInternalConfCauseInfoRelevant(ResImmConf_t*           res_imm_conf,
                                                         EXTENDED_CONFLICT_INFO*     p_conf_cause_info,
                                                         XBOOL*                      p_is_info_relevant);
PRVFUNC XSTATUS RIC_INTL_IsExternalInfoRelevant(ResImmConf_t*                       res_imm_conf,
                                                CONFLICT_EXTERNAL_CONSTRUCTION_INFO*    p_external_info,
                                                XBOOL*                                  p_is_info_relevant);
PRVFUNC XSTATUS RIC_INTL_InitConflict(ResImmConf_t*                   res_imm_conf,
                                      CONFLICT_CONSTRUCTION_INFO*     p_info);
PRVFUNC XSTATUS RIC_INTL_CheckIsConflictForMonitoredJob(ResImmConf_t*       p_this,
                                                        MONITORED_JOB_SET*  p_monitored_job_set,
                                                        XRCM_JOB_HANDLE*    p_forceTune_job,
                                                        XBOOL*              p_is_conflict_raised);
PRVFUNC XSTATUS RIC_INTL_UpdateInternal(_in_ CONFLICT*                  p_conflict,
                                        _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                        _in_ XBOOL                      suppress_msg);
PRVFUNC XSTATUS RIC_FindAndResolve(_in_ ResImmConf_t*                      p_res_imm_conf,
                                   _in_out_ CONFLICT_CONSTRUCTION_INFO*    p_info);
PRVFUNC XSTATUS RIC_INTL_Prepare(_in_ ResImmConf_t*                  p_res_imm_conf,
                                 _in_out_ CONFLICT_CONSTRUCTION_INFO*    p_info);
PRVFUNC E_RIC_STATE RIC_INTL_CalculateNewState(_in_ ResImmConf_t*    p_this,
                                               _in_ E_RIC_INP              fsm_inp,
                                               _out_ E_RIC_ACTION*         p_action);
PRVFUNC XSTATUS RIC_INTL_GetRecommendedTuneOptions(_in_ ResImmConf_t*	p_conf,
										  _out_ RCM_JOB_HANDLE_SET		*p_tuneOptionJobs);

#endif /*__RIC_PRV_H__*/
