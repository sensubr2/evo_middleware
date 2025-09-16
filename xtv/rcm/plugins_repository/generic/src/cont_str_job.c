/*****************************************************************************\
   Copyright (C) 2004  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

   The copyright of this document is vested in NDS Ltd. without whose prior
   written permission its contents must not be published,adapted
   or reproduced in any form or disclosed or issued to any third party.

   ===========================================================================
   \Implementation details: This file implements Cont str Job Object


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
#include "disk_resource_instance.h"
#include "disk_resource_factory.h"
#include "rcm_if.h"
#include "cont_str_job.h"
#include "cont_str_private.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "rcm_common.h"
#include "xt_t048.h"
#include "xtv1_037.h"
/* catalog access */
#include "xinfo.h"
#include "ctlg.h"
#include "x37_psched.h"

/*****************************************************************************\
   \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("cont_str_job.c", RCM)

/*****************************************************************************\
   \Constants
\*****************************************************************************/

/*****************************************************************************\
   \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char         *p_rcm_un_used_var;
extern XULONG       rcm_un_used_var;

/*****************************************************************************\
\Virtual Methods Prototypes
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_Construct(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_Copy(
						  _in_	RCM_JOB		*p_job,
						  _in_	RCM_JOB		*p_other);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetRcmInfo(
								  _in_   RCM_JOB		*p_job,
								  _out_  RCM_JOB_INFO *p_job_info);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetProperty(
								  _in_   RCM_JOB				*p_job,
								  _in_   JOB_PROP_INFO		*p_prop_info,
								  _out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_Update(
							_in_	RCM_JOB				*p_job,
							_in_	JOB_UPDATE_INFO		*p_update_info,
							_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetAssociatedDest(
	_in_   RCM_JOB	*p_job,
                                         _out_  XLOCATOR         *p_dest);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetAssociatedStorage(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest);
/*===========================================================================*/
/*===========================================================================*/

PRVFUNC XSTATUS CONT_STR_INTL_GetFrontEndType(
	_in_   RCM_JOB	*p_job,
    _out_  XFRONTEND_TYPE     *p_frontend_type);

/*===========================================================================*/
/*===========================================================================*/

PRVFUNC XSTATUS CONT_STR_INTL_GetEvent(
							   _in_   RCM_JOB			*p_job,
							   _out_   XLOCATOR_EVENT  *p_event,
							   _out_   XBOOL			*p_is_null);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_FilterSortAssignOptions(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                            num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_StopCheckingConfig(
	_in_	RCM_JOB *p_job,
	_in_       RM_CONFIG_STAT  *p_config_status,
	_out_	XBOOL           *p_stop_check);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetRequirementId(
										_in_	RCM_JOB				*p_job,
										_out_	JR_REQUIREMENT_ID	*p_requirement_id);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_DebugPrint(_in_ RCM_JOB                         *p_job);
/*===========================================================================*/
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS CONT_STR_INTL_GetPoi(
					_in_	RCM_JOB			*p_job,
					_in_	POI_SET_TYPE	type,
					_out_	POI_SET			*p_poi_set);

/*===========================================================================*/

PRVFUNC XSTATUS CONT_STR_INTL_GetDiskContentMoveState(
					_in_		RCM_JOB		 *p_job,
					_out_		void		 *p_dest);

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_HandleEvent(
							   _in_out_	RCM_JOB			*p_job,
							   _in_		JOB_EVENT_INFO	*p_event);
/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_IsReleasedByUser(
							   _in_		RCM_JOB			*p_job,
							   _in_		JOB_EVENT_INFO	*p_event,
							   _out_	XBOOL			*p_is_released_by_user);
/*===========================================================================*/


/*****************************************************************************\
   \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CONT_STR_JOB_InitVirtualTable(_out_ JOB_INTERFACE *virtualTable)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_JOB_InitVirtualTable)

	XDEBUG_ASSERT(virtualTable);
	memset(virtualTable, 0, sizeof(*virtualTable));

	/* set the virtual table for job */
	virtualTable->construct						= CONT_STR_INTL_Construct;
	virtualTable->copy							= CONT_STR_INTL_Copy;
	virtualTable->setToRefPoint					= XNULL;
	virtualTable->getInfo						= CONT_STR_INTL_GetRcmInfo;
	virtualTable->getProperty					= CONT_STR_INTL_GetProperty;
	virtualTable->update						= CONT_STR_INTL_Update;
	virtualTable->getAssociatedDest				= CONT_STR_INTL_GetAssociatedDest;
	virtualTable->getAssociatedStorage			= CONT_STR_INTL_GetAssociatedStorage;
	virtualTable->getEvent						= CONT_STR_INTL_GetEvent;
	virtualTable->filterSortConfigAssignments	= CONT_STR_INTL_FilterSortAssignOptions;
	virtualTable->stopCheckingConfiguration		= CONT_STR_INTL_StopCheckingConfig;
	virtualTable->getPOI						= CONT_STR_INTL_GetPoi;
	virtualTable->getRequirementID				= CONT_STR_INTL_GetRequirementId;
	virtualTable->printJob						= CONT_STR_INTL_DebugPrint;
	virtualTable->getFrontEndType				= CONT_STR_INTL_GetFrontEndType;
	virtualTable->getDiskContentMoveState		= CONT_STR_INTL_GetDiskContentMoveState;


	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_Construct(
	_in_ RCM_JOB         *p_job,
	_in_ RCM_JOB_PARAMS_HANDLE param_bag)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_Construct)

	XSTATUS stat = X_OK;
	CONT_STR_JOB			*p_cont_str;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;


	XDEBUG_ASSERT(p_job);

/* Ensure that this is an content streaming job */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB_TYPE job_type;

		if ((param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) &&
			(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL))
		{
			stat = RCM_GetJobType(param_bag, &job_type);
			XERR_AB(job_type == E_RCM_JOB_TYPE_CONTENT_STREAM);
		}
	}
#endif

	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_CLONE_HANDLE);


	p_cont_str = CONT_STR_DOWNCAST(p_job);

	/* any case fields setting */
	p_cont_str->baseJob.props_cache.p_memory = p_cont_str->cacheMemory;

    /* setting term flag to false */
    prop_info.prop = E_CONT_STR_JR_TERM;
    prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
    prop_value.value.boolVal = XFALSE;
    stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
    XERR_OK_AB(stat);

    /*No properties to cache*/
    
	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_Copy(
	_in_ RCM_JOB         *p_job,
	_in_ RCM_JOB         *p_other)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_Copy)

	XSTATUS stat = X_OK;

	/* XDEBUG_DEFINE_FUNC(REC_COPY) */

	/* Next lines is only for warning removal 'unused variable'*/

	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_other;

	return X_OK;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetRcmInfo(
	_in_ RCM_JOB                *p_job,
	_out_ RCM_JOB_INFO *p_job_info)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetRcmInfo)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_job_info);

	/* common job info */
	stat = JOB_COMMON_GetInfo(p_job, p_job_info);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetProperty(
	_in_ RCM_JOB                                        *p_job,
	_in_ JOB_PROP_INFO                  *p_prop_info,
	_out_ RCM_JOB_PROPERTY_VALUE *p_prop_value)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetProperty)

	if (p_prop_info->propType != E_JOB_PROP_TYPE_INTERNAL)
	{
		XDEBUG_ASSERT_ZERO("not supported");
		return X_ERROR;
	}

	return JOB_COMMON_GetCachedProperty(p_job, p_prop_info, p_prop_value);
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_Update(
	_in_ RCM_JOB                         *p_job,
	_in_ JOB_UPDATE_INFO     *p_update,
	_out_ JOB_PRIORITY_CHANGE *p_priority_change)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_Update)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_update);

	switch (p_update->type)
	{
	case E_JOB_UPDATE_TYPE_EVENT:
        stat = CONT_STR_INTL_HandleEvent(p_job, &p_update->info.event_info);
		XERR_OK_AB(stat);
		break;

	case E_JOB_UPDATE_TYPE_SET_PROPERTY:
		XDEBUG_ASSERT(p_update->info.prop_info.prop_info.propType ==
					  E_JOB_PROP_TYPE_INTERNAL);

		stat = JOB_COMMON_SetCachedProperty(p_job,
											&p_update->info.prop_info.prop_info,
											&p_update->info.prop_info.prop_value);
		XERR_OK_AB(stat);
		break;
	case E_JOB_UPDATE_TYPE_JOB_UPDATE:
	default:
		XDEBUG_ASSERT_ZERO("unexpected");
		return X_ERROR;
	}

	if (p_priority_change)
	{
		*p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetAssociatedDest(
	_in_ RCM_JOB  *p_job,
	_out_ XLOCATOR *p_dest)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetAssociatedDest)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_dest);
	/* Next line is only for warning removal 'unused variable'*/

	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_dest;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetAssociatedStorage(
	_in_ RCM_JOB          *p_job,
	_out_ void             *p_dest)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetAssociatedStorage)
	/* Next line is only for warning removal 'unused variable'*/

	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_dest;



	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetEvent(
	_in_ RCM_JOB                       *p_job,
	_out_ XLOCATOR_EVENT  *p_event,
	_out_ XBOOL                        *p_is_null)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetEvent)

    /* Next line is only for warning removal 'unused variable'*/

    p_rcm_un_used_var   = (char *) p_job;
    p_rcm_un_used_var   = (char *) p_event;
    p_rcm_un_used_var   = (char *) p_is_null;

	return X_OK;
}
/*===========================================================================*/

PRVFUNC XSTATUS CONT_STR_INTL_FilterSortAssignOptions(
	_in_ RCM_JOB                                                 *p_job,
	_in_ JOB_CONFIGURATION_REQUIREMENT   *p_config,
	_in_ int num_of_assignments,
	_in_out_ RM_CONFIGURATION_ASSIGNMENT         *p_assign_options,
	_out_ int                                                             *p_options_num)
{
	XDEBUG_DEFINE_FUNC(RB_FILTER_SORT_ASSIGN_OPTIONS)

	XDEBUG_ASSERT(p_options_num);

	/* Next 3 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_config;
	p_rcm_un_used_var	= (char *) p_assign_options;

	*p_options_num = num_of_assignments;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_StopCheckingConfig(
	_in_ RCM_JOB                 *p_job,
	_in_ RM_CONFIG_STAT  *p_config_status,
	_out_ XBOOL           *p_stop_check)
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_config_status;

	*p_stop_check = XTRUE;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetRequirementId(
	_in_ RCM_JOB                         *p_job,
	_out_ JR_REQUIREMENT_ID       *p_requirement_id)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetRequirementId)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;
   	XBOOL					is_terminated;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_HANDLE			job_handle;
#endif

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_requirement_id);

	/* return value init */
	*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);
#endif
	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* extract termination info */
	prop_info.prop = E_CONT_STR_JR_TERM;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	is_terminated = prop_value.value.boolVal;
    
    /*set the requirement id as decoder*/
	*p_requirement_id = E_JR_REQUIREMENT_ID_DECODER;

    
    /*it is terminated means this job is going to release all the resources assigned
    and hence set the requirement id to empty so that retry is not sent for this job
    on running the decoder imm algorithm*/
	if(is_terminated)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
	}


	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
	}

	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_DebugPrint(_in_ RCM_JOB         *p_job)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char *) p_job;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CONT_STR_INTL_GetPoi(
	_in_ RCM_JOB *p_job,
	_in_ POI_SET_TYPE type,
	_out_ POI_SET *p_poi_set)
/*!<
   \Description:
   \Parameters:
   \- p_job :
   \- p_poi_set :
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	rcm_un_used_var		= (XULONG) type;

	p_poi_set->actual_pois_num = 0;
	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_GetFrontEndType(
	_in_ RCM_JOB  *p_job,
	_out_ XFRONTEND_TYPE     *p_frontend_type)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetFrontEndType)
    /* Next 2 lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var   = (char *) p_job;
    p_rcm_un_used_var   = (char *) p_frontend_type;

	return X_OK;
}
/*===========================================================================*/

PRVFUNC XSTATUS CONT_STR_INTL_GetDiskContentMoveState(
	_in_ RCM_JOB          *p_job,
	_out_ void             *p_dest)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_GetDiskContentMoveState)
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char *) p_job;

	*(XQUOTA_ID *) p_dest = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS CONT_STR_INTL_HandleEvent(
							   _in_out_	RCM_JOB			*p_job,
							   _in_		JOB_EVENT_INFO	*p_event)
{
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_HandleEvent)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;
	XBOOL					is_terminated;
	XBOOL					is_released_by_user;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_event);

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* extract termination info */
	prop_info.prop = E_CONT_STR_JR_TERM;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);
	is_terminated = prop_value.value.boolVal;

	/* Check if live job is about to be released by user. */
	stat = CONT_STR_INTL_IsReleasedByUser(p_job, p_event, &is_released_by_user);
	XERR_OK_AB(stat);
		
	/* handle updates only if job not in init or terminated */
	if((!is_terminated) && (is_released_by_user == XTRUE))
	{
			prop_info.prop = E_CONT_STR_JR_TERM;
			prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
			prop_value.value.boolVal = XTRUE;
			stat = JOB_COMMON_SetCachedProperty(
				p_job, &prop_info, &prop_value);
			XERR_OK_AB(stat);
	}
	XDEBUG_EXIT_POINT;

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CONT_STR_INTL_IsReleasedByUser(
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
	XDEBUG_DEFINE_FUNC(CONT_STR_INTL_IsReleasedByUser)
	XSTATUS							stat = X_OK;
	JOB_ASSOCIATION_WITH_RESOURCE	res_association;
	XBOOL							is_assigned = XFALSE;

	*p_is_released_by_user = XFALSE;

	if (p_event->event == E_JOB_EVENT_BEGIN_RELEASE_START)
	{
		/* data for checking whether tuner is assigned to job */
		res_association.resource_type = F_RCM_RESOURCE_TYPE_DECODER;
		res_association.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;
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


