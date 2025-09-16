#ifndef __JOB_COMMON_VT_FUNCS_H__
#define __JOB_COMMON_VT_FUNCS_H__

PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_GetStorage(_in_ RCM_JOB* p_job, _out_ void* p_dest);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_SetToRefPoint(_in_ RCM_JOB* p_job, _in_ CONTEXT_REF_POINT ref_point);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_StopCheckingConfig(_in_ RCM_JOB* p_job, _in_ RM_CONFIG_STAT* p_config_status, _out_ XBOOL* p_stop_check);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_GetPOI(_in_ RCM_JOB* p_job, _in_ POI_SET_TYPE type, _out_ POI_SET* p_poi_set);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_GetDiskContentMoveState(_in_ RCM_JOB* p_job, _out_ void* p_dest);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_SetPriority(_in_ RCM_JOB* p_job, _in_ E_JOB_PRIORITY priority);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_FilterSortAssignOptions(_in_ RCM_JOB*                           p_job,
                                                                _in_ JOB_CONFIGURATION_REQUIREMENT*     p_config,
                                                                _in_ int                                num_of_assignments,
                                                                _in_out_ RM_CONFIGURATION_ASSIGNMENT*   p_assign_options,
                                                                _out_ int*                              p_options_num);

PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_Print(_in_ RCM_JOB* p_job);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_GetFrontendType(_in_ RCM_JOB* p_job, _out_ XFRONTEND_TYPE* p_frontend_type);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_GetEvent(_in_ RCM_JOB* p_job, _out_ XLOCATOR_EVENT* p_event, _out_ XBOOL* p_is_null);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_GetDestination(_in_ RCM_JOB* p_job, _out_ XLOCATOR* p_dest);
PUBFUNC XSTATUS    JOB_COMMON_VT_FUNCS_Copy(_in_ RCM_JOB* p_job, _in_ RCM_JOB* p_other);

#endif /*__JOB_COMMON_VT_FUNCS_H__*/
