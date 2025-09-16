/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements CDL job object.


\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "xtv1_037.h"
#include "rcm.h"
#include "job.h"
#include "job_private.h"
#include "cdl_job.h"
#include "cdl_private.h"
#include "rcm_proj_funcs.h"
#include "xinfo.h"
#include "ctlg.h"
#include "resource_uses.h"
#ifdef LABRAT_COMPILATION
#include "xtvser_used_by_rcm.h"
#endif
/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("cdl_job.c", RCM)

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
\Functions prototypes
\*****************************************************************************/
/* CDL virtual functions */
/*===========================================================================*/

/* see definition in job_private.h*/
PRVFUNC XSTATUS CDL_Construct(
				_in_	RCM_JOB				*p_job,
				_in_	RCM_JOB_PARAMS_HANDLE	param_bag);

PRVFUNC XSTATUS CDL_GetInfo(
				_in_	RCM_JOB				*this,
				_out_   RCM_JOB_INFO		*p_jobInfo);

PRVFUNC XSTATUS CDL_GetProperty(
				_in_   RCM_JOB				*p_job,
				_in_   JOB_PROP_INFO		*p_prop_info,
				_out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value);

PRVFUNC XSTATUS CDL_Update(
				_in_	RCM_JOB				*p_job,
				_in_	JOB_UPDATE_INFO		*p_update_info,
				_out_	JOB_PRIORITY_CHANGE *p_priority_change);

PRVFUNC XSTATUS CDL_GetRequirement(
				_in_	RCM_JOB				*p_job,
				_out_	JR_REQUIREMENT_ID	*p_requirement_id);

PRVFUNC XSTATUS CDL_GetPOI(
				_in_	RCM_JOB				*p_job,
				_in_	POI_SET_TYPE		type,
				_out_	POI_SET				*p_poi_set);

PRVFUNC XSTATUS CDL_GetAssociatedStorage(
				_in_   RCM_JOB			  *this,
                _out_  void				  *p_dest);

PRVFUNC XSTATUS CDL_GetAssociatedStorage(
				_in_   RCM_JOB			  *this,
                _out_  void				  *p_dest);

PRVFUNC XSTATUS CDL_FilterSortConfigAssignments(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                              num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num);

PRVFUNC XSTATUS CDL_StopCheckingConfiguration(
	_in_	RCM_JOB				*p_job,
	_in_    RM_CONFIG_STAT		*p_config_status,
	_out_	XBOOL				*p_stop_check);

PRVFUNC XSTATUS CDL_PrintJob (_in_ RCM_JOB *this);

PRVFUNC XSTATUS IsQuotaReserved (
				_in_	CDL_JOB		*this,
				_out_   XBOOL		*p_is_reserved);

PRVFUNC XSTATUS CDL_GetDiskContentMoveState(
				_in_   RCM_JOB			  *p_job,
                _out_  void				  *p_dest);

/*****************************************************************************\
\Public Functions bodies
\*****************************************************************************/


/*===========================================================================*\
\Description: Set CDL implemented functions into job virtual table.
\*===========================================================================*/
PUBFUNC XSTATUS CDL_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable)
{
    XDEBUG_DEFINE_FUNC(CDL_JOB_InitVirtualTable)

	XDEBUG_ASSERT(virtualTable);
	memset(virtualTable, 0, sizeof(*virtualTable));

	virtualTable->construct = CDL_Construct;
	virtualTable->copy = XNULL;
	virtualTable->setToRefPoint = XNULL;
	virtualTable->getInfo = CDL_GetInfo;
	virtualTable->getProperty = CDL_GetProperty;
	virtualTable->update = CDL_Update;
	virtualTable->getAssociatedDest = XNULL;
	virtualTable->getAssociatedStorage = CDL_GetAssociatedStorage;
	virtualTable->getEvent = XNULL;
	virtualTable->filterSortConfigAssignments = CDL_FilterSortConfigAssignments;
	virtualTable->stopCheckingConfiguration = CDL_StopCheckingConfiguration;
	virtualTable->getPOI = CDL_GetPOI;
	virtualTable->getRequirementID = CDL_GetRequirement;
	virtualTable->printJob = CDL_PrintJob;
	virtualTable->getFrontEndType = NULL;
    virtualTable->getDiskContentMoveState = CDL_GetDiskContentMoveState;

    return X_OK;
}


/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*\
 Description: Implementation of Job virtual functions interface.
 The description of each function can be found in job_private.h.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_Construct(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(CDL_Construct)

	XSTATUS					stat = X_OK;
	CDL_JOB					*p_cdl_job;
	RCM_JOB_TYPE			job_type;
	XPROGRAM_ID				prog_id;	

	/* null pointer validation is done by framework (JOB_Construct)
	p_params may be RCM_JOB_PARAMS_CLONE_HANDLE in clone context,
	CDL doesn't support cloning*/

	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_CLONE_HANDLE);

	stat = RCM_GetJobType(param_bag, &job_type);
	XERR_OK_AB(stat);

	if(stat != XRCM_ERR_INVALID_HANDLE && job_type != E_RCM_JOB_TYPE_CDL)
	{
		XDEBUG_LOW_REPORT_1(0u, "Expected type is CDL, actual type is %d", job_type);
		XDEBUG_ASSERT_ZERO("Unexpected job type");
	}

	stat = RCM_GetJobProgId(param_bag, &prog_id);
	XERR_OK_AB(stat);
	
	stat = RCM_GetJobDbHandle (param_bag, &p_job->db_handle);
	XERR_OK_AB(stat);

	p_cdl_job = CDL_DOWNCAST(p_job);

	p_cdl_job->baseJob.props_cache.p_memory = p_cdl_job->cacheMemory;
	p_cdl_job->prog_id = prog_id;
	p_cdl_job->assign_purpose = F_RCM_ASSIGN_PURPOSE_NONE;

	stat = RCM_DB_PROVIDER_GetEventHndlForEventId(p_job->db_handle, p_cdl_job->prog_id, &p_cdl_job->prog_handle);
	XERR_OK_AB(stat);

	if (0xFFFFFFFE == prog_id)
	{
	
		JOB_PROP_INFO			prop_info;
		XDATA					loc_data;
		XLOCATOR_IP_PROGRAM		ip_loc_ref;
		
		loc_data.data = (XUCHAR *)&ip_loc_ref;
		
		/* setting destination locator */
		stat = RCM_DB_PROVIDER_GetBlob(p_job->db_handle, p_cdl_job->prog_handle, E_XCATALOG_PROP_LOCATOR_IP_PROGRAM, &loc_data);
		
		prop_info.prop = E_CDL_PROP_IP_LOCATOR;
		loc_data.length = sizeof(XLOCATOR_IP_PROGRAM);
		stat = JOB_COMMON_SetXdataPropertyInfo(p_job, &prop_info, &loc_data);
		XERR_OK_AB(stat);
	}

	XDEBUG_LOW_REPORT_2(0u, "CDL job  prog_id = %d prog_handle = %d",
			 p_cdl_job->prog_id, p_cdl_job->prog_handle);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_GetInfo (_in_  RCM_JOB		 *this,
                             _out_ RCM_JOB_INFO   *p_jobInfo)
{
    XDEBUG_DEFINE_FUNC(CDL_GetInfo)

	XSTATUS     stat = X_OK;
    CDL_JOB     *p_cdl_job = CDL_DOWNCAST(this);
	RCM_JOB_PROPERTY_VALUE	 propValue;

    /* CDL specific info */
    p_jobInfo->specific_info.cdl_info.prog_id = p_cdl_job->prog_id;

	if(p_jobInfo->specific_info.cdl_info.prog_id == 0xFFFFFFFE)
	{		
		p_jobInfo->specific_info.cdl_info.prog_id = 0;
	}	
	
	propValue.value.dataVal.data = (XUCHAR *)&(p_jobInfo->specific_info.cdl_info.ip_locator);
	propValue.value.dataVal.length = sizeof(XLOCATOR_IP_PROGRAM);
	
	stat = JOB_GetProp(this, E_CDL_PROP_IP_LOCATOR, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);	
    
	XDEBUG_LOW_REPORT_1(0u, "prog id %d ",
		p_cdl_job->prog_id);

    /* common job info */
    stat = JOB_COMMON_GetInfo (this, p_jobInfo);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_Update(
	_in_	RCM_JOB					*p_job,
	_in_    JOB_UPDATE_INFO			*p_update,
	_out_	JOB_PRIORITY_CHANGE 	*p_priority_change)
{
	XDEBUG_DEFINE_FUNC(CDL_Update)

	XSTATUS		stat = X_OK;
	CDL_JOB		*p_cdl_job= CDL_DOWNCAST(p_job);
	XBOOL		quota_is_reserved = XFALSE;
 	
	XDEBUG_ASSERT(p_job);
    XDEBUG_ASSERT(p_update);

    if (p_priority_change) {
		*p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	}

    switch(p_update->type)
	{
     case E_JOB_UPDATE_TYPE_SET_PROPERTY:
		 /* Update job_handle */
		 stat = JOB_COMMON_SetCachedProperty(p_job, 
			 &(p_update->info.prop_info.prop_info), 
			 &(p_update->info.prop_info.prop_value));
		 XERR_OK_AB(stat);

		break;
     
     case E_JOB_UPDATE_TYPE_EVENT:

		 /* Check if the quota is reserved for this job. */
		 stat = IsQuotaReserved(p_cdl_job, &quota_is_reserved);
		 XERR_OK_AB(stat);

		 switch((int)p_update->info.event_info.event)
		 {
			case E_JOB_EVENT_ASSIGN_END:
				if ( quota_is_reserved == XTRUE )
				{
					stat = RCM_DB_PROVIDER_SetBool(
							p_job->db_handle,
							p_cdl_job->prog_handle,
							E_XCATALOG_PROP_IS_QUOTA_RESERVED,
							XTRUE);
					XERR_OK_AB(stat);
				}
				 break;

			case E_JOB_EVENT_RESOURCES_RELEASED_END:
				if ( quota_is_reserved == XFALSE)
				{
					stat = RCM_DB_PROVIDER_SetBool(
							p_job->db_handle,
							p_cdl_job->prog_handle,
							E_XCATALOG_PROP_IS_QUOTA_RESERVED,
							XFALSE);
					XERR_OK_AB(stat);
				}
				 break;

			default:
				break;
		 }	
		 break;

     case E_JOB_UPDATE_TYPE_JOB_UPDATE :
		 switch ((int)p_update->info.p_job_update->type)
		 {
			case E_RCM_JOB_UPDATE_ASSIGNMENT_PURPOSE:
				p_cdl_job->assign_purpose = p_update->info.p_job_update->specific_info.assign_purpose;
				break;

			default :
				XDEBUG_ERROR_1(0u, " Unexpected property", p_update->info.p_job_update->type);
				/* nothing to do */
				break;
		 } 

	default:
		XDEBUG_ERROR_1(0u, "Unexpected update type", p_update->type );
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
        if (p_priority_change) {
			*p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_GetProperty(
				_in_   RCM_JOB					*p_job,
				_in_   JOB_PROP_INFO			*p_prop_info,
				_out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value)
{
	XDEBUG_DEFINE_FUNC(CDL_GetProperty)
	XSTATUS		stat = X_OK;
	
	/* Assuming that CDL has only common cached properties. */
	XDEBUG_ASSERT(p_prop_info->propType == E_JOB_PROP_TYPE_INTERNAL);

	/* cached prop */
	stat = JOB_COMMON_GetCachedProperty(p_job, p_prop_info, p_prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_GetRequirement(
				_in_	RCM_JOB				*p_job,
				_out_	JR_REQUIREMENT_ID	*p_requirement_id)
{
	XDEBUG_DEFINE_FUNC(CDL_GetRequirement)
	
	/* Validation of p_job and set default value to p_requirement_id are FW tasks.
	See job_resources.c */
	
	CDL_JOB		*p_cdl_job = CDL_DOWNCAST(p_job);
	
	if ( (p_cdl_job->assign_purpose & F_RCM_ASSIGN_PURPOSE_DISK_RESERVATION) !=0 )
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_DISK_RESERVATION;
	}
	else if ( (p_cdl_job->assign_purpose & F_RCM_ASSIGN_PURPOSE_IP_DOWNLOAD) !=0 )
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_IP_DISK_RESERVATION;
	}
	else
	{
		XDEBUG_ERROR_1(0u, "unexpected assignment purpose type", p_cdl_job->assign_purpose);
		XDEBUG_ASSERT_ZERO("Unexpected assignment purpose type");
	}

	XDEBUG_LOW_REPORT_1(0u, "requirement id is %d", *p_requirement_id);
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_GetPOI(
	_in_	RCM_JOB			*p_job,
	_in_	POI_SET_TYPE	type,
	_out_	POI_SET			*p_poi_set)
{
	XDEBUG_DEFINE_FUNC(CDL_GetPOI)

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	rcm_un_used_var = (XULONG)type;

	p_poi_set->actual_pois_num = 0;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_GetAssociatedStorage(
				_in_   RCM_JOB			  *this,
                _out_  void				  *p_dest)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)this;

	/* CDL is on user quota */
	*(XQUOTA_ID*)p_dest = XQUOTA_ID_USER;
	
	return X_OK;
}
    
PRVFUNC XSTATUS CDL_GetDiskContentMoveState(
				_in_   RCM_JOB			  *p_job,
                _out_  void				  *p_dest)
{
    XSTATUS             stat = X_OK;
    XULONG	            prop_val;
	CDL_JOB				*p_cdl_job= CDL_DOWNCAST(p_job);
	
    XDEBUG_DEFINE_FUNC(CDL_GetDiskContentMoveState)

    /*initializing with the default value*/
    *(XCATALOG_CONTENT_MOVE_STATE*)p_dest = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;   

    XDEBUG_ASSERT(p_cdl_job->prog_handle != XPROGHANDLE_ILLEGAL);

    stat = RCM_DB_PROVIDER_GetNumber(p_job->db_handle, p_cdl_job->prog_handle,E_XCATALOG_PROP_CONTENT_MOVE_STATE, (XULONG *)&prop_val);
	XERR_OK_AB(stat);

    *(XCATALOG_CONTENT_MOVE_STATE*)p_dest = prop_val;

	XDEBUG_EXIT_POINT;
	return stat;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_FilterSortConfigAssignments(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                              num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num)
{
	XDEBUG_DEFINE_FUNC(CDL_FilterSortConfigAssignments)

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config;
	p_rcm_un_used_var = (char*)p_assign_options;

	XDEBUG_ASSERT(p_options_num);

	*p_options_num = num_of_assignments;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_StopCheckingConfiguration(
	_in_	RCM_JOB				*p_job,
	_in_    RM_CONFIG_STAT		*p_config_status,
	_out_	XBOOL				*p_stop_check)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config_status;

	*p_stop_check = XTRUE;

	return X_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CDL_PrintJob (_in_ RCM_JOB *this)
{
	XDEBUG_DEFINE_FUNC(CDL_PrintJob)

	XSTATUS			stat = X_OK;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	CDL_JOB			*p_cdl_job = (CDL_JOB*)this;
#endif
	XRCM_JOB_HANDLE	job_handle;

	stat = JOB_GetHandle(this, &job_handle);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_3(0u, "CDL job 0x%x, prog_id %d, prog_handle %d",
		job_handle, p_cdl_job->prog_id, p_cdl_job->prog_handle);
	
	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsQuotaReserved (
				_in_	CDL_JOB		*this,
				_out_   XBOOL		*p_is_reserved)
{
	XDEBUG_DEFINE_FUNC(IsQuotaReserved)

	XSTATUS								stat = X_OK;
	RCM_RESOURCE_IDENTIFIER				disk_identifier;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_disk;
	RCM_USE_ASSIGNMENT					*p_use;
		
	*p_is_reserved = XFALSE;

	disk_identifier.host_id = RCM_HOST_ID_ILLEGAL;
	disk_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	disk_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;

	stat = JOB_GetCurrentAssignment((RCM_JOB*)this, &assignment);
	XERR_OK_AB(stat);
	
	stat = RESOURCES_SET_FindResource(&assignment, &disk_identifier, &p_disk);
	XERR_OK_AB(stat);

	if ( p_disk != XNULL )
	{
		stat = RESOURCE_FindUse(p_disk, E_RCM_USE_TYPE_DISK_RESERVATION, &p_use);
		XERR_OK_AB(stat);

		if ( (p_use != XNULL) && (p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) )
		{
			*p_is_reserved = XTRUE;
		}
	}
	
	XDEBUG_EXIT_POINT;
	return stat;
}



