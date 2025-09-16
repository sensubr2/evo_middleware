#ifndef __DECODER_RES_INST_PRV_H__
#define __DECODER_RES_INST_PRV_H__

PRVFUNC XBOOL     DECODER_INSTANCE_INTL_CanAssign(_in_ RESOURCE_INSTANCE*             _this,
                                                  _in_ XRCM_JOB_HANDLE                job_handle,
                                                  _in_ RCM_RESOURCE_USES_ASSIGNMENT*  p_resource_request,
                                                  _out_ RM_RESOURCE_ASSIGNMENT*       p_resource_assignment);

PRVFUNC XSTATUS   DECODER_INSTANCE_INTL_GetResourceInfo(_in_ RESOURCE_INSTANCE* _this, _in_out_ RM_RESOURCE_QUERY* p_resource_query);

PRVFUNC XSTATUS   DECODER_INSTANCE_INTL_CanShare(_in_ XRCM_JOB_HANDLE requesting_job,
                                                 _in_ XRCM_JOB_HANDLE holding_job,
                                                 _out_ XBOOL*         p_can_share,
                                                 _out_ XBOOL*         p_is_same_service,
                                                 _out_ XBOOL*         p_is_xsi_share);
PRVFUNC XSTATUS DECODER_INSTANCE_INTL_LogicallyHoldingJobsAllowNewJobToRun(_in_ RESOURCE_INSTANCE*    _this,
                                                                           _in_ XRCM_JOB_HANDLE       requesting_job,
                                                                           _out_ XBOOL*               allow_running,
                                                                           _out_ XBOOL*               p_is_holder);

PRVFUNC XSTATUS DECODER_INSTANCE_INTL_ReleasingJobsAllowNewJobToRun(_in_ RESOURCE_INSTANCE*    _this,
                                                                    _in_ XRCM_JOB_HANDLE       requesting_job,
                                                                    _out_ XBOOL*               allow_running);

PRVFUNC XSTATUS DECODER_INSTANCE_INTL_GetDecoderGroupRequirement(RCM_JOB_TYPE job_type,RCM_DECDOER_GROUP_INFO* pDecoder_group);


#endif /*__DECODER_RES_INST_PRV_H__*/
