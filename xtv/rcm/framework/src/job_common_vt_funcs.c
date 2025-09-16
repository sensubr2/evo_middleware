#include <string.h> /* for memcpy */

#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rcm.h"
#include "jobs_api.h"
#include "job.h"
#include "job_private.h"
#include "rcm_proj_defs.h"
#include "resource_uses.h"
#include "job_factory.h"
#include "assigner.h"
#include "rcm_proj_funcs.h"

#include "job_common_vt_funcs.h"

XDEBUG_DEFINE_FILE ("job_common_vt_funcs.c", RCM)

extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;


PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_GetStorage(_in_ RCM_JOB*   p_job,
                                                _out_ void*     p_dest)
{
    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;

    *(XQUOTA_ID*) p_dest = XQUOTA_ID_ILLEGAL;
    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_SetToRefPoint(_in_ RCM_JOB*           p_job,
                                                   _in_ CONTEXT_REF_POINT  ref_point)
{
    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_StopCheckingConfig(_in_ RCM_JOB*           p_job,
                                                        _in_ RM_CONFIG_STAT*    p_config_status,
                                                        _out_ XBOOL*            p_stop_check)
{
    /* Next 2 lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;
    p_rcm_un_used_var = (char*) p_config_status;

    *p_stop_check = XTRUE;
    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_GetPOI(_in_ RCM_JOB*       p_job,
                                            _in_ POI_SET_TYPE   type,
                                            _out_ POI_SET*      p_poi_set)
{
    /* Next 2 lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;
    rcm_un_used_var = (XULONG) type;

    p_poi_set->actual_pois_num = 0;
    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_GetDiskContentMoveState(_in_ RCM_JOB*   p_job,
                                                             _out_ void*     p_dest)
{
    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;

    *(XULONG*) p_dest = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_SetPriority(_in_ RCM_JOB*       p_job,
                                                 _in_ E_JOB_PRIORITY priority)
{
    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_FilterSortAssignOptions(_in_ RCM_JOB*                           p_job,
                                                             _in_ JOB_CONFIGURATION_REQUIREMENT*     p_config,
                                                             _in_ int                                num_of_assignments,
                                                             _in_out_ RM_CONFIGURATION_ASSIGNMENT*   p_assign_options,
                                                             _out_ int*                              p_options_num)
{
    /* Next lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;
    p_rcm_un_used_var = (char*) p_config;
    p_rcm_un_used_var = (char*) p_assign_options;

    *p_options_num = num_of_assignments;

    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_Print(_in_ RCM_JOB*   p_job)
{
    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;

    return XSTATUS_OK;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_GetFrontendType(_in_ RCM_JOB*                       p_job,
                                                     _out_ XFRONTEND_TYPE*   p_frontend_type)
{
    /* Next 2 lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;
    p_rcm_un_used_var = (char*) p_frontend_type;

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_GetEvent(_in_ RCM_JOB*           p_job,
                                              _out_ XLOCATOR_EVENT*   p_event,
                                              _out_ XBOOL*            p_is_null)
{
    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;
    p_rcm_un_used_var = (char*) p_event;
    p_rcm_un_used_var = (char*) p_is_null;

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_GetDestination(_in_ RCM_JOB*       p_job,
                                                    _out_ XLOCATOR*     p_dest)
{
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_ASSERT(p_job);
    XDEBUG_ASSERT(p_dest);

    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;
    p_rcm_un_used_var = (char*) p_dest;

    return stat;
}

PUBFUNC XSTATUS JOB_COMMON_VT_FUNCS_Copy(_in_ RCM_JOB*   p_job,
                                          _in_ RCM_JOB*   p_other)
{
    XDEBUG_DEFINE_FUNC(CONT_STR_INTL_Copy)

    XSTATUS  stat = XSTATUS_OK;

    /* XDEBUG_DEFINE_FUNC(REC_COPY) */
    /* Next lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_job;
    p_rcm_un_used_var = (char*) p_other;

    return XSTATUS_OK;

    return stat;
}
