/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements Streaming Job Object.


\*****************************************************************************/
/******************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "rcm_common.h"
#include "job.h"
#include "job_factory.h"
#include "streaming_job.h"
#include "rcm_proj_funcs.h"
#include "resource_uses.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "rcm_common.h"
#include "streaming_job_prv.h"
#include "rcm_fw_utils.h"
#include "rcm_if.h"
#include "job_common_vt_funcs.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("streaming_job.c", RCM)
/*****************************************************************************\
\Constants
\*****************************************************************************/
/*****************************************************************************\
\Variables
\*****************************************************************************/
/* Next 2 lines is only for warning removal 'unused variable'*/
extern char*    p_rcm_un_used_var;
extern XULONG  rcm_un_used_var;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*===========================================================================*\
\Description: Set Recording implemented functions in job virtual table.
\*===========================================================================*/
PUBFUNC XSTATUS STREAMING_JOB_InitVirtualTable(_out_ JOB_INTERFACE*    virtualTable)
{
    XDEBUG_DEFINE_FUNC(STREAMING_JOB_InitVirtualTable)

    XDEBUG_ASSERT(virtualTable);
    memset(virtualTable, 0, sizeof(*virtualTable));

    virtualTable->construct = STREAMING_JOB_INTL_Construct;
    virtualTable->copy = STREAMING_JOB_INTL_Copy;
    virtualTable->setToRefPoint = JOB_COMMON_VT_FUNCS_SetToRefPoint;
    virtualTable->getInfo = STREAMING_JOB_INTL_GetInfo;
    virtualTable->getProperty = STREAMING_JOB_INTL_GetProperty;
    virtualTable->update = STREAMING_JOB_INTL_Update;
    virtualTable->getAssociatedDest = STREAMING_JOB_INTL_GetDestination;
    virtualTable->getAssociatedStorage = JOB_COMMON_VT_FUNCS_GetStorage;
    virtualTable->getEvent = STREAMING_JOB_INTL_GetEvent;
    virtualTable->filterSortConfigAssignments = JOB_COMMON_VT_FUNCS_FilterSortAssignOptions;
    virtualTable->stopCheckingConfiguration = JOB_COMMON_VT_FUNCS_StopCheckingConfig;
    virtualTable->getPOI = JOB_COMMON_VT_FUNCS_GetPOI;
    virtualTable->getRequirementID = STREAMING_JOB_INTL_GetRequirementId;
    virtualTable->printJob = JOB_COMMON_VT_FUNCS_Print;
    virtualTable->getFrontEndType = STREAMING_JOB_INTL_GetFrontendType;
    virtualTable->getDiskContentMoveState = JOB_COMMON_VT_FUNCS_GetDiskContentMoveState;
    virtualTable->setPriority = JOB_COMMON_VT_FUNCS_SetPriority;
    virtualTable->updateStrategy = STREAMING_JOB_INTL_UpdateStrategy;

    return XSTATUS_OK;
}

/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS STREAMING_JOB_INTL_Construct(_in_ RCM_JOB*               p_job,
                                              _in_ RCM_JOB_PARAMS_HANDLE  param_bag)
{
    XSTATUS         stat = XSTATUS_OK;
    STREAMING_JOB*  p_streaming_job;
    XDATA           dataValue;
	RCM_STREAMING_TYPE streaming_type = E_RCM_STREAMING_TYPE_UNDEF;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_Construct);

    XDEBUG_ASSERT(p_job);

    p_streaming_job = STREAMING_JOB_DOWNCAST(p_job);

    memset(p_streaming_job->cacheMemory, 0, sizeof(p_streaming_job->cacheMemory));

    /* any case fields setting */
    p_streaming_job->baseJob.props_cache.p_memory = p_streaming_job->cacheMemory;

    dataValue.data = (XUCHAR*) &p_streaming_job->src_locator;
    dataValue.length = sizeof(p_streaming_job->src_locator);

    stat = RCM_FW_UTIL_SetXdataProperty(p_job, E_STREAMING_JOB_PROP_SOURCE, &dataValue);
	
    XERR_OK_AB(stat);

	dataValue.data = (XUCHAR*) &p_streaming_job->destination_locator;
	dataValue.length = sizeof(p_streaming_job->destination_locator);
	
	stat = RCM_FW_UTIL_SetXdataProperty(p_job, E_STREAMING_JOB_PROP_DESTINATION, &dataValue);
	XERR_OK_AB(stat);
	
    if((param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) && (param_bag != RCM_JOB_PARAMS_CLONE_HANDLE))
    {
	    stat = STREAMING_JOB_INTL_CacheProperties(p_streaming_job, param_bag);
	    XERR_OK_AB(stat);	
		
	    stat = RCM_FW_UTIL_SetBoolProperty(p_job, E_STREAMING_JOB_PROP_JR_TERMINATED, XFALSE);
		XERR_OK_AB(stat);
    }

    XDEBUG_EXIT_POINT;

    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_Copy(_in_ RCM_JOB*   p_job,
                                         _in_ RCM_JOB*   p_other)
{

    XSTATUS         stat = XSTATUS_OK;
    STREAMING_JOB*  p_streaming_job = STREAMING_JOB_DOWNCAST(p_job);
    STREAMING_JOB*  p_streaming_job_other = STREAMING_JOB_DOWNCAST(p_other);
	RCM_STREAMING_TYPE streaming_type = E_RCM_STREAMING_TYPE_UNDEF;
    XULONG prop_value = 0;
    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_Copy);

    if(p_streaming_job_other->is_src_locator_null == XFALSE)
    {
        stat = XMW_LOCATOR_EVENT_Copy(&p_streaming_job->src_locator, &p_streaming_job_other->src_locator);
        XERR_OK_AB(stat);
        p_streaming_job->is_src_locator_null = XFALSE;
    }
    else
    {
        p_streaming_job->is_src_locator_null = XTRUE;
    }

    stat = RCM_FW_UTIL_GetUI32Property(p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &prop_value);
    XERR_OK_AB(stat);
    streaming_type = (RCM_STREAMING_TYPE)prop_value;
    XDEBUG_ASSERT(streaming_type != E_RCM_STREAMING_TYPE_UNDEF);
	switch(streaming_type)
	{
        case E_RCM_STREAMING_TYPE_RAW_CONTENT:
		case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
			
			stat = RCM_DEST_LOCATOR_Copy((RCM_DEST_LOCATOR*) &(p_streaming_job->destination_locator.context),
											(const RCM_DEST_LOCATOR*) &(p_streaming_job_other->destination_locator.context));
			XERR_OK_AB(stat);
			break;
			
		default:
			break;
			
	}
	
    XDEBUG_EXIT_POINT;

    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_GetInfo(_in_ RCM_JOB*           p_job,
                                            _out_ RCM_JOB_INFO*     p_job_info)
{
    XSTATUS         stat = XSTATUS_OK;
	XULONG			temp_ulong = 0;
    STREAMING_JOB*  p_streaming_job = STREAMING_JOB_DOWNCAST(p_job);
	RCM_STREAMING_TYPE streaming_type = E_RCM_STREAMING_TYPE_UNDEF;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_GetInfo);

    if(!p_streaming_job->is_src_locator_null)
    {
        //stat = XMW_LOCATOR_EVENT_Copy(&p_job_info->specific_info.live_info.event, &p_streaming_job->src_locator);
        XERR_OK_GO(stat);
    }

    stat = RCM_FW_UTIL_GetUI32Property(p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &temp_ulong);
	streaming_type = (RCM_STREAMING_TYPE)temp_ulong;

    XERR_OK_AB(stat);
	XDEBUG_ASSERT(streaming_type != E_RCM_STREAMING_TYPE_UNDEF);
	p_job_info->specific_info.str_info.streaming_type = streaming_type;
	
    /* common job info */
    stat = JOB_COMMON_GetInfo(p_job, p_job_info);
    XERR_OK_GO(stat);

    XDEBUG_EXIT_POINT;

    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_GetProperty(_in_ RCM_JOB*                   p_job,
                                                _in_ JOB_PROP_INFO*             p_prop_info,
                                                _out_ RCM_JOB_PROPERTY_VALUE*   p_prop_value)
{
    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_GetProperty)

    if(p_prop_info->propType != E_JOB_PROP_TYPE_INTERNAL)
    {
        XDEBUG_ASSERT_ZERO("not supported");
        return XSTATUS_ERROR;
    }

    return JOB_COMMON_GetCachedProperty(p_job, p_prop_info, p_prop_value);
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_Update(_in_ RCM_JOB*               p_job,
                                           _in_ JOB_UPDATE_INFO*       p_update,
                                           _out_ JOB_PRIORITY_CHANGE*  p_priority_change)
{
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_Update);

    switch(p_update->type)
    {

        case E_JOB_UPDATE_TYPE_EVENT:
            stat = STREAMING_JOB_INTL_HandleEvent(p_job, &p_update->info.event_info);
            XERR_OK_AB(stat);
            break;

        case E_JOB_UPDATE_TYPE_SET_PROPERTY:
            XDEBUG_ASSERT(p_update->info.prop_info.prop_info.propType == E_JOB_PROP_TYPE_INTERNAL);

            stat = JOB_COMMON_SetCachedProperty(p_job,
                                                &p_update->info.prop_info.prop_info,
                                                &p_update->info.prop_info.prop_value);
            XERR_OK_AB(stat);

            break;

        case E_JOB_UPDATE_TYPE_JOB_UPDATE:
        default:
            XDEBUG_ASSERT_ZERO("unexpected");
            return XSTATUS_ERROR;
    }

    if(p_priority_change)
    {
        *p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
    }

    XDEBUG_EXIT_POINT;

    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_GetDestination(_in_ RCM_JOB*       p_job,
                                                   _out_ XLOCATOR*     p_dest)
{
    XSTATUS         stat = XSTATUS_OK;
    STREAMING_JOB*  p_streaming_job = STREAMING_JOB_DOWNCAST(p_job);

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_GetDestination);

    stat = RCM_DEST_LOCATOR_MakeFromDestLocator((const RCM_DEST_LOCATOR*) &(p_streaming_job->destination_locator.context),
                                                   p_dest);
    XERR_OK_GO(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_GetEvent(_in_ RCM_JOB*           p_job,
                                             _out_ XLOCATOR_EVENT*   p_event,
                                             _out_ XBOOL*            p_is_null)
{
    XSTATUS         stat = XSTATUS_OK;
    STREAMING_JOB*  p_streaming_job = STREAMING_JOB_DOWNCAST(p_job);

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_GetEvent);

    if(!p_streaming_job->is_src_locator_null)
    {
        stat = XMW_LOCATOR_EVENT_Copy(p_event, &p_streaming_job->src_locator);
        XERR_OK_GO(stat);
    }

    *p_is_null = p_streaming_job->is_src_locator_null;

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_GetRequirementId(_in_ RCM_JOB*               p_job,
                                                     _out_ JR_REQUIREMENT_ID*    p_requirement_id)
{
    XSTATUS stat = XSTATUS_OK;
	XULONG	temp_ulong = 0;
    XBOOL   is_terminated;
	RCM_STREAMING_TYPE streaming_type = E_RCM_STREAMING_TYPE_UNDEF;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_GetRequirementId)
    /* return value init */
    *p_requirement_id = E_JR_REQUIREMENT_ID_UNDEF;

    stat = RCM_FW_UTIL_GetUI32Property(p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &temp_ulong);
	streaming_type = (RCM_STREAMING_TYPE)temp_ulong;
	
    XERR_OK_AB(stat);
	XDEBUG_ASSERT(streaming_type != E_RCM_STREAMING_TYPE_UNDEF);

	switch(streaming_type)
	{
		case E_RCM_STREAMING_TYPE_RAW_LIVE:
			*p_requirement_id = E_JR_REQUIREMENT_ID_TUNER;
			break;
			
		case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
			*p_requirement_id = E_JR_REQUIREMENT_ID_TUNER_DECODER;
			break;
			
		case E_RCM_STREAMING_TYPE_RAW_CONTENT:
			*p_requirement_id = E_JR_REQUIREMENT_ID_DECODER;
			break;

		default:
			XDEBUG_ASSERT_ZERO("Unknown streaming type");
			break;
			
	}

    stat = RCM_FW_UTIL_GetBoolProperty(p_job, E_STREAMING_JOB_PROP_JR_TERMINATED, &is_terminated);
    XERR_OK_AB(stat);

    if(is_terminated)
    {
        *p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
    }

    XDEBUG_EXIT_POINT;

    if(stat != XSTATUS_OK)
    {
        *p_requirement_id = E_JR_REQUIREMENT_ID_UNDEF;
    }

    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_GetFrontendType(_in_ RCM_JOB*                       p_job,
                                                    _out_ XFRONTEND_TYPE*   p_frontend_type)
{
    XSTATUS stat = XSTATUS_OK;
	XULONG	temp_ulong = 0;
    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_GetFrontendType);

    stat = RCM_FW_UTIL_GetUI32Property(p_job, E_STREAMING_JOB_PROP_FRONTEND_TYPE, &temp_ulong);
	*p_frontend_type = (XFRONTEND_TYPE)temp_ulong;
    XERR_OK_GO(stat);

    /*in some case NIT information will not be available ,  by default E_RCM_RESOURCE_FRONTEND_TYPE_INVALID
       will be set, so we will have to query the front end type from core and set it,
       below is the change for that*/
    if(*p_frontend_type == XINVALID_FRONTEND)
    {
        stat = RCM_FW_UTIL_GetFEFromLocator(p_job, p_frontend_type);
        XERR_OK_AB(stat);

        if(*p_frontend_type != XINVALID_FRONTEND)
        {
            stat = RCM_FW_UTIL_SetUI32Property(p_job, E_STREAMING_JOB_PROP_FRONTEND_TYPE, *p_frontend_type);
            XERR_OK_AB(stat);
        }
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS STREAMING_JOB_INTL_UpdateStrategy(_in_ RCM_JOB*   p_job,
                                                   _in_ XULONG    strategy)
{
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_UpdateStrategy);

    return stat;
}

/*--------------------------------UTILITY FUNCTIONS-------------------------*/
PRVFUNC XSTATUS STREAMING_JOB_INTL_CacheProperties(_in_out_ STREAMING_JOB*     p_streaming_job,
                                                    _in_ RCM_JOB_PARAMS_HANDLE  param_bag)
{
    XSTATUS                     stat = XSTATUS_OK;
    RCM_JOB*                    p_job;
    XLOCATOR*                   p_locator;
    XUCHAR                      locator_type;
    XFRONTEND_TYPE  frontend_type;
    static unsigned long        streaming_creation_time_index = 0;
	RCM_STREAMING_TYPE streaming_type = E_RCM_STREAMING_TYPE_UNDEF;
    XDATA                   dataValue;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_CacheProperties);

    p_job = JOB_UPCAST(p_streaming_job);

    dataValue.data = (XUCHAR*) &streaming_type;
    dataValue.length = sizeof(RCM_STREAMING_TYPE);

    stat = RCM_GetJobCreationParam(param_bag, E_RCM_JOB_CREATION_PARAM_STREAMING_TYPE, &dataValue);
    XERR_OK_AB(stat);
    XDEBUG_ASSERT(streaming_type != E_RCM_STREAMING_TYPE_UNDEF);

    stat = RCM_FW_UTIL_SetUI32Property(p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, streaming_type);
	XERR_OK_AB(stat);

	switch(streaming_type)
	{
        case E_RCM_STREAMING_TYPE_RAW_CONTENT:
		case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
			
			stat = RCM_GetJobDestLocator(param_bag, &p_locator);
			XERR_OK_AB(stat);
			
            stat = RCM_DEST_LOCATOR_MakeFromXLoc(p_locator,
                                                 (RCM_DEST_LOCATOR*) &(p_streaming_job->destination_locator.context));
			XERR_OK_AB(stat);
			break;
			
		default:
			break;
			
	}

	stat = RCM_GetJobSourceLocator(param_bag, &p_locator);
    XERR_OK_GO(stat);

    stat = XMW_LOCATOR_GetType(p_locator, &locator_type);
    XERR_OK_AB(stat);

    if(XLOCATOR_TYPE_NULL != locator_type)
    {
        stat = XMW_LOCATOR_EVENT_MakeFromLocator(p_locator, &p_streaming_job->src_locator);
        XERR_OK_AB(stat);

        p_streaming_job->is_src_locator_null = XFALSE;
    }
    else
    {
        p_streaming_job->is_src_locator_null = XTRUE;
        XDEBUG_LOW_REPORT_0(0u, "Get tune option dummy live job has a null source locator!");
    }

    /* caching frontend type */
    stat = RCM_GetFrontEndType(param_bag, &frontend_type);
    XERR_OK_AB(stat);

    /*=== Creation time ===*/
    RCM_FW_UTIL_SetUI32Property(p_job, E_STREAMING_JOB_PROP_CREATION_TIME, streaming_creation_time_index++);
    XERR_OK_AB(stat);

    RCM_FW_UTIL_SetUI32Property(p_job, E_STREAMING_JOB_PROP_FRONTEND_TYPE, frontend_type);
    XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;

    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS STREAMING_JOB_INTL_HandleEvent(_in_out_ RCM_JOB*       p_job,
                                                _in_ JOB_EVENT_INFO*    p_event)
{
    XSTATUS stat = XSTATUS_OK;
	XULONG	temp_ulong = 0;
    XBOOL   is_terminated;
	RCM_STREAMING_TYPE streaming_type = E_RCM_STREAMING_TYPE_UNDEF;

    XDEBUG_DEFINE_FUNC(STREAMING_JOB_INTL_HandleEvent)

    RCM_FW_UTIL_GetBoolProperty(p_job,
                                                                                   E_STREAMING_JOB_PROP_JR_TERMINATED,
                                                                                   &is_terminated);

    if(!is_terminated)
    {
        XBOOL   is_tuner_released = XFALSE;
        XBOOL   is_decoder_released = XFALSE;

        stat = RCM_FW_UTIL_GetUI32Property(p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &temp_ulong);
		streaming_type = (RCM_STREAMING_TYPE)temp_ulong;
		XERR_OK_AB(stat);
		XDEBUG_ASSERT(streaming_type != E_RCM_STREAMING_TYPE_UNDEF);

		switch(streaming_type)
		{
			case E_RCM_STREAMING_TYPE_RAW_LIVE:
				
                stat = RCM_FW_UTIL_IsReleasedByUser(p_job,
                                                    p_event,
                                                    F_RCM_RESOURCE_TYPE_TUNER,
                                                    E_RCM_USE_TYPE_TUNER_TRIVIAL,
                                                    &is_tuner_released);
				XERR_OK_AB(stat);
				break;

			case  E_RCM_STREAMING_TYPE_RAW_CONTENT:
				
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
                stat = RCM_FW_UTIL_IsReleasedByUser(p_job,
                                                    p_event,
                                                    F_RCM_RESOURCE_TYPE_DECODER,
                                                    E_RCM_USE_TYPE_DECODER_TRIVIAL,
                                                    &is_decoder_released);
				XERR_OK_AB(stat);
#endif				
				break;
				
			case E_RCM_STREAMING_TYPE_ENCODED_LIVE:
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT				
                stat = RCM_FW_UTIL_IsReleasedByUser(p_job,
                                                    p_event,
                                                    F_RCM_RESOURCE_TYPE_TUNER,
                                                    E_RCM_USE_TYPE_TUNER_TRIVIAL,
                                                    &is_tuner_released);
				XERR_OK_AB(stat);
                stat = RCM_FW_UTIL_IsReleasedByUser(p_job,
                                                    p_event,
                                                    F_RCM_RESOURCE_TYPE_DECODER,
                                                    E_RCM_USE_TYPE_DECODER_TRIVIAL,
                                                    &is_decoder_released);
				XERR_OK_AB(stat);
#endif				
				break;
				
			default:
				XDEBUG_ASSERT_ZERO("Unknown streaming type");
				break;
				
		}

        if(is_tuner_released == XTRUE || is_decoder_released == XTRUE)
        {
            stat = RCM_FW_UTIL_SetBoolProperty(p_job, E_STREAMING_JOB_PROP_JR_TERMINATED, XTRUE);
            XERR_OK_AB(stat);
        }
    }

    XDEBUG_EXIT_POINT;

    return stat;
}
