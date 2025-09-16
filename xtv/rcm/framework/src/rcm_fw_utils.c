/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements common framework utils Object.


\*****************************************************************************/
/******************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "views_manager.h"
#include "job.h"
#include "job_resources.h"
#include "recording_job.h"
#include "rcm_fw_utils.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("rcm_fw_utils.c", RCM)

//RCM_RESOURCE_IDENTIFIER     g_any_tuner_inst = { F_RCM_RESOURCE_TYPE_TUNER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL };
//RCM_RESOURCE_IDENTIFIER     g_any_decoder_inst = { F_RCM_RESOURCE_TYPE_DECODER, RCM_HOST_ID_ILLEGAL, RCM_RESOURCE_INSTANCE_ID_ILLEGAL };

static RCM_CLIENT_HANDLE    gs_def_rcm_client_hndl = 0xFF;
static XLOCATOR             gs_epg_notify_dest_locator;

extern XCLIENT_ID           rcm_xclient_id;

PUBFUNC XBOOL               FF_IsFastForwardActive(void);
PRVFUNC char* RCM_FW_UTIL_INTL_DebugNotifyEpgType2Str(_in_ XNOTIFY_TYPE   type);

PRVFUNC void RCM_FW_UTIL_INTL_PerformInstruction(_in_ RCM_INSTRUCTION_ITERATOR   instruction_iterator)
{
}

PRVFUNC void RCM_FW_UTIL_INTL_RetryAssignment(_in_ XRCM_JOB_HANDLE    job)
{
}

PUBFUNC RCM_CLIENT_HANDLE RCM_FW_UTIL_GetDefRcmClientHandle(void)
{
    if(gs_def_rcm_client_hndl == 0xFF)
    {
        RCM_CLIENT  def_rcm_client_hndl_info;

        def_rcm_client_hndl_info.perform_instructions = RCM_FW_UTIL_INTL_PerformInstruction;
        def_rcm_client_hndl_info.retry_assignment = RCM_FW_UTIL_INTL_RetryAssignment;

        strcpy(def_rcm_client_hndl_info.name, "def_client");
        RCM_AddClient(&def_rcm_client_hndl_info, &gs_def_rcm_client_hndl);
    }

    return gs_def_rcm_client_hndl;
}

PUBFUNC XSTATUS RCM_FW_UTIL_IsJobLogicallyHoldingItsResource(_in_ XRCM_JOB_HANDLE    job_handle,
                                                             _out_ XBOOL*            p_is_holding)
{

	XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_IsJobLogicallyHoldingItsResource)

    XSTATUS                             stat = XSTATUS_OK;
    XULONG                              resources;
    XUCHAR                              no_of_resources;
    int                                 i = 0;
    XULONG                              res_bitmap = 0x01;
    JOB_ASSOCIATION_WITH_RESOURCE       res_association;
    RCM_JOB*                            p_job;

    *p_is_holding = XFALSE;

    stat = RCM_FW_UTIL_GetRequiredResources(job_handle, &resources, &no_of_resources);
    XERR_OK_AB(stat);

    if(no_of_resources > 0)
    {
        stat = JOBS_GetJobByHandle(job_handle, &p_job);
        XERR_OK_AB(stat);

        res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
        res_association.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
        res_association.num_states = 2;

        do
        {
            res_association.resource_type = F_RCM_RESOURCE_TYPE_NONE;

            switch(res_bitmap & resources)
            {
                case F_RCM_RESOURCE_TYPE_TUNER:
                    {
                        res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
                        res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
                    }
                    break;
					
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)  || defined(XTVSER_FEATURE_LIVE_STREAMING)

                case F_RCM_RESOURCE_TYPE_DECODER:
                    {
                        res_association.resource_type = F_RCM_RESOURCE_TYPE_DECODER;
                        res_association.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;
                    }
                    break;
#endif
                default:
                    break;
            }

            if(res_association.resource_type != F_RCM_RESOURCE_TYPE_NONE)
            {
                stat = JOB_IsAssociatedWithResource(p_job, &res_association, p_is_holding, 0, 0);
                XERR_OK_AB(stat);

                if(*p_is_holding == XFALSE)
                {
                    break;
                }
            }

            res_bitmap = res_bitmap << (i + 1);
            i++;

        } while(i < MAX_RESOURCE_TYPES);
    }

    XDEBUG_EXIT_POINT;

    if(stat != X_OK)
    {
        *p_is_holding = XFALSE;
    }

    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetFEFromLocator(_in_ RCM_JOB*           p_job,
                                             _out_ XFRONTEND_TYPE*   p_frontend_type)
{
	XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetFEFromLocator)
		
    XSTATUS         stat = XSTATUS_OK;
    XLOCATOR        locator;
    XLOCATOR_EVENT  locator_event;
    XBOOL           p_is_null;

    stat = JOB_GetEvent(p_job, &locator_event, &p_is_null);
    XDEBUG_ASSERT(p_is_null != XTRUE);
    XERR_OK_GO(stat);

    XMW_LOCATOR_MakeFromLocatorEvent(&locator_event, &locator);

    stat = XMW_LOCATOR_GetFrontEndType(&locator, (XFRONTEND_TYPE*) p_frontend_type);

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetUI16Property(_in_ RCM_JOB*   p_job,
                                            _in_ XULONG     property,
                                            _out_ XUSHORT*  p_value)

{

	XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetUI16Property)
		
    XSTATUS                 stat = XSTATUS_OK;
    JOB_PROP_INFO           prop_info;
    RCM_JOB_PROPERTY_VALUE  prop_value;

    prop_info.prop = property;
    prop_info.propItemHandle = PROP_USE_ILLEGAL;

    stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
    XERR_OK_AB(stat);

    *p_value = prop_value.value.ushortVal;

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetUI32Property(_in_ RCM_JOB*   p_job,
                                            _in_ XULONG     property,
                                            _out_ XULONG*   p_value)

{

	XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetUI32Property)
		
	XSTATUS                 stat = XSTATUS_OK;
    JOB_PROP_INFO           prop_info;
    RCM_JOB_PROPERTY_VALUE  prop_value;

    prop_info.prop = property;
    prop_info.propItemHandle = PROP_USE_ILLEGAL;

    stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
    XERR_OK_AB(stat);

    *p_value = prop_value.value.ulongVal;

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetBoolProperty(_in_ RCM_JOB*   p_job,
                                            _in_ XULONG     property,
                                            _out_ XBOOL*    p_value)
{

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetBoolProperty)
		
	XSTATUS                 stat = XSTATUS_OK;
    JOB_PROP_INFO           prop_info;
    RCM_JOB_PROPERTY_VALUE  prop_value;

    prop_info.prop = property;
    prop_info.propItemHandle = PROP_USE_ILLEGAL;

    stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
    XERR_OK_AB(stat);

    *p_value = prop_value.value.boolVal;

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetUI8Property(_in_ RCM_JOB*   p_job,
                                           _in_ XULONG     property,
                                           _out_ XUCHAR*   p_value)
{

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetUI8Property)

	XSTATUS                 stat = XSTATUS_OK;
    JOB_PROP_INFO           prop_info;
    RCM_JOB_PROPERTY_VALUE  prop_value;

    prop_info.prop = property;
    prop_info.propItemHandle = PROP_USE_ILLEGAL;

    stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
    XERR_OK_AB(stat);

    *p_value = prop_value.value.ucharVal;

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_SetUI16Property(_in_ RCM_JOB*   p_job,
                                            _in_ XULONG     property,
                                            _in_ XUSHORT    property_value)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_SetUI16Property)

	XSTATUS                 stat = XSTATUS_OK;
    JOB_PROP_INFO           prop_info;
    RCM_JOB_PROPERTY_VALUE  propVal;

    propVal.dataType = E_PROP_DATA_TYPE_USHORT;
    propVal.value.ushortVal = property_value;
    prop_info.prop = property;

    stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &propVal);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_SetUI32Property(_in_ RCM_JOB*   p_job,
                                            _in_ XULONG     property,
                                            _in_ XULONG     property_value)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_SetUI32Property)

	XSTATUS                 stat = XSTATUS_OK;
    JOB_PROP_INFO           prop_info;
    RCM_JOB_PROPERTY_VALUE  propVal;

    propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = property_value;
    prop_info.prop = property;

    stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &propVal);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_SetBoolProperty(_in_ RCM_JOB*   p_job,
                                            _in_ XULONG     property,
                                            _in_ XULONG     value)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_SetBoolProperty)

	XSTATUS                 stat = XSTATUS_OK;
    JOB_PROP_INFO           prop_info;
    RCM_JOB_PROPERTY_VALUE  propVal;

    propVal.dataType = E_PROP_DATA_TYPE_BOOL;
    propVal.value.boolVal = (XBOOL) value;
    prop_info.prop = property;

    stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &propVal);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_SetXdataProperty(_in_ RCM_JOB*   p_job,
                                             _in_ XULONG     property,
                                             _in_ XDATA*     value)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_SetXdataProperty)

	XSTATUS         stat = XSTATUS_OK;
    JOB_PROP_INFO   prop_info;

    prop_info.prop = property;
    prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

    stat = JOB_COMMON_SetXdataPropertyInfo(p_job, &prop_info, value);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetIteratorForView(_in_ RCM_VIEW_ID            view_id,
                                               _in_ XBOOL                  enable_view,
                                               _in_ void*                  enable_data,
                                               _out_ OBC_READ_ITERATOR*    p_itr,
                                               _out_ IteratorToken_t*      p_iterator_token)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetIteratorForView)

	XSTATUS     stat = XSTATUS_OK;
    OBC         obc = XNULL;
    OBC_VIEW    view = 0;

    p_iterator_token->iterator_opened = XFALSE;
    p_iterator_token->view_opened = XFALSE;
    p_iterator_token->view_enabled = XFALSE;

    stat = RCM_CONTEXT_GetCurrentOBC(&obc);
    XERR_OK_AB(stat);

    if(view_id != E_RCM_DEFAULT_VIEW_ID)
    {
        stat = VIEWS_MANAGER_GetViewReference(view_id, &p_iterator_token->p_view_ref);
        XERR_OK_AB(stat);

        p_iterator_token->view_opened = XTRUE;

        view = p_iterator_token->p_view_ref->view;
    }

    if(enable_view && (view_id != E_RCM_DEFAULT_VIEW_ID))
    {
        stat = OBC_View_Enable(view, obc, XNULL, enable_data);
        XERR_OK_AB(stat);

        p_iterator_token->view_enabled = XTRUE;
    }

    stat = OBC_View_GetIterator(obc, view, p_itr);
    XERR_OK_AB(stat);

    p_iterator_token->iterator_opened = XTRUE;

    return stat;

    XDEBUG_EXIT_POINT;

    if(p_iterator_token->view_enabled == XTRUE)
    {
        OBC_View_Disable(view);
    }

    if(p_iterator_token->view_opened == XTRUE)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_iterator_token->p_view_ref);
    }

    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_CloseIterator(IteratorToken_t*    p_iterator_token,
                                          OBC_READ_ITERATOR   p_itr)
{
    if(p_iterator_token->iterator_opened == XTRUE)
    {
        OBC_View_ReleaseIterator(p_itr);
    }

    if(p_iterator_token->view_enabled == XTRUE)
    {
        OBC_View_Disable(p_iterator_token->p_view_ref->view);
    }

    if(p_iterator_token->view_opened == XTRUE)
    {
        VIEWS_MANAGER_ReleaseViewReference(p_iterator_token->p_view_ref);
    }

    return XSTATUS_OK;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetRequiredResources(_in_ XRCM_JOB_HANDLE    job_handle,
                                                 _out_ XULONG*           p_resources,
                                                 _out_ XUCHAR*           p_no_of_resources)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetRequiredResources)
		
	XSTATUS             stat = XSTATUS_OK;
    JR_REQUIREMENT_ID   requirement_id;

    *p_resources = F_RCM_RESOURCE_TYPE_NONE;
    *p_no_of_resources = 0;

    stat = JOB_GetRequirementId(job_handle, &requirement_id);
    XERR_OK_AB(stat);

    switch(requirement_id)
    {
        case E_JR_REQUIREMENT_ID_TUNER:
        case E_JR_REQUIREMENT_ID_TUNER_DISK_OC:
            *p_resources |= F_RCM_RESOURCE_TYPE_TUNER;
            *p_no_of_resources = 1;
            break;
			
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)  || defined(XTVSER_FEATURE_LIVE_STREAMING)

        case E_JR_REQUIREMENT_ID_DECODER:
        case E_JR_REQUIREMENT_ID_DECODER_DISK_RESERVE_OC:
            *p_resources |= F_RCM_RESOURCE_TYPE_DECODER;
            *p_no_of_resources = 1;
            break;
#endif

#ifdef XTVSER_FEATURE_LIVE_STREAMING

        case E_JR_REQUIREMENT_ID_TUNER_DECODER:
            *p_resources |= F_RCM_RESOURCE_TYPE_TUNER;
            *p_resources |= F_RCM_RESOURCE_TYPE_DECODER;
            *p_no_of_resources = 2;
            break;
#endif
        default:
            break;
    }

    XDEBUG_EXIT_POINT;

    return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_FW_UTIL_IsReleasedByUser(_in_ RCM_JOB*           p_job,
                                             _in_ JOB_EVENT_INFO*    p_event,
                                             _in_ RCM_RESOURCE_TYPE  resource,
                                             _in_ RCM_USE_TYPE       use,
                                             _out_ XBOOL*            p_is_released_by_user)
/*!<
  \Description: Returns XTRUE if there is a tuner that is currently assigned to
  job and the event is E_JOB_EVENT_BEGIN_RELEASE_START, XFALSE otherwise.
  \Parameters:
      \- p_job : Job to check
      \- p_event : Event
      \- p_is_released_by_user : See description
  \Returns: XSTATUS_OK or RSTATUS_ERROR
\*---------------------------------------------------------------------------*/
{

    XSTATUS                         stat = XSTATUS_OK;
    JOB_ASSOCIATION_WITH_RESOURCE   res_association;
    XBOOL                           is_assigned = XFALSE;

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_IsReleasedByUser);

    *p_is_released_by_user = XFALSE;

    if(p_event->event == E_JOB_EVENT_BEGIN_RELEASE_START)
    {
        /* data for checking whether tuner is assigned to job */
        res_association.resource_type = resource;
        res_association.use_type = use;
        res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
        res_association.num_states = 1;

        stat = JOB_IsAssociatedWithResource(p_job, &res_association, &is_assigned, 0, 0);
        XERR_OK_AB(stat);

        /* If job is currently holding a tuner and the event is of
		BeginRelease then it is about to be released by the user. */
        *p_is_released_by_user = is_assigned;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
        {
            XRCM_JOB_HANDLE handle;
            stat = JOB_GetHandle(p_job, &handle);
            XERR_OK_AB(stat);

            XDEBUG_HIGH_REPORT_2(0u, "Job 0x%x is_releasing %d", handle, *p_is_released_by_user);
        }
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS RCM_FW_UTIL_GetExternalProperty(_in_ XUSHORT                    event_handle,
                                                _in_ XLONG                      event_property,
                                                _out_ RCM_JOB_PROPERTY_VALUE*   p_event_property_value)
{

    XUSHORT     size = 0;
    XSTATUS     stat = XSTATUS_OK;
    XCATHANDLE  db_handle;

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetExternalProperty)

    stat = RCM_PROJ_GetCatalogHandle(&db_handle);
    XERR_OK_AB(stat);

    stat = XCATALOG_GetPropertyInfo(db_handle, event_property, &size, (XPROP_TYPE*) &(p_event_property_value->dataType));
    XERR_OK_AB(stat);

    switch((XUSHORT) (p_event_property_value->dataType))
    {
        case E_PROP_DATA_TYPE_ULONG:
            XDEBUG_HIGH_REPORT_0(0u, " ulong event_property \n");
            stat = XCATALOG_GetPropNumber(db_handle, event_handle, event_property, &p_event_property_value->value.ulongVal);
            break;

        case E_PROP_DATA_TYPE_LONG:
            XDEBUG_HIGH_REPORT_0(0u, " long event_property \n");
            stat = XCATALOG_GetPropNumber(db_handle, event_handle, event_property, (XULONG*) &p_event_property_value->value.longVal);
            break;

        case E_PROP_DATA_TYPE_USHORT:
            XDEBUG_HIGH_REPORT_0(0u, " ushort event_property \n");
            stat = XCATALOG_GetPropShort(db_handle, event_handle, event_property, &p_event_property_value->value.ushortVal);
            break;

        case E_PROP_DATA_TYPE_SHORT:
            XDEBUG_HIGH_REPORT_0(0u, " short event_property \n");
            stat = XCATALOG_GetPropShort(db_handle, event_handle, event_property, &p_event_property_value->value.shortVal);
            break;

        case E_PROP_DATA_TYPE_UCHAR:
        case E_PROP_DATA_TYPE_CHAR:
            /* if length of data is more than one byte it is XDATA type */
            if(size > 1)
            {
                XDEBUG_HIGH_REPORT_0(0u, " xdata event_property \n");
                stat = XCATALOG_GetPropData(db_handle, event_handle, event_property, &p_event_property_value->value.dataVal);
            }
            else
            {
                if(p_event_property_value->dataType == E_PROP_DATA_TYPE_UCHAR)
                {
                    XDEBUG_HIGH_REPORT_0(0u, " uchar event_property \n");
                    stat = XCATALOG_GetPropU8(db_handle, event_handle, event_property, &p_event_property_value->value.ucharVal);
                }
                else
                {
                    XDEBUG_HIGH_REPORT_0(0u, " char event_property \n");
                    stat = XCATALOG_GetPropI8(db_handle, event_handle, event_property, &p_event_property_value->value.charVal);
                }
            }
            break;

        case E_PROP_DATA_TYPE_BOOL:
            XDEBUG_HIGH_REPORT_0(0u, " bool event_property \n");
            stat = XCATALOG_GetPropBool(db_handle, event_handle, event_property, &p_event_property_value->value.boolVal);
            break;

        default:
            break;
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_FW_UTIL_GetDeniedInfoJobs(_out_ XRCM_JOB_HANDLE   jobs_list[],
                                              _out_ int*              p_num_jobs)
/*!<
   \Description: Returns a list of jobs currently holding tuners. This list
   contains:
   1. Live jobs.
   2. Recordings in 'body'.
   3. DA jobs
   \Parameters:
   \- jobs_list : An array of jobs assumed to be at least
   RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS long.
   \- num_jobs:
   \Returns: X_OK or X_ERROR.
 \*---------------------------------------------------------------------------*/
{

    XSTATUS                         stat = X_OK;
    RCM_RESOURCE_USES_ASSIGNMENT    tuner_trivial;
    OBC                             obc;
    VIEW_REFERENCE*                 p_view_ref = 0;
    OBC_READ_ITERATOR               itr;
    XSTATUS                         enable_stat = X_ERROR;
    XSTATUS                         itr_stat = X_ERROR;
    int                             num_returned;
    XBOOL                           is_dirty;
    XRCM_JOB_HANDLE                 job_handle;
    RCM_JOB*                        p_job;
    RCM_JOB_TYPE                    job_type;
    RCM_JOB_PROPERTY_VALUE          prop_val;
    XBOOL                           add_job;

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_GetDeniedInfoJobs)
    /* view data setting */
    tuner_trivial.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
    tuner_trivial.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
    tuner_trivial.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
    tuner_trivial.num_uses = 1;
    tuner_trivial.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;

    stat = RCM_CONTEXT_GetCurrentOBC(&obc);
    XERR_OK_AB(stat);

    stat = VIEWS_MANAGER_GetViewReference(E_RESOURCE_USE_HOLDERS_VIEW_ID, &p_view_ref);
    XERR_OK_AB(stat);

    enable_stat = OBC_View_Enable(p_view_ref->view, obc, XNULL, &tuner_trivial);
    stat = enable_stat;
    XERR_OK_AB(stat);

    itr_stat = OBC_View_GetIterator(obc, p_view_ref->view, &itr);
    stat = itr_stat;
    XERR_OK_AB(stat);

    do
    {
        stat = OBC_Iterator_GetNext(itr, 1, &job_handle, &num_returned, &is_dirty);
        XERR_OK_AB(stat);

        if(num_returned > 0)
        {
            /* in default a job is not added to the list */
            add_job = XFALSE;

            stat = JOBS_GetJobByHandle(job_handle, &p_job);
            XERR_OK_AB(stat);

            stat = JOB_GetType(p_job, &job_type);
            XERR_OK_AB(stat);

            if(job_type == E_RCM_JOB_TYPE_RECORDING)
            {
                stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_val);
                XERR_OK_AB(stat);

                if(prop_val.value.ucharVal == E_RECORD_STATE_BODY)
                {
                    /* only recordings in body added to list */
                    add_job = XTRUE;
                }
            }
            else if((job_type == E_RCM_JOB_TYPE_LIVE) || (job_type == E_RCM_JOB_TYPE_DATA_ACQUISITION))
            {
                /* any live with tuner is added to list */
                add_job = XTRUE;
            }

            if(add_job)
            {
                if((*p_num_jobs) >= RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS)
                {
                    /* If there are no EITs on a channel with RB we might get many
					   recordings sharing a tuner in body. To avoid crashing the box
					        with an assert or memory violation - log an error and finish loop */
                    XDEBUG_ERROR_1(0u, "Too many jobs %d. Suspicion: Late EIT on too many jobs", *p_num_jobs);
                    break;
                }

                jobs_list[(*p_num_jobs)] = job_handle;
                ++(*p_num_jobs);
            }
        }
    } while(num_returned > 0);

    XDEBUG_EXIT_POINT;

    if(itr_stat == X_OK)
    {
        stat = OBC_View_ReleaseIterator(itr);
        XDEBUG_ASSERT(stat == X_OK);
    }

    if(enable_stat == X_OK)
    {
        stat = OBC_View_Disable(p_view_ref->view);
        XDEBUG_ASSERT(stat == X_OK);
    }

    if(p_view_ref)
    {
        stat = VIEWS_MANAGER_ReleaseViewReference(p_view_ref);
        XDEBUG_ASSERT(stat == X_OK);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_FW_UTIL_IsViewsSame(_in_ RCM_VIEW_ID    view_id_list_1[],
                                        _in_ void*          p_data_list_1[],
                                        _in_ int            size_1,
                                        _in_ RCM_VIEW_ID    view_id_list_2[],
                                        _in_ void*          p_data_list_2[],
                                        _in_ int            size_2,
                                        _out_ XBOOL*        p_is_different)
/*!<
   \Description: Extracts two views and check if both contain the same jobs.
   \Parameters:
   \- view_id_list_1 : Contains ids of the default view and the view to be
                                                compared.
   \- p_data_list_1 : Data for both views in view_id_list_1.
   \- size_1 : The size of the view_id_list_1 list.
   \- view_id_list_2 : Contains ids of the default view and the other view
                                                 to be compared.
   \- p_data_list_2 : Data for both views in view_id_list_2.
   \- size_2 : The size of the view_id_list_2 list.
   \- p_is_different : True if the two given views are different, otherwise
                                                false.
        \Returns: X_OK when no problems occurred, otherwise X_ERROR.
 \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_IsViewsSame)

    XSTATUS stat = X_OK;
    XRCM_JOB_SET                                        job_set_1;
    XRCM_JOB_HANDLE                                     job_arr_1[MAX_AFFECTING_JOBS_IN_VIEW];
    XRCM_JOB_SET                                        job_set_2;
    XRCM_JOB_HANDLE                                     job_arr_2[MAX_AFFECTING_JOBS_IN_VIEW];
    int                                                 i = 0;

    /* Safe init */
    *p_is_different = XFALSE;

    job_set_1.actual_num_jobs = 0;
    job_set_1.max_jobs = MAX_AFFECTING_JOBS_IN_VIEW;
    job_set_1.p_jobs = job_arr_1;

    job_set_2.actual_num_jobs = 0;
    job_set_2.max_jobs = MAX_AFFECTING_JOBS_IN_VIEW;
    job_set_2.p_jobs = job_arr_2;

    stat = RCM_FW_UTIL_INTL_ExtractChainToSet(view_id_list_1, p_data_list_1, size_1, &job_set_1);
    XERR_OK_AB(stat);

    stat = RCM_FW_UTIL_INTL_ExtractChainToSet(view_id_list_2, p_data_list_2, size_2, &job_set_2);
    XERR_OK_AB(stat);

    /* If the sizes of the lists are different then they are not equal*/
    if(job_set_1.actual_num_jobs != job_set_2.actual_num_jobs)
    {
        *p_is_different = XTRUE;
        return X_OK;
    }

    /* lists have same size, and are sorted with same comparator, thus all jobs
	   have to be in the same place in both lists.*/
    for(i = 0; i < job_set_1.actual_num_jobs; ++i)
    {
        if(job_set_1.p_jobs[i] != job_set_2.p_jobs[i])
        {
            XDEBUG_LOW_REPORT_1(0u, "Job number 0x%lx doesn't appear in its original place in the new view ", job_set_1.p_jobs[i]);
            *p_is_different = XTRUE;
            break;
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_FW_UTIL_IsUpdateRelevant(_in_ EXTENDED_CONFLICT_INFO*    p_info,
                                             _out_ XBOOL*                    p_is_relevant)
/*!<
   \Description: Checks if the conflict should be updated or not.
   \Parameters:
   \- p_this : Pointer to the conflict.
   \- p_info : Information about the conflict.
   \- p_is_relevant : True if the conflict should be updated, false otherwise.
        \Returns: X_OK when no problems occurred, otherwise X_ERROR.
 \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_IsUpdateRelevant)

    XSTATUS    stat = X_OK;

    /* True if FF is active. */
    XBOOL                                                       ff_is_active = XFALSE;

    int                                                         update_idx = 0;

    /* Ensure that the p_info is not null. */
    XDEBUG_ASSERT(p_info != XNULL);

    /* Safe init */
    *p_is_relevant = XTRUE;

    /* Check if FF is active. */
    ff_is_active = FF_IsFastForwardActive();

    if(ff_is_active == XTRUE)
    {
        *p_is_relevant = XFALSE;
    }

    if(p_info->coordinator_info.cause == F_RCM_CONFLICT_CAUSE_JOBS_UPDATE)
    {
        for(update_idx = 0; update_idx < p_info->jobs_info.p_update_session->actual_size; ++update_idx)
        {
            if(p_info->jobs_info.p_update_session->update[update_idx].effect != E_JOB_PRIORTY_EFFECT_UNCHANGED)
            {
                break;
            }
        }

        /* If all update effects are E_JOB_PRIORTY_EFFECT_UNCHANGED then
		   there is no need to continue processing this function.*/
        if(update_idx == p_info->jobs_info.p_update_session->actual_size)
        {
            /* if no interesting update ignore update */
            *p_is_relevant = XFALSE;
        }
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_FW_UTIL_NotifyEpg(_in_ XRCM_CONFLICT_HANDLE   conf_handle,
                                      _in_ XNOTIFY_TYPE           notify_type,
                                      _in_ XCLIENT_ID             to_client_id,
                                      _in_ XLOCATOR*              p_dest_locator)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_NotifyEpg)

    XSTATUS   stat = X_OK;
    XCLIENT_NOTIFY_FILTER_DATA                          filter_data;

    /* Ensure that only these are only RCM notifications */
    XDEBUG_ASSERT((notify_type == E_XRCM_NOTIFY_CONFLICT_OPENED) || (notify_type == E_XRCM_NOTIFY_CONFLICT_RESOLVED)
              ||  (notify_type == E_XRCM_NOTIFY_CONFLICT_UPDATED));

    /* Build notification data */
    filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION;
    filter_data.filter_data.destination = p_dest_locator;

    /* Send notification to EPG*/
    stat = XCLIENT_SendNotification(rcm_xclient_id,         /* from_client_id */
                                    to_client_id,           /* to_client_id */
                                    (XUSHORT) notify_type,  /* event */
                                    conf_handle,            /* identifier */
                                    0,                      /* result */
                                    &filter_data            /* notify filter data */
                                    );
    XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Notification %s was sent to EPG", RCM_FW_UTIL_INTL_DebugNotifyEpgType2Str(notify_type));
    XDEBUG_EXIT_POINT;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_FW_UTIL_CompareViews(_in_ RCM_VIEW_ID    view_id_list_1[],
                                         _in_ void*          p_data_list_1[],
                                         _in_ int            size_1,
                                         _in_ RCM_VIEW_ID    view_id_list_2[],
                                         _in_ void*          p_data_list_2[],
                                         _in_ int            size_2,
                                         _out_ XBOOL*        p_is_different)
/*!<
   \Description: Extracts two views and check if both contain the same jobs.
   \Parameters:
   \- view_id_list_1 : Contains ids of the default view and the view to be
                                                compared.
   \- p_data_list_1 : Data for both views in view_id_list_1.
   \- size_1 : The size of the view_id_list_1 list.
   \- view_id_list_2 : Contains ids of the default view and the other view
                                                 to be compared.
   \- p_data_list_2 : Data for both views in view_id_list_2.
   \- size_2 : The size of the view_id_list_2 list.
   \- p_is_different : True if the two given views are different, otherwise
                                                false.
        \Returns: X_OK when no problems occurred, otherwise X_ERROR.
 \*---------------------------------------------------------------------------*/
{

    XSTATUS         stat = X_OK;
    XRCM_JOB_SET    job_set_1;
    XRCM_JOB_HANDLE job_arr_1[MAX_AFFECTING_JOBS_IN_VIEW];
    XRCM_JOB_SET    job_set_2;
    XRCM_JOB_HANDLE job_arr_2[MAX_AFFECTING_JOBS_IN_VIEW];
    int             i = 0;

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_CompareViews)
    /* Safe init */
    * p_is_different = XFALSE;

    job_set_1.actual_num_jobs = 0;
    job_set_1.max_jobs = MAX_AFFECTING_JOBS_IN_VIEW;
    job_set_1.p_jobs = job_arr_1;

    job_set_2.actual_num_jobs = 0;
    job_set_2.max_jobs = MAX_AFFECTING_JOBS_IN_VIEW;
    job_set_2.p_jobs = job_arr_2;

    stat = RCM_FW_UTIL_INTL_ExtractChainToSet(view_id_list_1, p_data_list_1, size_1, &job_set_1);
    XERR_OK_AB(stat);

    stat = RCM_FW_UTIL_INTL_ExtractChainToSet(view_id_list_2, p_data_list_2, size_2, &job_set_2);
    XERR_OK_AB(stat);

    /* If the sizes of the lists are different then they are not equal*/
    if(job_set_1.actual_num_jobs != job_set_2.actual_num_jobs)
    {
        *p_is_different = XTRUE;
        return X_OK;
    }

    /* lists have same size, and are sorted with same comparator, thus all jobs
	   have to be in the same place in both lists.*/
    for(i = 0; i < job_set_1.actual_num_jobs; ++i)
    {
        if(job_set_1.p_jobs[i] != job_set_2.p_jobs[i])
        {
            XDEBUG_LOW_REPORT_1(0u, "Job number 0x%lx doesn't appear in its original place in the new view ", job_set_1.p_jobs[i]);
            *p_is_different = XTRUE;
            break;
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_FW_UTIL_UpdateJobBoolProp(_in_ XRCM_JOB_HANDLE    job_handle,
                                              _in_ int                prop,
                                              _in_ XBOOL              prop_value)
{
    XSTATUS         stat = X_OK;
    JOB_UPDATE_INFO update_info;

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_UpdateJobBoolProp)

    update_info.type = E_JOB_UPDATE_TYPE_SET_PROPERTY;
    update_info.info.prop_info.prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    update_info.info.prop_info.prop_info.prop = prop;
    update_info.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
    update_info.info.prop_info.prop_value.value.boolVal = prop_value;

    stat = JOBS_UpdateJob(job_handle, &update_info, 0);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS RCM_FW_UTIL_INTL_ExtractChainToSet(_in_ RCM_VIEW_ID        views_id_list[],
                                                   _in_ void*              views_data_list[],
                                                   _in_ int                chain_size,
                                                   _in_out_ XRCM_JOB_SET*  p_set)
/*!<
   \Description: Extracts the contents of the last view in the chain into
   given jobs set.
   \Parameters:
   \- view_id : Id of the view to extract from.
   \- view_data : Data that required for filtering the view.
   \- chain_size : Size of the chain.
   \- p_set : Set of handles from iterator
   \Returns: X_OK when no problems occurred, X_ERROR otherwise.
 \*---------------------------------------------------------------------------*/
{

    XSTATUS stat = X_OK;
    int     tail_max_jobs = 0;

    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_INTL_ExtractChainToSet)

    XDEBUG_ASSERT(views_id_list);
    XDEBUG_ASSERT(views_data_list);
    XDEBUG_ASSERT(chain_size > 0);

    /* getting the views contents */
    stat = VIEWS_MANAGER_GetViewsChainContents(chain_size,
                                               views_id_list,
                                               views_data_list,
                                               XFALSE,
                                               p_set->max_jobs,
                                               p_set->p_jobs,
                                               &p_set->actual_num_jobs,
                                               &tail_max_jobs);
    XERR_OK_AB(stat);

    XDEBUG_ASSERT(p_set->actual_num_jobs >= 0);
    XDEBUG_ASSERT(tail_max_jobs <= p_set->max_jobs);

    XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK) ? "succeeded" : "failed"));

    return stat;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE

/*---------------------------------------------------------------------------*/
PRVFUNC char* RCM_FW_UTIL_INTL_DebugNotifyEpgType2Str(_in_ XNOTIFY_TYPE   type)
{
    XDEBUG_DEFINE_FUNC(RCM_FW_UTIL_INTL_DebugNotifyEpgType2Str)

    char*   p_str_type = XNULL;

    switch(type)
    {
        case E_XRCM_NOTIFY_CONFLICT_OPENED:
            p_str_type = "E_XRCM_NOTIFY_CONFLICT_OPENED";
            break;

        case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
            p_str_type = "E_XRCM_NOTIFY_CONFLICT_RESOLVED";
            break;

        case E_XRCM_NOTIFY_CONFLICT_UPDATED:
            p_str_type = "E_XRCM_NOTIFY_CONFLICT_UPDATED";
            break;

        default:
            XDEBUG_ASSERT_ZERO("illegal conflict type");
    }

    return p_str_type;
}
#endif
