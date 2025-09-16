#ifndef __RCM_FW_UTILS_H__
#define __RCM_FW_UTILS_H__

#include "rcm.h"

/*$off*/
//extern RCM_RESOURCE_IDENTIFIER  g_any_tuner_inst;
//extern RCM_RESOURCE_IDENTIFIER  g_any_decoder_inst;
/*$on*/
typedef struct _IteratorToken_t
{
    OBC                 obc;
    VIEW_REFERENCE*     p_view_ref;
    XBOOL               view_enabled;
    XBOOL               iterator_opened;
    XBOOL               view_opened;
} IteratorToken_t;

PUBFUNC RCM_CLIENT_HANDLE   RCM_FW_UTIL_GetDefRcmClientHandle(void);

PUBFUNC XSTATUS             RCM_FW_UTIL_IsTunerHolding(_in_ RCM_JOB* p_job, _out_ XBOOL* p_is_holding);

PUBFUNC XSTATUS             RCM_FW_UTIL_GetUI16Property(_in_ RCM_JOB* p_job, _in_ XULONG property, _out_ XUSHORT* p_value);
PUBFUNC XSTATUS             RCM_FW_UTIL_GetUI32Property(_in_ RCM_JOB* p_job, _in_ XULONG property, _out_ XULONG* p_value);
PUBFUNC XSTATUS             RCM_FW_UTIL_GetBoolProperty(_in_ RCM_JOB* p_job, _in_ XULONG property, _out_ XBOOL* p_value);
PUBFUNC XSTATUS             RCM_FW_UTIL_GetUI8Property(_in_ RCM_JOB* p_job, _in_ XULONG property, _out_ XUCHAR* p_value);
PUBFUNC XSTATUS 	      RCM_FW_UTIL_SetUI16Property(_in_ RCM_JOB* p_job, _in_ XULONG property, _in_ XUSHORT value);
PUBFUNC XSTATUS             RCM_FW_UTIL_SetUI32Property(_in_ RCM_JOB* p_job, _in_ XULONG property, _in_ XULONG value);
PUBFUNC XSTATUS             RCM_FW_UTIL_SetXdataProperty(_in_ RCM_JOB* p_job, _in_ XULONG property, _in_ XDATA* value);
PUBFUNC XSTATUS             RCM_FW_UTIL_SetBoolProperty(_in_ RCM_JOB* p_job, _in_ XULONG property, _in_ XULONG value);

PUBFUNC XSTATUS             RCM_FW_UTIL_IsReleasedByUser(_in_ RCM_JOB*           p_job,
                                                         _in_ JOB_EVENT_INFO*    p_event,
                                                         _in_ RCM_RESOURCE_TYPE  resource,
                                                         _in_ RCM_USE_TYPE       use,
                                                         _out_ XBOOL*            p_is_released_by_user);

PUBFUNC XSTATUS             RCM_FW_UTIL_GetFEFromLocator(_in_ RCM_JOB* p_job, _out_ XFRONTEND_TYPE* p_frontend_type);
PUBFUNC XSTATUS             RCM_FW_UTIL_GetExternalProperty(_in_ XUSHORT                    event_handle,
                                                            _in_ XLONG                      event_property,
                                                            _out_ RCM_JOB_PROPERTY_VALUE*   p_event_property_value);

PUBFUNC XSTATUS             RCM_FW_UTIL_GetRequiredResources(_in_ XRCM_JOB_HANDLE job_handle, XULONG* p_resources, _out_ XUCHAR* p_no_of_resources);

PUBFUNC XSTATUS             RCM_FW_UTIL_CloseIterator(IteratorToken_t* p_iterator_token, OBC_READ_ITERATOR p_itr);

PUBFUNC XSTATUS             RCM_FW_UTIL_GetIteratorForView(_in_ RCM_VIEW_ID            view_id,
                                                           _in_ XBOOL                  enable_view,
                                                           _in_ void*                  enable_data,
                                                           _out_ OBC_READ_ITERATOR*    p_itr,
                                                           _out_ IteratorToken_t*      p_iterator_token);

PUBFUNC XSTATUS             RCM_FW_UTIL_GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE jobs_list[], _out_ int* p_num_jobs);

PUBFUNC XSTATUS             RCM_FW_UTIL_IsViewsSame(_in_ RCM_VIEW_ID    view_id_list_1[],
                                                    _in_ void*          p_data_list_1[],
                                                    _in_ int            size_1,
                                                    _in_ RCM_VIEW_ID    view_id_list_2[],
                                                    _in_ void*          p_data_list_2[],
                                                    _in_ int            size_2,
                                                    _out_ XBOOL*        p_is_different);

PUBFUNC XSTATUS             RCM_FW_UTIL_IsUpdateRelevant(_in_ EXTENDED_CONFLICT_INFO* p_info, _out_ XBOOL* p_is_relevant);

PUBFUNC XSTATUS             RCM_FW_UTIL_NotifyEpg(_in_ XRCM_CONFLICT_HANDLE   conf_handle,
                                                  _in_ XNOTIFY_TYPE           notify_type,
                                                  _in_ XCLIENT_ID             to_client_id,
                                                  _in_ XLOCATOR*              p_dest_locator);

PUBFUNC XSTATUS             RCM_FW_UTIL_UpdateJobBoolProp(_in_ XRCM_JOB_HANDLE job_handle, _in_ int prop, _in_ XBOOL prop_value);

PUBFUNC XSTATUS             RCM_FW_UTIL_GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE jobs_list[], _out_ int* p_num_jobs);

PRVFUNC XSTATUS             RCM_FW_UTIL_INTL_ExtractChainToSet(_in_ RCM_VIEW_ID        views_id_list[],
                                                               _in_ void*              views_data_list[],
                                                               _in_ int                chain_size,
                                                               _in_out_ XRCM_JOB_SET*  p_set);

PUBFUNC XSTATUS             RCM_FW_UTIL_IsJobLogicallyHoldingItsResource(_in_ XRCM_JOB_HANDLE job_handle, _out_ XBOOL* p_is_holding);

#endif /**/
