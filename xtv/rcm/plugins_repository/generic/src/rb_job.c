/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements Review Buffer Job Object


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
#include "rb_private.h"
#include "rb_job.h"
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
XDEBUG_DEFINE_FILE ("rb_job.c", RCM)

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
PRVFUNC XSTATUS RB_CONSTRUCT(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_COPY(
						  _in_	RCM_JOB		*p_job,
						  _in_	RCM_JOB		*p_other);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_RCM_INFO(
								  _in_   RCM_JOB		*p_job,
								  _out_  RCM_JOB_INFO *p_job_info);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_PROPERTY(
								  _in_   RCM_JOB				*p_job,
								  _in_   JOB_PROP_INFO		*p_prop_info,
								  _out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value);
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC XSTATUS RB_UPDATE(
							_in_	RCM_JOB				*p_job,
							_in_	JOB_UPDATE_INFO		*p_update_info,
							_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_ASSOCIATED_DEST(
	_in_   RCM_JOB	*p_job,
                                         _out_  XLOCATOR         *p_dest);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_ASSOCIATED_STORAGE(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest);
/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_FRONTENDTYPE (
	_in_   RCM_JOB	*p_job,
    _out_  XFRONTEND_TYPE     *p_frontend_type);

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_EVENT(
							   _in_   RCM_JOB			*p_job,
							   _out_   XLOCATOR_EVENT  *p_event,
							   _out_   XBOOL			*p_is_null);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                            num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_STOP_CHECKING_CONFIG(
	_in_	RCM_JOB *p_job,
	_in_       RM_CONFIG_STAT  *p_config_status,
	_out_	XBOOL           *p_stop_check);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_REQUIREMENT_ID(
										_in_	RCM_JOB				*p_job,
										_out_	JR_REQUIREMENT_ID	*p_requirement_id);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_DEBUG_PRINT(_in_	RCM_JOB				*p_job);
/*===========================================================================*/

/*****************************************************************************\
\Private Functions
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS RB_CacheProperties(
									 _in_out_	RB_JOB	*p_rb,
								_in_		RCM_JOB_PARAMS_HANDLE	param_bag);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RB_HandleEvent(
	_in_out_	RCM_JOB			*p_job,
	_in_		JOB_EVENT_INFO	*p_event);
/*===========================================================================*/

PRVFUNC	XSTATUS	RB_GetPoi(
					_in_	RCM_JOB			*p_job,
					_in_	POI_SET_TYPE	type,
					_out_	POI_SET			*p_poi_set);

/*===========================================================================*/

PRVFUNC XSTATUS RB_GET_DISK_CONTENT_MOVE_STATE(
					_in_		RCM_JOB		 *p_job,
					_out_		void		 *p_dest);

/*****************************************************************************\
\Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RB_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable)
{
    XDEBUG_DEFINE_FUNC(RB_JOB_InitVirtualTable)

	XDEBUG_ASSERT(virtualTable);
	memset(virtualTable, 0, sizeof(*virtualTable));

	/* set the virtual table for job */
	virtualTable->construct = RB_CONSTRUCT;
	virtualTable->copy = RB_COPY;
	virtualTable->setToRefPoint = XNULL;
	virtualTable->getInfo = RB_GET_RCM_INFO;
	virtualTable->getProperty = RB_GET_PROPERTY;
	virtualTable->update = RB_UPDATE;
	virtualTable->getAssociatedDest = RB_GET_ASSOCIATED_DEST;
    virtualTable->getAssociatedStorage = RB_GET_ASSOCIATED_STORAGE;
	virtualTable->getEvent = RB_GET_EVENT;
	virtualTable->filterSortConfigAssignments = RB_FILTER_SORT_ASSIGN_OPTIONS;
	virtualTable->stopCheckingConfiguration = RB_STOP_CHECKING_CONFIG;
	virtualTable->getPOI = RB_GetPoi;
	virtualTable->getRequirementID = RB_GET_REQUIREMENT_ID;
	virtualTable->printJob = RB_DEBUG_PRINT;
	virtualTable->getFrontEndType = RB_GET_FRONTENDTYPE;
    virtualTable->getDiskContentMoveState = RB_GET_DISK_CONTENT_MOVE_STATE;


	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS RB_JOB_GetApproxDiskLimit(
                                _in_    RCM_JOB     *p_job,
                                _out_   XULONG      *p_rec_limit)
{
    XDEBUG_DEFINE_FUNC(GetApproxDiskLimit)

    XSTATUS                 stat = X_OK;
    XPVR_RB_INFO            rb_info;
    XPROGHANDLE             prog_handle;
	RCM_JOB_PROPERTY_VALUE	prop_value;

    stat = JOB_GetProp(p_job, E_RB_PROP_HANDLE, PROP_USE_ILLEGAL, &prop_value);
    XERR_OK_AB(stat);

    /* get rb info */
    stat = XPVR_RB_GetReviewBufferInfo(prop_value.value.ulongVal, &rb_info);
	XERR_OK_AB(stat);

    /* get rec prog handle by prog id */
    stat = XCATALOG_FindById (p_job->db_handle, &prog_handle, rb_info.current_prog_id);
	XERR_OK_AB(stat);

    stat = XQUOTA_GetLimitPerProgram(p_job->db_handle, prog_handle, p_rec_limit);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_CONSTRUCT(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(RB_CONSTRUCT)

	XSTATUS					stat = X_OK;
	RB_JOB					*p_rb;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XDATA					xdata;

	XDEBUG_ASSERT(p_job);

/* Ensure that this is an RB job */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB_TYPE			job_type;

		if ( (param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) &&
			 (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) )
		{
			stat = RCM_GetJobType(param_bag, &job_type);	
			XERR_AB(job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER);
		}
	}
#endif

	p_rb = RB_DOWNCAST(p_job);

	/* any case fields setting */
	p_rb->baseJob.props_cache.p_memory = p_rb->cacheMemory;

	/* setting XDATA fields */
	prop_info.propType	= E_JOB_PROP_TYPE_INTERNAL;

	/* setting destination locator */
	prop_info.prop = E_RB_PROP_DESTINATION;
	xdata.length = sizeof(p_rb->destination);
	xdata.data = (XUCHAR *)&(p_rb->destination);
	stat = JOB_COMMON_SetXdataPropertyInfo(p_job, &prop_info, &xdata);
	XERR_OK_AB(stat);

	/* setting destination locator */
	prop_info.prop = E_RB_PROP_EVENT;
	xdata.length = sizeof(p_rb->eventRef);
	xdata.data = (XUCHAR *)&(p_rb->eventRef);
	stat = JOB_COMMON_SetXdataPropertyInfo(p_job, &prop_info, &xdata);
	XERR_OK_AB(stat);

	/* not default constructor */
	if( (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) &&
		(param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) )	
	{
	
		stat = RCM_GetJobDbHandle (param_bag, &p_job->db_handle);
		XERR_OK_AB(stat);
	
		stat = RB_CacheProperties(p_rb, param_bag);
		XERR_OK_AB(stat);

		/* initiating JR related props */
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;

		/* setting term flag to false */
		prop_info.prop = E_RB_JR_TERM;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		/* setting conflicted flag to false */
		prop_info.prop = E_RB_JR_CONFLICTED;
		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
#ifndef NO_MIL_DEBUG
	{
		XRCM_JOB_HANDLE	job_handle;

		JOB_GetHandle(p_job, &job_handle);
		if( (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL ) &&
			(param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) ) 

		{
			XPVR_RB_HANDLE	rb_handle;
			
			stat = RCM_GetJobRbHandle(param_bag, &rb_handle);
			XERR_OK_AB(stat);

			MIL_LOG_2(stat,CREATE_RB_JOB__JOB_x_RB_HANDLE_x,
		       	job_handle, rb_handle);
	    }
	}
#endif

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_COPY(
						  _in_	RCM_JOB		*p_job,
						  _in_	RCM_JOB		*p_other)
{
	XDEBUG_DEFINE_FUNC(RB_COPY)

	XSTATUS		stat = X_OK;
	RB_JOB	*p_rb;
	RB_JOB	*p_RB_other;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_other);

	p_rb = RB_DOWNCAST(p_job);
	p_RB_other = RB_DOWNCAST(p_other);

	stat = XMW_LOCATOR_EVENT_Copy(&p_rb->eventRef, &p_RB_other->eventRef);
	XERR_OK_AB(stat);

	stat = RCM_DEST_LOCATOR_Copy(
		&p_rb->destination, &p_RB_other->destination);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_RCM_INFO(
								  _in_   RCM_JOB		*p_job,
								  _out_  RCM_JOB_INFO *p_job_info)
{
	XDEBUG_DEFINE_FUNC(RB_GET_RCM_INFO)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_job_info);

	/* extract rb handle */
	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	prop_info.prop = E_RB_PROP_HANDLE;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	p_job_info->specific_info.rb_info.rb = prop_value.value.ulongVal;

	/* common job info */
	stat = JOB_COMMON_GetInfo (p_job, p_job_info);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_PROPERTY(
								  _in_   RCM_JOB					*p_job,
								  _in_   JOB_PROP_INFO			*p_prop_info,
								  _out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value)
{
	XDEBUG_DEFINE_FUNC(RB_GET_PROPERTY)

	if(p_prop_info->propType != E_JOB_PROP_TYPE_INTERNAL)
	{
		XDEBUG_ASSERT_ZERO("not supported");
		return X_ERROR;
	}

	return JOB_COMMON_GetCachedProperty(p_job, p_prop_info, p_prop_value);
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_UPDATE(
							_in_	RCM_JOB				*p_job,
                            _in_    JOB_UPDATE_INFO     *p_update,
							_out_	JOB_PRIORITY_CHANGE *p_priority_change)
{
	XDEBUG_DEFINE_FUNC(RB_UPDATE)

    XSTATUS     stat = X_OK;
	RCM_JOB_UPDATE_SPECIFIC_INFO    *p_specific;
	RCM_RESOURCE_USES_ASSIGNMENT    requirement;
	RCM_RESOURCE_INSTANCE_ID		requiredDiskId;
#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
    JOB_PROP_INFO prop_info;
    RCM_JOB_PROPERTY_VALUE	prop_value;
#endif

	XDEBUG_ASSERT(p_job);
    XDEBUG_ASSERT(p_update);

    switch(p_update->type) {

    case E_JOB_UPDATE_TYPE_EVENT:
        stat = RB_HandleEvent(p_job, &p_update->info.event_info);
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
	case E_JOB_UPDATE_TYPE_JOB_UPDATE :
		p_specific = &p_update->info.p_job_update->specific_info;

		switch ( p_update->info.p_job_update->type ) {
			case E_RCM_JOB_UPDATE_REQUIRED_RESOURCE:
				/* updating the job's requirements with a specific disk-instance id,
				according to the quota-part-handle required by the client */
				stat = DF_GetDiskInstanceIdByQuotaPart(p_specific->quota_part_handle, &requiredDiskId);

				if (stat == X_OK) 
				{
					requirement.resource_identifier.resource_type =
						F_RCM_RESOURCE_TYPE_DISK;
					requirement.resource_identifier.host_id =
						RCM_SINGLE_HOST;
					requirement.resource_identifier.instance_id = requiredDiskId;

					requirement.num_uses = 3;
					requirement.use_assignments[0].resource_use.use_type =
						E_RCM_USE_TYPE_DISK_SPACE;
					requirement.use_assignments[1].resource_use.use_type =
						E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
					requirement.use_assignments[2].resource_use.use_type =
						E_RCM_USE_TYPE_DISK_RESERVATION;

					/* set request for specific instance */
					stat = JOB_SetInstanceRequirement(p_job, &requirement, XTRUE);
					XERR_OK_AB(stat);
				}
				else 
				{
					XDEBUG_HIGH_REPORT_1(0u, "JOB_UPDATE_REQUIRED_RESOURCE: no disk instance found for the required quota-part-handle 0x%x\n",
						p_specific->quota_part_handle );
				}
				break;

#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
            case E_RCM_JOB_UPDATE_TYPE_USER_PROPERTY:
                XDEBUG_HIGH_REPORT_1(0u, "E_RCM_JOB_UPDATE_TYPE_USER_PROPERTY: type :0x%x\n",
                            p_specific->user_property.type);

                if (p_specific->user_property.type == E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_IS_FOREGROUND)
                {
                    XDEBUG_HIGH_REPORT_1(0u, "E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_IS_FOREGROUND: value :0x%x\n",
                                p_specific->user_property.prop_value.value.boolVal);

                    prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
                    prop_info.prop = E_RB_PROP_IS_FOREGROUND;
                    prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
                    prop_value.value.boolVal = p_specific->user_property.prop_value.value.boolVal;

                    stat = JOB_COMMON_SetCachedProperty(p_job,
                                                 &prop_info,
                                                 &prop_value);
                }
                else if (p_specific->user_property.type == E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_PRIORITY)
                {
                    XDEBUG_HIGH_REPORT_1(0u, "E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_PRIORITY: value :0x%x\n",
                                p_specific->user_property.prop_value.value.ulongVal);

                    prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
                    prop_info.prop = E_RB_PROP_USER_PRIORITY;
                    prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
                    prop_value.value.ulongVal = p_specific->user_property.prop_value.value.ulongVal;

                    stat = JOB_COMMON_SetCachedProperty(p_job,
                                                 &prop_info,
                                                 &prop_value);
                }
                break;
#endif
			default:
				break;
		}
		break;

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
PRVFUNC XSTATUS RB_GET_ASSOCIATED_DEST(
	_in_   RCM_JOB	*p_job,
	_out_  XLOCATOR *p_dest)
{
	XDEBUG_DEFINE_FUNC(RB_GET_ASSOCIATED_DEST)

	XSTATUS		stat = X_OK;
	RB_JOB	*p_rb;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_dest);

	p_rb = RB_DOWNCAST(p_job);

	stat = RCM_DEST_LOCATOR_MakeFromDestLocator(&p_rb->destination, p_dest);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_ASSOCIATED_STORAGE(
					_in_		RCM_JOB		 *p_job,
					_out_		void		 *p_dest)
{
    XDEBUG_DEFINE_FUNC(RB_GET_ASSOCIATED_STORAGE)
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;

    *(XQUOTA_ID *)p_dest = XQUOTA_FOR_REVIEW_BUFFER;

    return X_OK;
}
PRVFUNC XSTATUS RB_GET_DISK_CONTENT_MOVE_STATE(
					_in_		RCM_JOB		 *p_job,
					_out_		void		 *p_dest)
{
    XDEBUG_DEFINE_FUNC(RB_GET_DISK_CONTENT_MOVE_STATE)
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;

    *(XQUOTA_ID *)p_dest = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

    return X_OK;
}



/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_FRONTENDTYPE (
	_in_   RCM_JOB	*p_job,
    _out_  XFRONTEND_TYPE     *p_frontend_type)
{
	XDEBUG_DEFINE_FUNC(RB_GET_FRONTENDTYPE)

	XSTATUS		stat = X_OK;
	JOB_PROP_INFO prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
    XBOOL                   p_is_null;
    XLOCATOR                locator;
    XLOCATOR_EVENT          locator_event;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_frontend_type);

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	prop_info.prop = E_RB_PROP_FRONTEND_TYPE;

	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_GO(stat);

	*p_frontend_type = (XFRONTEND_TYPE)prop_value.value.ulongVal;

    
    /*in some case NIT information will not be available ,  by default XINVALID_FRONTEND
    will be set, so we will have to query the front end type from core and set it, 
    below is the change for that*/
    if(*p_frontend_type == XINVALID_FRONTEND)
    {
      stat =  RB_GET_EVENT(p_job,&locator_event,&p_is_null);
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
PRVFUNC XSTATUS RB_GET_EVENT(
							   _in_   RCM_JOB			*p_job,
							   _out_   XLOCATOR_EVENT  *p_event,
							   _out_   XBOOL			*p_is_null)
{
	XDEBUG_DEFINE_FUNC(RB_GET_EVENT)

	XSTATUS		stat = X_OK;
	RB_JOB	*p_rb;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_event);
	XDEBUG_ASSERT(p_is_null);

	*p_is_null = XFALSE;

	p_rb = RB_DOWNCAST(p_job);

	stat = XMW_LOCATOR_EVENT_Copy(p_event, &p_rb->eventRef);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                              num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num)
{
	XDEBUG_DEFINE_FUNC(RB_FILTER_SORT_ASSIGN_OPTIONS)

	XDEBUG_ASSERT(p_options_num);

	/* Next 3 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config;
	p_rcm_un_used_var = (char*)p_assign_options;

	*p_options_num = num_of_assignments;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_STOP_CHECKING_CONFIG(
			_in_			RCM_JOB			*p_job,
			_in_			RM_CONFIG_STAT  *p_config_status,
			_out_			XBOOL           *p_stop_check)
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config_status;
		
	*p_stop_check = XTRUE;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_GET_REQUIREMENT_ID(
	_in_	RCM_JOB				*p_job,
	_out_	JR_REQUIREMENT_ID	*p_requirement_id)
{
	XDEBUG_DEFINE_FUNC(RB_GET_REQUIREMENT_ID)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;
	XBOOL					is_terminated;
	XBOOL					is_conf;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_requirement_id);

	/* return value init */
	*p_requirement_id = E_JR_REQUIREMENT_ID_UNDEF;

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* extract termination info */
	prop_info.prop = E_RB_JR_TERM;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);
	is_terminated = prop_value.value.boolVal;

	/* extract conflict info */
	prop_info.prop = E_RB_JR_CONFLICTED;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);
	is_conf = prop_value.value.boolVal;

	*p_requirement_id = E_JR_REQUIREMENT_ID_TUNER_DISK_OC;
	if(is_terminated)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
	}
	else if(is_conf)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_DISK_FIX;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_UNDEF;
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_DEBUG_PRINT(_in_		RCM_JOB		*p_job)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	
	return X_OK;
}

PRVFUNC XSTATUS RB_CacheProperties(
									 _in_out_	RB_JOB	*p_rb,
									 _in_		RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(RB_CacheProperties)

	XSTATUS							stat = X_OK;
	RCM_JOB_PROPERTY_VALUE			propVal;
	JOB_PROP_INFO					internal_prop_info;
	RCM_JOB							*p_job;
	XPROGHANDLE         progHandle;
	XPVR_RB_INFO        rb_info;
	XPVR_RB_HANDLE		rb_handle;
	XFRONTEND_TYPE		frontend_type;

	XDEBUG_ASSERT(p_rb);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);

	p_job = JOB_UPCAST(p_rb);

	/* caching rb handle */
	stat = RCM_GetJobRbHandle(param_bag, &rb_handle);
	XERR_OK_AB(stat);
	
	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = rb_handle;
	internal_prop_info.prop = E_RB_PROP_HANDLE;
    stat =  JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
    XERR_AB(stat == X_OK);

	/* caching destination and event xlocators */
	
	/* read the rb info by the handle */
	stat = XPVR_RB_GetReviewBufferInfo(propVal.value.ulongVal, &rb_info);
    XERR_AB(stat == X_OK);

	/* convert the xlocator from the info to the xlocator decoder of this 
	rb job */
	stat = RCM_DEST_LOCATOR_MakeFromXLoc(&rb_info.dest, &(p_rb->destination));
	XERR_OK_AB(stat);
	
	/* get the current program of this rb job and extract its XLOCATOR_EVENT */

    stat = XCATALOG_FindById (p_job->db_handle, &progHandle, rb_info.current_prog_id);
    XERR_AB(stat == X_OK);

	stat = CATALOG_GetEventRef(p_job->db_handle, progHandle, &(p_rb->eventRef));
	XERR_AB(stat == X_OK);

	/* caching frontend type */
	stat = RCM_GetFrontEndType (param_bag, &frontend_type);
	XERR_OK_AB(stat);

	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = frontend_type;
	internal_prop_info.prop = E_RB_PROP_FRONTEND_TYPE;
    stat =  JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
    XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS RB_HandleEvent(
	_in_out_	RCM_JOB			*p_job,
	_in_		JOB_EVENT_INFO	*p_event)
{
	XDEBUG_DEFINE_FUNC(RB_HandleEvent)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;
	XBOOL					is_terminated;
	XBOOL					is_conf;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_event);

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* extract termination info */
	prop_info.prop = E_RB_JR_TERM;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);
	is_terminated = prop_value.value.boolVal;

	/* extract conflict info */
	prop_info.prop = E_RB_JR_CONFLICTED;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);
	is_conf = prop_value.value.boolVal;

	/* handle updates only if job not in init or terminated */
	if(!is_terminated)
	{
		if((is_conf && p_event->event == E_JOB_EVENT_JR_ACTIVE_CONFIG_VIOLATED) ||
			(!is_conf && p_event->event == E_JOB_EVENT_RESOURCES_RELEASED_START))
		{
			prop_info.prop = E_RB_JR_TERM;
			prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
			prop_value.value.boolVal = XTRUE;
			stat = JOB_COMMON_SetCachedProperty(
				p_job, &prop_info, &prop_value);
			XERR_OK_AB(stat);
		}
		else if(!is_conf &&
			p_event->event == E_JOB_EVENT_RESOURCES_RELEASED_START)
		{
			prop_info.prop = E_RB_JR_CONFLICTED;
			prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
			prop_value.value.boolVal = XTRUE;
			stat = JOB_COMMON_SetCachedProperty(
				p_job, &prop_info, &prop_value);
			XERR_OK_AB(stat);
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	RB_GetPoi(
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
