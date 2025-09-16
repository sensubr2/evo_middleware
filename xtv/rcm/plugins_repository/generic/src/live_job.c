/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements Live Job Object


\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "job.h"
#include "job_factory.h"
#include "rcm_if.h"
#include "live_private.h"
#include "live_job.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "xt_t048.h"
#include "tdate.h"
#include "type2str.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("live_job.c", RCM)

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
	\Virtual Methods Prototypes
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_CONSTRUCT(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_COPY(
						  _in_	RCM_JOB		*p_job,
						  _in_	RCM_JOB		*p_other);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_RCM_INFO(
								  _in_   RCM_JOB		*p_job,
								  _out_  RCM_JOB_INFO *p_job_info);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_PROPERTY(
								  _in_   RCM_JOB				*p_job,
								  _in_   JOB_PROP_INFO		*p_prop_info,
								  _out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS LIVE_UPDATE(
							_in_	RCM_JOB				*p_job,
							_in_	JOB_UPDATE_INFO		*p_update_info,
							_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_ASSOCIATED_DEST(
	_in_   RCM_JOB	*p_job,
	_out_  XLOCATOR *p_dest);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_ASSOCIATED_STORAGE(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest);
/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_FRONTENDTYPE (
	_in_   RCM_JOB	*p_job,
    _out_  XFRONTEND_TYPE     *p_frontend_type);

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_EVENT(
								  _in_   RCM_JOB			*p_job,
								  _out_   XLOCATOR_EVENT  *p_event,
								  _out_   XBOOL				*p_is_null);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                            num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_STOP_CHECKING_CONFIG(
	_in_	RCM_JOB *p_job,
	_in_       RM_CONFIG_STAT  *p_config_status,
	_out_	XBOOL           *p_stop_check);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_REQUIREMENT_ID(
										_in_	RCM_JOB				*p_job,
										_out_	JR_REQUIREMENT_ID	*p_requirement_id);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_DEBUG_PRINT(_in_	RCM_JOB				*p_job);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_SET_PRIORITY(
								_in_   RCM_JOB				*pJob,
								_in_   E_JOB_PRIORITY	priority);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_UPDATE_STRATEGY(
								_in_   RCM_JOB				*pJob,
								_in_   XULONG				strategy);
/*===========================================================================*/

/*****************************************************************************\
	\Private Functions
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_CacheProperties(
	_in_out_	LIVE_JOB	*p_live,
	_in_		RCM_JOB_PARAMS_HANDLE	param_bag);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_HandleEvent(
								 _in_out_	RCM_JOB			*p_job,
								 _in_		JOB_EVENT_INFO	*p_event);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC	XSTATUS	Live_GetPoi(
					_in_	RCM_JOB			*p_job,
					_in_	POI_SET_TYPE	type,
					_out_	POI_SET			*p_poi_set);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS IsReleasedByUser(
							   _in_		RCM_JOB			*p_job,
							   _in_		JOB_EVENT_INFO	*p_event,
							   _out_	XBOOL			*p_is_released_by_user);
/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_DISK_CONTENT_MOVE_STATE(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest);
/*===========================================================================*/



/*****************************************************************************\
	\Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable)
{
    XDEBUG_DEFINE_FUNC(LIVE_JOB_InitVirtualTable)

	XDEBUG_ASSERT(virtualTable);
	memset(virtualTable, 0, sizeof(*virtualTable));

	/* set the virtual table for job */
	virtualTable->construct = LIVE_CONSTRUCT;
	virtualTable->copy = LIVE_COPY;
	virtualTable->getInfo = LIVE_GET_RCM_INFO;
	virtualTable->getProperty = LIVE_GET_PROPERTY;
	virtualTable->update = LIVE_UPDATE;
	virtualTable->getAssociatedDest = LIVE_GET_ASSOCIATED_DEST;
    virtualTable->getAssociatedStorage = LIVE_GET_ASSOCIATED_STORAGE;
	virtualTable->getEvent = LIVE_GET_EVENT;
	virtualTable->filterSortConfigAssignments = LIVE_FILTER_SORT_ASSIGN_OPTIONS;
	virtualTable->stopCheckingConfiguration = LIVE_STOP_CHECKING_CONFIG;
	virtualTable->getPOI = Live_GetPoi;
	virtualTable->getRequirementID = LIVE_GET_REQUIREMENT_ID;
	virtualTable->printJob = LIVE_DEBUG_PRINT;
	virtualTable->setPriority = LIVE_SET_PRIORITY;
	virtualTable->updateStrategy = LIVE_UPDATE_STRATEGY;
	virtualTable->getFrontEndType = LIVE_GET_FRONTENDTYPE;
    virtualTable->getDiskContentMoveState = LIVE_GET_DISK_CONTENT_MOVE_STATE;

    return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_CONSTRUCT(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(LIVE_CONSTRUCT)

	XSTATUS					stat = X_OK;
	LIVE_JOB				*p_live;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XDATA					xdata;

	XDEBUG_ASSERT(p_job);

/* Ensure that this is an LIVE job */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB_TYPE			job_type;

		if ( (param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) &&
			 (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) )
		{
			stat = RCM_GetJobType(param_bag, &job_type);	
			XERR_AB(job_type == E_RCM_JOB_TYPE_LIVE);
		}
	}
#endif

	p_live = LIVE_DOWNCAST(p_job);

	/* any case fields setting */
	p_live->baseJob.props_cache.p_memory = p_live->cacheMemory;

	/* setting XDATA fields */
	prop_info.propType	= E_JOB_PROP_TYPE_INTERNAL;

	/* setting destination locator */
	prop_info.prop = E_LIVE_PROP_DEST_ID;
	xdata.length = sizeof(p_live->destination);
	xdata.data = (XUCHAR *)&(p_live->destination);
	stat = JOB_COMMON_SetXdataPropertyInfo(p_job, &prop_info, &xdata);
	XERR_OK_AB(stat);

	/* setting destination locator */
	prop_info.prop = E_LIVE_PROP_LOCATOR_EVENT;
	xdata.length = sizeof(p_live->eventRef);
	xdata.data = (XUCHAR *)&(p_live->eventRef);
	stat = JOB_COMMON_SetXdataPropertyInfo(p_job, &prop_info, &xdata);
	XERR_OK_AB(stat);

	/* not default constructor */
	if( (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) && 
		(param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) )

	{
		
		stat = LIVE_CacheProperties(p_live, param_bag);
		XERR_OK_AB(stat);

        /* initiating JR related props */
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;

		/* setting term flag to false */
		prop_info.prop = E_LIVE_JR_TERM;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		/* set NOT_ASSIGNED prop to true.*/
		prop_info.prop = E_LIVE_PROP_NOT_ASSIGNED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XTRUE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		/* set job to not protected. */
		prop_info.prop = E_LIVE_PROP_IS_PROTECTED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

        /* set job to not boosted */
		prop_info.prop = E_LIVE_PROP_IS_BOOSTED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

        /* set fake boost false (used at EIT patch and force tune) */
		prop_info.prop = E_LIVE_PROP_IS_FAKE_BOOSTED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

        /* set force tune processed false (relevent only for force tune live) */
        prop_info.prop = E_LIVE_PROP_FORCE_PROCESSED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		/* init the degraded flag */
		prop_info.prop = E_LIVE_PROP_IS_DEGRADED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XTRUE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		/* init the CC_SMAE_SERVICE flag */
		prop_info.prop = E_LIVE_PROP_IS_CC_SAME_SERVICE;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
#ifndef NO_MIL_DEBUG	
/*	{ */
		/* TBD: this debug is based on OpenTV implementation. Since relevant function 
		such as type2str and Eventread in 48.h are also OpenTv based.*/
/* RCM.3.0.11 Eitan - put in comment because this code is used by MOR Project,
which is CORE implementation.
RCM should have a project-specific toString function for locators, 
to be implemented by configurators.

		XRCM_JOB_HANDLE	job_handle;
		XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];

		JOB_GetHandle(p_job, &job_handle);

		if( p_params != XNULL )
		{

			TYPE2STR_Xlocator(p_params->specific.live.p_source, xloc_str);
			MIL_LOG_2(stat,CREATE_LIVE_JOB__JOB_x_XLOCATOR_s,
				job_handle,
				xloc_str);
		}
	}
*/
#endif

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_COPY(
						  _in_	RCM_JOB		*p_job,
						  _in_	RCM_JOB		*p_other)
{
	XDEBUG_DEFINE_FUNC(LIVE_COPY)

	XSTATUS		stat = X_OK;
	LIVE_JOB	*p_live;
	LIVE_JOB	*p_live_other;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_other);

	p_live = LIVE_DOWNCAST(p_job);
	p_live_other = LIVE_DOWNCAST(p_other);

	if (p_live_other->isEventNull == XFALSE)
	{
	stat = XMW_LOCATOR_EVENT_Copy(&p_live->eventRef, &p_live_other->eventRef);
	XERR_OK_AB(stat);
		p_live->isEventNull = XFALSE;
	}
	else
	{
		p_live->isEventNull = XTRUE;
	}

	stat = RCM_DEST_LOCATOR_Copy(
		&p_live->destination, &p_live_other->destination);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_RCM_INFO(
								  _in_   RCM_JOB		*p_job,
								  _out_  RCM_JOB_INFO *p_job_info)
{
	XDEBUG_DEFINE_FUNC(LIVE_GET_RCM_INFO)

	XSTATUS     stat = X_OK;
	LIVE_JOB    *p_liveJob;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_job_info);

	p_liveJob = LIVE_DOWNCAST(p_job);

	if (p_liveJob->isEventNull == XFALSE)
	{
	stat = XMW_LOCATOR_EVENT_Copy (&p_job_info->specific_info.live_info.event,
		&p_liveJob->eventRef);
	XERR_OK_GO(stat);
	}

	/* common job info */
	stat = JOB_COMMON_GetInfo (p_job, p_job_info);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_PROPERTY(
								  _in_   RCM_JOB					*p_job,
								  _in_   JOB_PROP_INFO			*p_prop_info,
								  _out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value)
{
	XDEBUG_DEFINE_FUNC(LIVE_GET_PROPERTY)

	if(p_prop_info->propType != E_JOB_PROP_TYPE_INTERNAL)
	{
		XDEBUG_ASSERT_ZERO("not supported");
		return X_ERROR;
	}

	return JOB_COMMON_GetCachedProperty(p_job, p_prop_info, p_prop_value);
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_UPDATE(
							_in_	RCM_JOB				*p_job,
                            _in_    JOB_UPDATE_INFO     *p_update,
							_out_	JOB_PRIORITY_CHANGE *p_priority_change)
{
	XDEBUG_DEFINE_FUNC(LIVE_UPDATE)

    XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);
    XDEBUG_ASSERT(p_update);

    switch(p_update->type) {

	case E_JOB_UPDATE_TYPE_EVENT:
        stat = LIVE_HandleEvent(p_job, &p_update->info.event_info);
		XERR_OK_AB(stat);
		break;

	case E_JOB_UPDATE_TYPE_SET_PROPERTY:
        XDEBUG_ASSERT(p_update->info.prop_info.prop_info.propType
                     == E_JOB_PROP_TYPE_INTERNAL);

        stat = JOB_COMMON_SetCachedProperty(p_job,
                                         &p_update->info.prop_info.prop_info,
                                         &p_update->info.prop_info.prop_value);
		XERR_OK_AB(stat);

		break;

    case E_JOB_UPDATE_TYPE_JOB_UPDATE :
	default:
		XDEBUG_ASSERT_ZERO("unexpected");
		return X_ERROR;
	}

	if(p_priority_change)
	{
		*p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_ASSOCIATED_DEST(
	_in_   RCM_JOB	*p_job,
	_out_  XLOCATOR *p_dest)
{
    XDEBUG_DEFINE_FUNC(LIVE_GET_ASSOCIATED_DEST)

    XSTATUS		stat = X_OK;
    LIVE_JOB	*p_live;

    XDEBUG_ASSERT(p_job);
    XDEBUG_ASSERT(p_dest);

    p_live = LIVE_DOWNCAST(p_job);

    stat = RCM_DEST_LOCATOR_MakeFromDestLocator(&p_live->destination, p_dest);
    XERR_OK_GO(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

/*===========================================================================*/

PRVFUNC XSTATUS LIVE_GET_ASSOCIATED_STORAGE(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest)
{
    XDEBUG_DEFINE_FUNC(LIVE_GET_ASSOCIATED_STORAGE)

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;

    *(XQUOTA_ID *)p_dest = XQUOTA_ID_ILLEGAL;

    return X_OK;
}
PRVFUNC XSTATUS LIVE_GET_DISK_CONTENT_MOVE_STATE(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest)
{
    XDEBUG_DEFINE_FUNC(LIVE_GET_DISK_CONTENT_MOVE_STATE)

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;

    *(XQUOTA_ID *)p_dest = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

    return X_OK;
}
PRVFUNC XSTATUS LIVE_GET_FRONTENDTYPE (
	_in_   RCM_JOB	*p_job,
    _out_  XFRONTEND_TYPE     *p_frontend_type)
{
	XDEBUG_DEFINE_FUNC(LIVE_GET_FRONTENDTYPE)

	XSTATUS		stat = X_OK;
	JOB_PROP_INFO prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
    XBOOL                   p_is_null;
    XLOCATOR                locator;
    XLOCATOR_EVENT          locator_event;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_frontend_type);

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	prop_info.prop = E_LIVE_PROP_FRONTEND_TYPE;

	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_GO(stat);

	*p_frontend_type = (XFRONTEND_TYPE)prop_value.value.ulongVal;
    /*in some case NIT information will not be available ,  by default XINVALID_FRONTEND
    will be set, so we will have to query the front end type from core and set it, 
    below is the change for that*/
    if(*p_frontend_type == XINVALID_FRONTEND)
    {
      stat =  LIVE_GET_EVENT(p_job,&locator_event,&p_is_null);
      XDEBUG_ASSERT(p_is_null != XTRUE);
      XERR_OK_GO(stat);
      
      XMW_LOCATOR_MakeFromLocatorEvent(&locator_event, &locator);
      
      stat = XMW_LOCATOR_GetFrontEndType (&locator, p_frontend_type);
      
      prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
	  prop_value.value.ulongVal = *p_frontend_type;
      
      if(*p_frontend_type != XINVALID_FRONTEND)
      {
	    stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
	    XERR_OK_AB(stat);
      }
    }

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_EVENT(
							   _in_   RCM_JOB			*p_job,
							   _out_   XLOCATOR_EVENT  *p_event,
							    _out_   XBOOL			*p_is_null)
{
	XDEBUG_DEFINE_FUNC(LIVE_GET_EVENT)

	XSTATUS		stat = X_OK;
	LIVE_JOB	*p_live;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_event);
	XDEBUG_ASSERT(p_is_null);

	p_live = LIVE_DOWNCAST(p_job);

	if (p_live->isEventNull == XFALSE)
	{
		*p_is_null = XFALSE;
	stat = XMW_LOCATOR_EVENT_Copy(p_event, &p_live->eventRef);
	XERR_OK_GO(stat);
	}
	else
	{
		*p_is_null = XTRUE;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                            num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num)
{
	XDEBUG_DEFINE_FUNC(LIVE_FILTER_SORT_ASSIGN_OPTIONS)

	XDEBUG_ASSERT(p_options_num);
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config;
	p_rcm_un_used_var = (char*)p_assign_options;

	*p_options_num = num_of_assignments;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_STOP_CHECKING_CONFIG(
	_in_		RCM_JOB				*p_job,
	_in_        RM_CONFIG_STAT		*p_config_status,
	_out_		XBOOL				*p_stop_check)
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config_status;

	*p_stop_check = XTRUE;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_GET_REQUIREMENT_ID(
	_in_	RCM_JOB				*p_job,
	_out_	JR_REQUIREMENT_ID	*p_requirement_id)
{
	XDEBUG_DEFINE_FUNC(LIVE_GET_REQUIREMENT_ID)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;
	XBOOL					is_terminated;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_requirement_id);

	/* return value init */
	*p_requirement_id = E_JR_REQUIREMENT_ID_UNDEF;

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* extract termination info */
	prop_info.prop = E_LIVE_JR_TERM;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	is_terminated = prop_value.value.boolVal;

	*p_requirement_id = E_JR_REQUIREMENT_ID_TUNER;
	if(is_terminated)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_UNDEF;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_SET_PRIORITY(
			_in_   RCM_JOB				*p_job,
		        _in_   E_JOB_PRIORITY		priority)
{
	XDEBUG_DEFINE_FUNC(LIVE_SET_PRIORITY)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			internal_prop_info;

	
	prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
    prop_value.value.ulongVal = priority;
	internal_prop_info.prop = E_LIVE_PROP_PRIORITY;

    stat = JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		XRCM_JOB_HANDLE		handle;

		stat = JOB_GetHandle (p_job, &handle);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "Live job 0x%x was set with new priority %d", handle, priority);
	}
#endif

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_UPDATE_STRATEGY(
								_in_   RCM_JOB				*p_job,
								_in_   XULONG				strategy)
{
	XDEBUG_DEFINE_FUNC(LIVE_UPDATE_STRATEGY)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			internal_prop_info;

	
	prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
    prop_value.value.ulongVal = (strategy & (~DUMMY_LIVE_STRATEGY));
	internal_prop_info.prop = E_LIVE_PROP_STRATEGY;

    stat = JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		XRCM_JOB_HANDLE		handle;

		stat = JOB_GetHandle (p_job, &handle);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "Live job 0x%x was updated with new strategy 0x%x", handle, strategy);
	}
#endif

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_DEBUG_PRINT(_in_	RCM_JOB				*p_job)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	
	return X_OK;
}

PRVFUNC XSTATUS LIVE_CacheProperties(
	_in_out_	LIVE_JOB	*p_live,
	_in_		RCM_JOB_PARAMS_HANDLE	param_bag)
{
    XDEBUG_DEFINE_FUNC(LIVE_CacheProperties)

    XSTATUS							stat = X_OK;
	RCM_JOB_PROPERTY_VALUE			propVal;
    RCM_JOB							*p_job;
	/* for specific tuner requirement */
	RCM_RESOURCE_USES_ASSIGNMENT    requirement;
	JOB_PROP_INFO					internal_prop_info;

	/* Counter for marking order of live jobs creation */
	static unsigned long			creation_time_index = 0;
	XULONG							strategy;
	E_JOB_PRIORITY					priority;
	RCM_HOST_ID						host_id;
	RCM_RESOURCE_INSTANCE_ID		specific_tuner_id;
	XLOCATOR						*p_locator;
	XUCHAR							locator_type;
	XFRONTEND_TYPE		            frontend_type;
    E_RCM_LIVE_PLAY_TYPE	        live_play_type;
#if defined (XTVSER_FEATURE_FCZ) || defined (FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING)
	E_RCM_LIVEJOB_TYPE				live_job_subtype;
	XDATA							xdata;
#endif


	XDEBUG_ASSERT(p_live);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);
	

	p_job = JOB_UPCAST(p_live);

	internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/*=== Creation time ===*/
	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
	propVal.value.ulongVal = creation_time_index;
	internal_prop_info.prop = E_LIVE_PROP_CREATION_TIME;
	stat =  JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);
	creation_time_index++;


	/*=== strategy bitmask ===*/
	/* Caching only the 'original' strategy without the possible additions
	of dummy live strategy */
	stat = RCM_GetJobStrategy(param_bag, &strategy);
	XERR_OK_AB(stat);

    propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = (strategy & (~DUMMY_LIVE_STRATEGY));
	
	/* ULive00013612 - When live safety is promised the MONITOR strategy is
	removed from the live. In this way the live job will not trigger actions 
	required for its monitoring. */
	if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_PROMISED_LIVE_SAFETY))
	{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		if(propVal.value.ulongVal & F_XPVR_LIVE_STRATEGY_MONITOR)
		{
			XDEBUG_LOW_REPORT_1(0u, "MONITOR startegy included in 0x%x is ignored because live safety is promised",
				propVal.value.ulongVal);
		}
#endif
		propVal.value.ulongVal &= ~F_XPVR_LIVE_STRATEGY_MONITOR;
	}
	
	internal_prop_info.prop = E_LIVE_PROP_STRATEGY;
    stat = JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);

    /*=== priority ===*/
	stat = RCM_GetJobPriorityBefore(param_bag, &priority);
	XERR_OK_AB(stat);

	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = priority;
	internal_prop_info.prop = E_LIVE_PROP_PRIORITY;
    stat = JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);

    /* === physical id ===*/
    /* Used when the strategy indicates a specific tuner */
    if ( strategy & F_XPVR_LIVE_STRATEGY_USE_TUNER )
	{
		stat = RCM_GetHostId(param_bag, &host_id);
		XERR_OK_AB(stat);		

		stat = RCM_GetJobSpecificTuner(param_bag, &specific_tuner_id);
		XERR_OK_AB(stat);
		
        requirement.resource_identifier.resource_type =
			F_RCM_RESOURCE_TYPE_TUNER;

		requirement.resource_identifier.host_id = host_id;
			
		requirement.resource_identifier.instance_id = specific_tuner_id;

		requirement.num_uses = 1;

		requirement.use_assignments[0].resource_use.use_type =
			E_RCM_USE_TYPE_TUNER_TRIVIAL;

		/* set request for specific instance */
		stat = JOB_SetInstanceRequirement(p_job, &requirement, XTRUE);
		XERR_OK_AB(stat);

		propVal.dataType = E_PROP_DATA_TYPE_ULONG;
		propVal.value.ulongVal = specific_tuner_id;
		internal_prop_info.prop = E_LIVE_PROP_PHYSICAL_ID;
		stat = JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
		XERR_OK_AB(stat);

    }

    /*==== destination id ====*/

	stat = RCM_GetJobDestLocator(param_bag, &p_locator);
	XERR_OK_AB(stat);

	stat = RCM_DEST_LOCATOR_MakeFromXLoc(p_locator, &p_live->destination);
	XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    stat = XMW_LOCATOR_GetType (p_locator, &locator_type);
	XERR_OK_AB(stat);

/*need to move this assert to generic files*/
//	XDEBUG_ASSERT(locator_type == XLOCATOR_TYPE_DECODER);
#endif
	/*==== xlocator event ===*/
	
	stat = RCM_GetJobSourceLocator(param_bag, &p_locator);
	XERR_OK_GO(stat);

	stat = XMW_LOCATOR_GetType (p_locator, &locator_type);
	XERR_OK_AB(stat);

	if (XLOCATOR_TYPE_NULL != locator_type)
	{
    stat = XMW_LOCATOR_EVENT_MakeFromLocator(p_locator, &p_live->eventRef);
	XERR_OK_AB(stat);
		p_live->isEventNull = XFALSE;
	}
	else
	{
		p_live->isEventNull = XTRUE;
		XDEBUG_LOW_REPORT_0(0u, "Get tune option dummy live job has a null source locator!");
	}

	/* caching frontend type */
	stat = RCM_GetFrontEndType (param_bag, &frontend_type);
	XERR_OK_AB(stat);

	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = frontend_type;
	internal_prop_info.prop = E_LIVE_PROP_FRONTEND_TYPE;
    stat =  JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
    XERR_AB(stat == X_OK);

	/* caching live_play_type*/
	stat = RCM_GetLivePlayType(param_bag, &live_play_type);
	XERR_OK_AB(stat);

	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = live_play_type;
	internal_prop_info.prop = E_LIVE_PROP_LIVE_PLAY_TYPE;
    stat =  JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
    XERR_AB(stat == X_OK);

#if defined (XTVSER_FEATURE_FCZ) || defined (FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING)
	xdata.length = sizeof(live_job_subtype);
	xdata.data = (XUCHAR *)&(live_job_subtype);
	stat = RCM_GetJobCreationParam(param_bag, E_RCM_JOB_CREATION_PARAM_LIVEJOB_TYPE, &xdata);
	XERR_AB(stat == X_OK);
	XDEBUG_ASSERT(live_job_subtype != E_RCM_LIVEJOB_TYPE_UNDEF);

	/* Caching the live job type - Main or PIP or FCZ Live */
	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
	propVal.value.ulongVal = live_job_subtype;
	internal_prop_info.prop = E_LIVE_PROP_LIVE_SUBTYPE;
	stat =	JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
	XERR_AB(stat == X_OK);
#endif


	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LIVE_HandleEvent(
							   _in_out_	RCM_JOB			*p_job,
							   _in_		JOB_EVENT_INFO	*p_event)
{
	XDEBUG_DEFINE_FUNC(LIVE_HandleEvent)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;
	XBOOL					is_terminated;
	XBOOL					not_assigned= XFALSE;
    XBOOL                   is_deferred;
	XULONG					strategy;
	XBOOL					is_cc_same_service;
	XBOOL					is_released_by_user;

	/* job's assignment variables */
	JR_CONFIG_REQUIREMENT_ID	satisfied_config;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_event);

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* extract termination info */
	prop_info.prop = E_LIVE_JR_TERM;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);
	is_terminated = prop_value.value.boolVal;

	/* extract strategy info */
	prop_info.prop = E_LIVE_PROP_STRATEGY;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);
	strategy = prop_value.value.ulongVal;

	/* Check if live job is about to be released by user. */
	stat = IsReleasedByUser(p_job, p_event, &is_released_by_user);
	XERR_OK_AB(stat);
		
	/* handle updates only if job not in init or terminated */
	if(!is_terminated)
	{
		if( ((p_event->event == E_JOB_EVENT_JR_ACTIVE_CONFIG_VIOLATED) && 
			 !(strategy & F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE)) || 
			(is_released_by_user == XTRUE) )
		{
			prop_info.prop = E_LIVE_JR_TERM;
			prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
			prop_value.value.boolVal = XTRUE;
			stat = JOB_COMMON_SetCachedProperty(
				p_job, &prop_info, &prop_value);
			XERR_OK_AB(stat);

			/* This is a failed live job - its priority is reduced back to degraded. */
			prop_info.prop = E_LIVE_PROP_IS_DEGRADED;
			prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
			prop_value.value.boolVal = XTRUE;
			stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
			XERR_OK_AB(stat);
		}
	}

	/* if assignment succeeded for monitored job it should become protected */
	if( (p_event->event == E_JOB_EVENT_JR_ACTIVE_CONFIG_SATISFIED) &&
		(strategy & F_XPVR_LIVE_STRATEGY_MONITOR))
	{
		stat = JOB_GetActiveConfigurationId(p_job, &satisfied_config);
		XERR_OK_AB(stat);

		if(satisfied_config == E_JR_CONFIG_REQUIREMENT_ID_TUNER)
		{
			/* Check if it the first time that the live is assigned.*/
			prop_info.prop = E_LIVE_PROP_NOT_ASSIGNED;
			stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
			XERR_OK_AB(stat);
			not_assigned = prop_value.value.boolVal;

			/* Set job to protected only if it is the first time */
			if ( not_assigned )
			{

				/* IS_PROTECTED property of a second live job on same service is 
				copied from the previous live in tuner_imm_conf. */
				prop_info.prop = E_LIVE_PROP_IS_CC_SAME_SERVICE;
				stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
				XERR_OK_AB(stat);
				is_cc_same_service = prop_value.value.boolVal;
				
				if(!is_cc_same_service)
				{
					prop_info.prop = E_LIVE_PROP_IS_PROTECTED;
					prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
					prop_value.value.boolVal = XTRUE;
					stat = JOB_COMMON_SetCachedProperty(
						p_job, &prop_info, &prop_value);
					XERR_OK_AB(stat);

					/* set FIRST_TIME_ASSIGNED prop to 0.*/
					prop_info.prop = E_LIVE_PROP_NOT_ASSIGNED;
					prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
					prop_value.value.boolVal = XFALSE;
					stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
					XERR_OK_AB(stat);
				}
			}
		}
	}

	if(p_event->event == E_JOB_EVENT_JR_ACTIVE_CONFIG_VIOLATED)
	{
		prop_info.prop = E_LIVE_PROP_IS_PROTECTED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);
	}

	if (p_event->event == E_JOB_EVENT_ASSIGN_START)
	{
		/* In beginning of assignment process set live job as not degraded -
		now it has normal priority */
		prop_info.prop = E_LIVE_PROP_IS_DEGRADED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);
	}

	/* if assignment failed - job should become degraded */
	if (p_event->event == E_JOB_EVENT_ASSIGN_END)
	{
		stat = JOB_GetActiveConfigurationId(p_job, &satisfied_config);
		XERR_OK_AB(stat);

		if(satisfied_config != E_JR_CONFIG_REQUIREMENT_ID_TUNER)
		{
            /* CQ 92410 - if it is a deferred live leave priority as is */
            prop_info.prop = E_LIVE_PROP_STRATEGY;
            stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
            XERR_OK_AB(stat);
            is_deferred = CAST2BOOL(prop_value.value.ulongVal & F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE);
            XDEBUG_LOW_REPORT_1(0u, "assign failed, is deferred? %d", is_deferred);

            if ( ! is_deferred ) {
                /* Failed live job - Set degraded */
                prop_info.prop = E_LIVE_PROP_IS_DEGRADED;
                prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
                prop_value.value.boolVal = XTRUE;
                stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
                XERR_OK_AB(stat);
            }
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

	/* TBD:If the live job becomes protected then a checking for tuner conflict
	should be made. */


/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	Live_GetPoi(
					_in_	RCM_JOB *p_job,
					_in_	POI_SET_TYPE	type,
					_out_	POI_SET	*p_poi_set)
/*!<
  \Description:
  \Parameters:
      \- p_job :
      \- p_poi_set :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	rcm_un_used_var = (XULONG)type;

	p_poi_set->actual_pois_num = 0;
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsReleasedByUser(
							   _in_		RCM_JOB			*p_job,
							   _in_		JOB_EVENT_INFO	*p_event,
							   _out_	XBOOL			*p_is_released_by_user)
/*!<
  \Description: Returns XTRUE if there is a tuner that is currently assigned to
  job and the event is E_JOB_EVENT_BEGIN_RELEASE_START, XFALSE otherwise.
  \Parameters: 
      \- p_job : Job to check
      \- p_event : Event
      \- p_is_released_by_user : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsReleasedByUser)
	XSTATUS							stat = X_OK;
	JOB_ASSOCIATION_WITH_RESOURCE	res_association;
	XBOOL							is_assigned = XFALSE;

	*p_is_released_by_user = XFALSE;

	if (p_event->event == E_JOB_EVENT_BEGIN_RELEASE_START)
	{
		/* data for checking whether tuner is assigned to job */
		res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
		res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
		res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		res_association.num_states = 1;
		
		stat = JOB_IsAssociatedWithResource(p_job, &res_association,
			&is_assigned, XNULL, XNULL);
		XERR_OK_AB(stat);

		/* If job is currently holding a tuner and the event is of
		BeginRelease then it is about to be released by the user. */
		*p_is_released_by_user = is_assigned;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
{
		XRCM_JOB_HANDLE handle;
		stat = JOB_GetHandle (p_job, &handle);
		XERR_OK_AB(stat);

		XDEBUG_HIGH_REPORT_2(0u, "Job 0x%x is_releasing %d", handle, *p_is_released_by_user);
}
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS LIVE_JOB_IsSrcLocatorNull(
	_in_    RCM_JOB             *p_job,
	_out_	XBOOL				*p_is_null)
{
	XDEBUG_DEFINE_FUNC(LIVE_JOB_IsSrcLocatorNull)
	
	XSTATUS	stat = X_OK;
	LIVE_JOB	*p_live;

	p_live = LIVE_DOWNCAST(p_job);
	*p_is_null = p_live->isEventNull;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
{
		XRCM_JOB_HANDLE handle;
		stat = JOB_GetHandle (p_job, &handle);
		XERR_OK_AB(stat);

		if (*p_is_null == XTRUE)
		{
			XDEBUG_LOW_REPORT_1(0u, "Job 0x%x has a NULL source locator", handle);
		}
		XDEBUG_EXIT_POINT;
}
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */
	

	return stat;

}
PUBFUNC XSTATUS LIVE_JOB_GetPropValues(_in_ XRCM_JOB_HANDLE job_handle, _out_ LiveJobInfo* p_live_info)
{
   XDEBUG_DEFINE_FUNC(LIVE_JOB_GetPropValues)

   XSTATUS stat = X_OK;
   RCM_JOB * p_job;

   stat = JOBS_GetJobByHandle (job_handle, &p_job);
   XERR_OK_AB(stat);

   RCM_FW_UTIL_GetUI32Property (p_job, E_LIVE_PROP_STRATEGY, &p_live_info->strategy);
   RCM_FW_UTIL_GetUI32Property (p_job, E_LIVE_PROP_PRIORITY,       &p_live_info->priority);
   RCM_FW_UTIL_GetUI32Property (p_job, E_LIVE_PROP_PHYSICAL_ID,    &p_live_info->physical_id);
   RCM_FW_UTIL_GetUI32Property (p_job, E_LIVE_PROP_CREATION_TIME,  &p_live_info->creation_time);
   RCM_FW_UTIL_GetUI32Property (p_job, E_LIVE_PROP_FRONTEND_TYPE,  &p_live_info->frontend_type);

   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_IS_PROTECTED,    &p_live_info->is_protected);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_IS_BOOSTED,      &p_live_info->is_boosted);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_IS_FAKE_BOOSTED, &p_live_info->is_fake_boosted);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_NOT_ASSIGNED,    &p_live_info->not_assigned);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_DUMMY_MONITORED, &p_live_info->dummy_monitored);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_IS_CONF_LOSER,   &p_live_info->is_conf_loser);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_JR_TERM,              &p_live_info->jr_term);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_FORCE_PROCESSED, &p_live_info->force_processed);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_IS_DEGRADED,   &p_live_info->is_degraded);
   RCM_FW_UTIL_GetBoolProperty (p_job, E_LIVE_PROP_IS_CC_SAME_SERVICE,  &p_live_info->is_cc_same_service);

   XDEBUG_EXIT_POINT;

   return stat;
}

