/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  \IMPLEMENTATION DETAILS:

  \Author: Prabhu S

\*****************************************************************************/
#ifndef __STREAMING_JOB_PRV_H__
#define __STREAMING_JOB_PRV_H__

PRVFUNC XSTATUS    STREAMING_JOB_INTL_Construct(_in_ RCM_JOB* p_job, _in_ RCM_JOB_PARAMS_HANDLE param_bag);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_Copy(_in_ RCM_JOB* p_job, _in_ RCM_JOB* p_other);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_GetInfo(_in_ RCM_JOB* p_job, _out_ RCM_JOB_INFO* p_job_info);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_GetProperty(_in_ RCM_JOB* p_job, _in_ JOB_PROP_INFO* p_prop_info, _out_ RCM_JOB_PROPERTY_VALUE* p_prop_value);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_Update(_in_ RCM_JOB* p_job, _in_ JOB_UPDATE_INFO* p_update_info, _out_ JOB_PRIORITY_CHANGE* p_priority_change);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_GetDestination(_in_ RCM_JOB* p_job, _out_ XLOCATOR* p_dest);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_GetEvent(_in_ RCM_JOB* p_job, _out_ XLOCATOR_EVENT* p_event, _out_ XBOOL* p_is_null);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_GetPOI(_in_ RCM_JOB* p_job, _in_ POI_SET_TYPE type, _out_ POI_SET* p_poi_set);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_GetRequirementId(_in_ RCM_JOB* p_job, _out_ JR_REQUIREMENT_ID* p_requirement_id);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_GetFrontendType(_in_ RCM_JOB* p_job, _out_ XFRONTEND_TYPE* p_frontend_type);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_UpdateStrategy(_in_ RCM_JOB* p_job, _in_ XULONG strategy);

PRVFUNC XSTATUS    STREAMING_JOB_INTL_CacheProperties(_in_out_ STREAMING_JOB* p_streaming_job, _in_ RCM_JOB_PARAMS_HANDLE param_bag);
PRVFUNC XSTATUS    STREAMING_JOB_INTL_HandleEvent(_in_out_ RCM_JOB* p_job, _in_ JOB_EVENT_INFO* p_event);

#endif /*__STREAMING_JOB_PRV_H__*/
