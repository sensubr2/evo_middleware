#ifndef __RCC_PRV_H__
#define __RCC_PRV_H__

typedef struct _RM_COMMIT_RESOLUTION_JOB_INFO_SET
{
    RM_COMMIT_RESOLUTION_JOB_INFO   jobs_resolutions[MAX_PARTICIPATING_JOBS_IN_RIC];
    int                             num_of_jobs;
} RM_COMMIT_RESOLUTION_JOB_INFO_SET;


PRVFUNC XSTATUS                     RCC_Update(_in_ CONFLICT* p_conflict, _in_ EXTENDED_CONFLICT_INFO* p_info);
PRVFUNC XSTATUS                     RCC_UpdateInternal(_in_ CONFLICT*                  p_conflict,
												_in_ EXTENDED_CONFLICT_INFO*    p_info,
												_in_ XBOOL                      suppress_msg);
PRVFUNC XSTATUS                     RCC_GetEPGInfo(_in_ ResCheckConf_t* p_this);
PRVFUNC XSTATUS                     RCC_IsResolved(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_resolved);
PRVFUNC XSTATUS                     RCC_Destruct(_in_ CONFLICT* p_conflict);
PRVFUNC XSTATUS                     RCC_CommitExternalResolution(_in_ CONFLICT*              p_conflict,
												_in_ XRCM_SESSION_HANDLE    session_handle,
												_in_ XBOOL                  only_if_resolved,
												_out_ XBOOL*                p_is_resolved);
PRVFUNC XSTATUS 					RCC_QueryInit(_in_ CONFLICT*                  p_conflict,
			                                   _in_ XRCM_QUERY_TYPE            type,
			                                   _in_ XRCM_QUERY_PARAMETERS*     query_parameters,
			                                   _in_ XRCM_SESSION_HANDLE        session_handle,
			                                   _in_ XRCM_QUERY_HANDLE          query_handle);
PRVFUNC XSTATUS 					RCC_QueryTerm(_in_ CONFLICT*          p_conflict,
 			                                   _in_ XRCM_QUERY_HANDLE  query_handle);
PRVFUNC XSTATUS 					RCC_QueryGetNextJobs(_in_ CONFLICT*              p_conflict,
                                              _in_ XRCM_SESSION_HANDLE    session_handle,
                                              _in_ XRCM_QUERY_HANDLE      query_handle,
                                              _in_out_ XRCM_JOB_SET*      p_jobs);
PRVFUNC XSTATUS                     RCC_SetResolution(_in_ RM_COMMIT_RESOLUTION_JOB_INFO_SET* p_resolution_set);
PRVFUNC XSTATUS                     RCC_Construct(_in_ CONFLICT* p_conflict, _in_out_ CONFLICT_CONSTRUCTION_INFO* p_info);
PRVFUNC XSTATUS                     RCC_GetConflictHandle(_in_ ResCheckConf_t*                p_this,
												_in_ CONFLICT_CONSTRUCTION_INFO*    p_info,
												_out_ XBOOL*                        p_is_conflicted);
PRVFUNC XSTATUS                     RCC_CheckLiveConflictHandle(_in_ ResCheckConf_t*                    p_this,
												_in_out_ CONFLICT_CONSTRUCTION_INFO*    p_info,
												_out_ XBOOL*                            p_is_conflicted);
PRVFUNC XSTATUS                     RCC_CreateDummyLiveJob(_in_ LIVE_CONFLICT_INFO* p_info, _out_ XRCM_JOB_HANDLE* p_handle);
PRVFUNC XSTATUS                     RCC_GetMonitoredJobsForFF(_in_ ResCheckConf_t*        p_this,
												_in_ XLOCATOR*              decoder_locator,
												_out_ MONITORED_JOB_SET*    p_protected_job_set);
PRVFUNC XSTATUS                     RCC_CheckRecordingImmConflict(_in_ ResCheckConf_t*                p_this,
												_in_ CONFLICT_CONSTRUCTION_INFO*    p_info,
												_out_ XBOOL*                        p_is_conflicted);
PRVFUNC XSTATUS                     RCC_INTL_IsInfoRelevant(ResCheckConf_t*                 res_imm_conf,
												CONFLICT_CONSTRUCTION_INFO*     p_info,
												XBOOL*                          p_is_info_relevant);
PRVFUNC XSTATUS                     RCC_CanShareWithCurrentRecording(_in_ XRCM_JOB_HANDLE job_handle, _out_ XBOOL* p_can_share);
PRVFUNC XSTATUS                     RCC_InitConflictInfo(_in_ ResCheckConf_t* p_this, _in_ CONFLICT_CONSTRUCTION_INFO* p_info);
PRVFUNC XSTATUS                     RCC_GetInfo(_in_ CONFLICT* p_conflict, _out_ CONFLICT_INFO* p_info);
PRVFUNC XSTATUS                     RCC_GetStringInfo(_in_ CONFLICT* p_conflict, _out_ char* p_string_info);
PRVFUNC XSTATUS                     RCC_GetResolutionBuffer(_in_ CONFLICT* p_conflict, _out_ RESOLUTION* p_resolution);
PRVFUNC XSTATUS                     RCC_ReleaseResolutionBuffer(_in_ CONFLICT* p_conflict, _out_ RESOLUTION* p_resolution);
PRVFUNC XSTATUS                     RCC_ReleaseHandle(_in_ CONFLICT* p_conflict, _in_ XCLIENT_ID client, _out_ XBOOL* p_unregister);
PRVFUNC XSTATUS                     RCC_IsOpen(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_open);
PRVFUNC XSTATUS                     RCC_TestResolution(_in_ CONFLICT*              p_conflict,
												_in_ XRCM_SESSION_HANDLE    session_handle,
												_out_ XBOOL*                p_is_resolved);
PRVFUNC E_RCC_TUNER_CONF_STATE		RCC_CalculateNewState(_in_ ResCheckConf_t*            p_this,
												_in_ E_RCC_TUNER_CONF_INP       fsm_inp,
												_out_ E_RCC_TUNER_CONF_ACTION*  p_action);
PRVFUNC XSTATUS                     RCC_OpenNewContext(_in_ RCM_VIEW_ID view_id, _in_ void* p_view_data);
PRVFUNC XSTATUS 					RCC_GetRecommendedTuneOptions(_in_ ResCheckConf_t*   p_conf,
										 		_out_ RCM_JOB_HANDLE_SET      *p_tuneOptionJobs);

#endif

