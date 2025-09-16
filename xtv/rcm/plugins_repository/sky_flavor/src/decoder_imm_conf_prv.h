#ifndef _DECODER_IMM_CONFLICT_PRV_H_
#define _DECODER_IMM_CONFLICT_PRV_H_


/* Possible inputs fro decoder conflict state machine */
typedef enum _E_DECODER_CONFLICT_INP
{

   E_DECODER_CONFLICT_INP_NULL                     = 0,

   /* No conflict was found. */
   E_DECODER_CONFLICT_INP_NO_CONFLICT,

   /* A conflict situaiton is detected */
   E_DECODER_CONFLICT_INP_CONFLICT_DETECTED,


   /* A conflict situation no longer exists */
   E_DECODER_CONFLICT_INP_CONFLICT_SITUATION_ENDED,

   /* External user release its conflict handle */
   E_DECODER_CONFLICT_INP_RELEASE_HANDLE,

   E_DECODER_CONFLICT_INP_LAST
} E_DECODER_CONFLICT_INP;
typedef enum _R_DECODER_CONFLICT_ACTION
{
   E_DECODER_CONFLICT_ACTION_UNDEF                                                  = 0,
   E_DECODER_CONFLICT_ACTION_SEND_RESOLVED_NOTIFICATION,
   E_DECODER_CONFLICT_ACTION_SEND_RESOLVED_NOTIFICATION_UNBOOST_REPROTECT_MONITORED,
   E_DECODER_CONFLICT_ACTION_UNBOOST_REPROTECT_MONITORED,
   E_DECODER_CONFLICT_ACTION_REPROTECT_MONITORED_JOB,
   E_DECODER_CONFLICT_ACTION_LAST
} E_DECODER_CONFLICT_ACTION;
/* Wrapper to RM_COMMIT_RESOLUTION_JOB_INFO */
typedef struct _RM_COMMIT_RESOLUTION_JOB_INFO_SET
{
   RM_COMMIT_RESOLUTION_JOB_INFO jobs_resolutions[MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT];
   int                           num_of_jobs;
} RM_COMMIT_RESOLUTION_JOB_INFO_SET;



PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_Construct(_in_out_ CONFLICT* p_conflict, _in_ CONFLICT_CONSTRUCTION_INFO* p_info);
PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_Destruct(_in_ CONFLICT* p_conflict);
PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_Update(_in_ CONFLICT* p_conflict, _in_ EXTENDED_CONFLICT_INFO* p_info);
PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_IsResolved(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_resolved);
PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_GetInfo(_in_ CONFLICT* p_conflict, _out_ CONFLICT_INFO* p_info);
PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_GetStringInfo(_in_ CONFLICT* p_conflict, _out_ char* p_string_info);
PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_ReleaseHandle(_in_ CONFLICT* p_conflict, _in_ XCLIENT_ID client, _out_ XBOOL* p_unregister);

PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_TestResolution(_in_ CONFLICT* p_conflict, _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL* p_is_resolved);

PRVFUNC XSTATUS   DECODER_IMM_CONF_INTL_IsOpen(_in_ CONFLICT* p_conflict, _out_ XBOOL* p_is_open);

/*---------------------------------------------------------------------------*/
/*		Callbacks for RCM client
	\============================================================================*/


PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_FindAndResolveImmConf(_in_ DECODER_IMM_CONFLICT*             p_this,
                                                            _in_out_ CONFLICT_CONSTRUCTION_INFO*   p_info);

PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_CheckImmConf(_in_ DECODER_IMM_CONFLICT*                p_this,
                                                   _in_out_ CONFLICT_CONSTRUCTION_INFO*      p_info,
                                                   _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set);

PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_DecoderImmAlgorithm(_in_ DECODER_IMM_CONFLICT*                p_this,
                                                          _in_ XRCM_JOB_SET*                        p_participating_set,
                                                          _in_ XRCM_JOB_SET*                        p_possible_losers_set,
                                                          _in_out_ CONFLICT_CONSTRUCTION_INFO*      p_conf_info,
                                                          _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_SetResolution(_in_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*   p_resolution_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_SortJobs(_in_out_ XRCM_JOB_SET*  p_job_set);
PRVFUNC int DECODER_IMM_CONF_INTL_Comparator(_in_ const void*  p_lhs_elem,_in_ const void*  p_rhs_elem);
PRVFUNC void DECODER_IMM_CONF_INTL_CutJob(_in_out_ XRCM_JOB_SET*  p_jobs_set,_in_ XRCM_JOB_HANDLE    job_to_cut);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RunJob(_in_ DECODER_IMM_CONFLICT*                p_this,
                                             _in_ XRCM_JOB_SET*                        p_possible_losers_set,
                                             _in_ XRCM_JOB_HANDLE                      requesting_job,
                                             _out_ XRCM_JOB_SET*                       p_losers_set,
                                             _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set);

PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_GetPossibleLosersInImmConflict(_out_ XRCM_JOB_SET*  p_job_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_ExtractChainToSet(_in_ RCM_VIEW_ID        views_id_list[],
                                                        _in_ void*              views_data_list[],
                                                        _in_ int                chain_size,
                                                        _in_out_ XRCM_JOB_SET*  p_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RefinePossibleLosers(_in_ XRCM_JOB_HANDLE    job,
                                                           _in_out_ XRCM_JOB_SET*  p_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RevokeResources(_in_ XRCM_JOB_HANDLE job);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_RevokeResourcesAccordingToBitmap(_in_ int             bitmap,
                                                                       _in_ XRCM_JOB_SET*   p_jobs_set,
                                                                       _out_ XRCM_JOB_SET*  p_losers_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_HandleConflictWinner(_in_ DECODER_IMM_CONFLICT*                p_this,
                                                           _in_ XRCM_JOB_HANDLE                      requesting_job,
                                                           _out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_HandleConflictLosers(_in_ DECODER_IMM_CONFLICT*                   p_this,
                                                           _in_ XRCM_JOB_SET*                           p_losers_set,
                                                           _in_out_ RM_COMMIT_RESOLUTION_JOB_INFO_SET*  p_resolution_set);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_ResetSimulationEnv(_in_ XRCM_JOB_SET*   p_jobs_set);
PRVFUNC XSTATUS HandleDeniedAssignment(_out_ RCM_JOB_FAIL_REASON_INFO*  p_info);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_OpenNewContext(_in_ RCM_VIEW_ID  view_id,
                                                     _in_ void*        p_view_data);

PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_IsLogicallyHolding(_in_ XRCM_JOB_HANDLE job_handle,
                                                         _out_ XBOOL*         p_is_logically_holding);
PRVFUNC void DumpSortedSet(XRCM_JOB_SET*  p_set,
                           XUCHAR*        p_setName);
PRVFUNC XSTATUS InitConflict(_in_out_ DECODER_IMM_CONFLICT*      p_this,
                             _in_ CONFLICT_CONSTRUCTION_INFO*    p_info,
                             _out_ XBOOL*                        p_is_relevant);
PRVFUNC XSTATUS DECODER_IMM_CONF_INTL_GetAlgorithmSets(_in_ DECODER_IMM_CONFLICT*    p_this,
                                                       _out_ XRCM_JOB_SET*           p_participating,
                                                       _out_ XRCM_JOB_SET*           p_possible_losers);
PRVFUNC void DECODER_IMM_CONF_INTL_ConvertHndlsToParentHndls(_in_out_ XRCM_JOB_HANDLE*  p_job_handles,
                                                             _in_ int                   num_of_handles);
PRVFUNC XBOOL DECODER_IMM_CONF_INTL_IsOnlyDecoderMissing(_in_ RM_RESOURCE_CONFIGURATION_CONFLICT_INFO_SET*  p_config_set);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
PRVFUNC XSTATUS                  DECODER_IMM_CONF_INTL_GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE jobs_list[], _out_ int* p_num_jobs);
#endif

PRVFUNC XBOOL DECODER_IMM_CONF_INTL_IsInterestingResRelease(_in_ RCM_RESOURCE_USES_ASSIGNMENT_SET*    p_released_set);

#endif /*_DECODER_IMM_CONFLICT_PRV_H_*/
