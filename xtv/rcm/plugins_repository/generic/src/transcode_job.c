/*****************************************************************************\
   Copyright (C) 2004  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

   The copyright of this document is vested in NDS Ltd. without whose prior
   written permission its contents must not be published,adapted
   or reproduced in any form or disclosed or issued to any third party.

   ===========================================================================
   \Implementation details: This file implements Transcoding Job Object.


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
#include "job.h"
#include "job_factory.h"
#include "transcode_job_private.h"
#include "transcode_job.h"
#include "mil_debug_api.h"
#include "mil_xtv_rcm_milestones.h"
#include "xtvser_common.h"
#include "xt_t048.h" /* For nullifying decoders */
#include "rcm_common.h"

/* xinfo is required for ctlg to compile */
#include "xinfo.h"
#include "ctlg.h"
#include "xutil_disk.h"
#include "rcm_proj_defs.h"
#include "rcm_proj_funcs.h"
#include "resource_uses.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "rcm_common.h"
#include "disk_resource_factory.h"
#include "xtvtypes.h"

/*****************************************************************************\
   \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("transcode_job.c", RCM);

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		* p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;
/*================================Virtual Functions Start ===========================================*/
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_Construct(_in_ RCM_JOB* p_job, _in_ RCM_JOB_PARAMS_HANDLE param_bag);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_Copy(_in_ RCM_JOB* p_job, _in_ RCM_JOB* p_other);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_SetToRefPoint(_in_ RCM_JOB* p_job, _in_ CONTEXT_REF_POINT ref_point);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_Update(_in_ RCM_JOB* p_job, _in_ JOB_UPDATE_INFO* p_update_info, _out_ JOB_PRIORITY_CHANGE* p_priority_change);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetProperty(_in_ RCM_JOB* p_job, _in_ JOB_PROP_INFO* p_prop_info, _out_ RCM_JOB_PROPERTY_VALUE* p_prop_val);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetAssociatedDestination(_in_ RCM_JOB* this, _out_ XLOCATOR* p_dest);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetAssociatedStorage(_in_ RCM_JOB* this, _out_ void* p_dest);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetEvent(_in_ RCM_JOB* this, _out_ XLOCATOR_EVENT* p_event, _out_ XBOOL* p_is_null);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_FilterSortAssignOptions(_in_ RCM_JOB*                          p_job,
                                                             _in_ JOB_CONFIGURATION_REQUIREMENT*    p_config,
                                                             _in_ int                               num_of_assignments,
                                                             _in_out_ RM_CONFIGURATION_ASSIGNMENT*  p_assign_options,
                                                             _out_ int*                             p_options_num);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_StopCheckingConfig(_in_ RCM_JOB* p_job, _in_ RM_CONFIG_STAT* p_config_status, _out_ XBOOL* p_stop_check);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetFrontendType(_in_ RCM_JOB* p_job, _out_ XFRONTEND_TYPE* p_frontend_type);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetDiskContentMoveState (_in_   RCM_JOB     *p_job,_out_  void        *p_dest);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetRequirementId(_in_ RCM_JOB* p_job, _out_ JR_REQUIREMENT_ID* p_requirement_id);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetInfo(_in_ RCM_JOB* this, _out_ RCM_JOB_INFO* p_jobInfo);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_PrintJob(_in_ RCM_JOB* this);
/*===========================================================================*/

/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetPoi(_in_ RCM_JOB* p_job, _in_ POI_SET_TYPE type, _out_ POI_SET* p_poi_set);
/*===========================================================================*/

/*===========================================================================*/


/*================================Virtual Functions End ===========================================*/
/*================================Private Functions Start ===========================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_CacheProperties(_in_ TRANSCODE_JOB* p_transcode_job, _in_ RCM_JOB_PARAMS_HANDLE param_bag);
/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_SetInternalProperty(_in_ RCM_JOB* p_job, _in_ JOB_PROP_INFO* p_prop_info, _in_ RCM_JOB_PROPERTY_VALUE* p_prop_val, _out_ JOB_PRIORITY_CHANGE* p_priority_change);
/*===========================================================================*/

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_HandleCatalogPropUpdate(_in_ RCM_JOB* p_job, _in_ int catalog_prop, _out_ JOB_PRIORITY_CHANGE* p_priority_change);
/*===========================================================================*/

PRVFUNC XPROGRAM_ID	TRANSCODE_JOB_INTL_GetProgId(_in_ RCM_JOB *p_job);
/*===========================================================================*/

PRVFUNC XSTATUS TRANSCODE_CastPropValue(_in_    RCM_JOB                 *p_job, _in_    JOB_PROP_INFO           *p_prop_info,_in_    RCM_JOB_PROPERTY_VALUE  *p_prop_val);
/*===========================================================================*/

PRVFUNC	XBOOL TRANSCODE_IsPropAffectPriority(_in_	int prop);
/*===========================================================================*/

PRVFUNC XSTATUS TRANSCODE_GetJobPriorityChange(_in_    RCM_JOB                 *p_job, _out_   JOB_PRIORITY_CHANGE     *p_priority_change);
/*===========================================================================*/

PRVFUNC XSTATUS TRANSCODE_UpdateInstanceIdInCurrentJobAssignment(_in_	RCM_JOB	*p_job,_in_    XQUOTA_ID target_quota);
/*===========================================================================*/

PRVFUNC XSTATUS TRANSCODE_IsQuotaReserved (_in_	TRANSCODE_JOB		*this,_out_   XBOOL		*p_is_reserved);
/*===========================================================================*/


/*===========================================================================*\
   \Description: Set Recording implemented functions in job virtual table.
\*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_JOB_InitVirtualTable(_out_ JOB_INTERFACE*    virtualTable)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_InitVirtualTable)

	XDEBUG_ASSERT(virtualTable);
	memset(virtualTable, 0, sizeof(*virtualTable));

	virtualTable->construct						= TRANSCODE_JOB_INTL_Construct;
	virtualTable->copy							= TRANSCODE_JOB_INTL_Copy;
	virtualTable->setToRefPoint					= TRANSCODE_JOB_INTL_SetToRefPoint;
	virtualTable->getInfo						= TRANSCODE_JOB_INTL_GetInfo;
	virtualTable->getProperty					= TRANSCODE_JOB_INTL_GetProperty;
	virtualTable->update						= TRANSCODE_JOB_INTL_Update;
	virtualTable->getAssociatedDest				= TRANSCODE_JOB_INTL_GetAssociatedDestination;
	virtualTable->getAssociatedStorage			= TRANSCODE_JOB_INTL_GetAssociatedStorage;
	virtualTable->getEvent						= TRANSCODE_JOB_INTL_GetEvent;
	virtualTable->filterSortConfigAssignments	= TRANSCODE_JOB_INTL_FilterSortAssignOptions;
	virtualTable->stopCheckingConfiguration		= TRANSCODE_JOB_INTL_StopCheckingConfig;
	virtualTable->getPOI						= TRANSCODE_JOB_INTL_GetPoi;
	virtualTable->getRequirementID				= TRANSCODE_JOB_INTL_GetRequirementId;
	virtualTable->printJob						= TRANSCODE_JOB_INTL_PrintJob;
	virtualTable->getFrontEndType				= TRANSCODE_JOB_INTL_GetFrontendType;
	virtualTable->getDiskContentMoveState		= TRANSCODE_JOB_INTL_GetDiskContentMoveState;


	return X_OK;
}

PUBFUNC XPROGHANDLE  TRANSCODE_JOB_GetProgHandle(_in_ RCM_JOB* p_job)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_GetProgHandle)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	propValue;
	JOB_PROP_INFO			internal_prop_info;
	XPROGHANDLE				prog_handle;

	internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* get cached program handle (cached to avoid search over the catalog) */
	internal_prop_info.prop = E_TRANSCODE_JOB_PROP_PROG_HANDLE;
	stat					= JOB_COMMON_GetCachedProperty(p_job, &internal_prop_info, &propValue);
	XERR_GO(stat == X_OK);

	prog_handle = (XPROGHANDLE) (propValue.value.ushortVal);

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		return XPROGHANDLE_ILLEGAL;
	}

	return prog_handle;
}

PUBFUNC XSTATUS TRANSCODE_JOB_GetCatalogProperty(
											_in_ XCATHANDLE db_handle,
											_in_ XPROGHANDLE progHandle,
											_in_ XCATALOG_PROP prop,
											_out_ RCM_JOB_PROPERTY_VALUE*    p_propVal)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_GetCatalogProperty)

	XUSHORT size = 0;
	XSTATUS		stat = X_OK;

	stat = RCM_DB_PROVIDER_GetPropertyInfo(db_handle, prop, &size, (XPROP_TYPE *) &(p_propVal->dataType));
	XERR_OK_AB(stat);

	switch (p_propVal->dataType)
	{
	case E_PROP_DATA_TYPE_ULONG:
		XDEBUG_HIGH_REPORT_0(0u, " ulong prop \n");
		stat = RCM_DB_PROVIDER_GetNumber(db_handle, progHandle, prop, &p_propVal->value.ulongVal);
		break;

	case E_PROP_DATA_TYPE_LONG:
		XDEBUG_HIGH_REPORT_0(0u, " long prop \n");
		stat = RCM_DB_PROVIDER_GetNumber(db_handle, progHandle, prop, (XULONG *) &p_propVal->value.longVal);
		break;

	case E_PROP_DATA_TYPE_USHORT:
		XDEBUG_HIGH_REPORT_0(0u, " ushort prop \n");
		stat = RCM_DB_PROVIDER_GetShort(db_handle, progHandle, prop, &p_propVal->value.ushortVal);
		break;

	case E_PROP_DATA_TYPE_SHORT:
		XDEBUG_HIGH_REPORT_0(0u, " short prop \n");
		stat = RCM_DB_PROVIDER_GetShort(db_handle, progHandle, prop, &p_propVal->value.shortVal);
		break;

	case E_PROP_DATA_TYPE_UCHAR:
	case E_PROP_DATA_TYPE_CHAR:
		/* if length of data is more than one byte it is XDATA type */
		if (size > 1)
		{
			XDEBUG_HIGH_REPORT_0(0u, " xdata prop \n");
			stat = RCM_DB_PROVIDER_GetBlob(db_handle, progHandle, prop, &p_propVal->value.dataVal);
		}
		else
		{
			if (p_propVal->dataType == E_PROP_DATA_TYPE_UCHAR)
			{
				XDEBUG_HIGH_REPORT_0(0u, " uchar prop \n");
				stat = RCM_DB_PROVIDER_GetU8(db_handle, progHandle, prop, &p_propVal->value.ucharVal);
			}
			else
			{
				XDEBUG_HIGH_REPORT_0(0u, " char prop \n");
				stat = RCM_DB_PROVIDER_GetI8(db_handle, progHandle, prop, &p_propVal->value.charVal);
			}
		}
		break;

	case E_PROP_DATA_TYPE_BOOL:
		XDEBUG_HIGH_REPORT_0(0u, " bool prop \n");
		stat = RCM_DB_PROVIDER_GetBool(db_handle, progHandle, prop, &p_propVal->value.boolVal);
		break;

	default:
		break;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*================================Virtual Functions Start ===========================================*/
PRVFUNC XSTATUS TRANSCODE_JOB_INTL_Construct(_in_ RCM_JOB*              p_job,
											 _in_ RCM_JOB_PARAMS_HANDLE param_bag)
{
	XDEBUG_DEFINE_FUNC(REC_CONSTRUCT)

	XSTATUS stat = X_OK;
	TRANSCODE_JOB			* p_transcode_job;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XPROGRAM_ID				prog_id;

	XDEBUG_ASSERT(p_job);

	/* Ensure that this is an Recording job */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB_TYPE job_type;

		if ((param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) && (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL))
		{
			stat = RCM_GetJobType(param_bag, &job_type);
			XERR_AB(job_type == E_RCM_JOB_TYPE_TRANSCODE);
		}
	}
#endif

	p_transcode_job = TRANSCODE_JOB_DOWNCAST(p_job);

	memset(p_transcode_job->cacheMemory, 0, sizeof(p_transcode_job->cacheMemory));

	/* any case fields setting */
	p_transcode_job->baseJob.props_cache.p_memory = p_transcode_job->cacheMemory;

	/* not default constructor */
	if ((param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) && (param_bag != RCM_JOB_PARAMS_CLONE_HANDLE))

	{
		prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

		stat = RCM_GetJobDbHandle (param_bag, &p_job->db_handle);
		XERR_OK_AB(stat);
		
		stat = RCM_GetJobProgId(param_bag, &prog_id);
		XERR_OK_AB(stat);

		XDEBUG_ASSERT(prog_id != XPROGRAM_ID_ILLEGAL);

		stat = RCM_DB_PROVIDER_GetEventHndlForEventId(	p_job->db_handle, prog_id, (XPROGHANDLE *) &prop_value.value.ushortVal);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "Caching prog_handle %u for prog_id %u", prop_value.value.ushortVal, prog_id);

		/* Setting the prog_handle of this job */
		p_transcode_job->prog_handle	= prop_value.value.ushortVal;
		prop_value.dataType				= E_PROP_DATA_TYPE_USHORT;
		prop_info.prop					= E_TRANSCODE_JOB_PROP_PROG_HANDLE;

		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		stat = TRANSCODE_JOB_INTL_CacheProperties(p_transcode_job, param_bag);
		XERR_OK_AB(stat);
	}

	/* Setting internal flags to XFALSE */

	prop_value.dataType			= E_PROP_DATA_TYPE_BOOL;
	prop_value.value.boolVal	= XFALSE;

	prop_info.prop	= E_TRANSCODE_JOB_PROP_INVISIBLE;
	stat			= JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_Copy(_in_ RCM_JOB*  p_job,
										_in_ RCM_JOB*  p_other)
{
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_other;

	return X_OK;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_SetToRefPoint(_in_ RCM_JOB*           p_job,
												 _in_ CONTEXT_REF_POINT ref_point)
{
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char *) p_job;

	return X_OK;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_Update(_in_ RCM_JOB*                 p_job,
										  _in_ JOB_UPDATE_INFO*         p_update_info,
										  _out_ JOB_PRIORITY_CHANGE*    p_priority_change)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_Update)

	XSTATUS stat = X_OK;
	JOB_PROP_INFO					prop_info;
	RCM_JOB_PROPERTY_VALUE			prop_value;
	RCM_JOB_UPDATE_SPECIFIC_INFO	* p_specific;
	RCM_RESOURCE_USES_ASSIGNMENT	requirement;
	RCM_RESOURCE_INSTANCE_ID		requiredDiskId;
	XRCM_JOB_HANDLE					job_handle;
	TRANSCODE_JOB					*p_transcode_job = TRANSCODE_JOB_DOWNCAST(p_job);
	XBOOL							quota_is_reserved = XFALSE;
	RCM_JOB_PROPERTY_VALUE			job_prop_val;
	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_update_info);

	if (p_priority_change)
	{
		*p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	}

	switch (p_update_info->type)
	{
	case E_JOB_UPDATE_TYPE_SET_PROPERTY:
		stat = TRANSCODE_JOB_INTL_SetInternalProperty(p_job, &p_update_info->info.prop_info.prop_info, &p_update_info->info.prop_info.prop_value, p_priority_change);
		XERR_OK_AB(stat);
		break;

	case E_JOB_UPDATE_TYPE_EVENT:

		/* Check if the quota is reserved for this job. */
		stat = TRANSCODE_IsQuotaReserved(p_transcode_job, &quota_is_reserved);
		XERR_OK_AB(stat);

		switch ((int) p_update_info->info.event_info.event)
		{
		case E_JOB_EVENT_ASSIGN_END:
            /*if the quota is reserved set the proerty, so that disk is reserved
            for the program until program exists*/
			if (quota_is_reserved == XTRUE)
			{
				stat = JOB_GetProp((RCM_JOB*)p_transcode_job, E_TRANSCODE_JOB_PROP_PROG_HANDLE, PROP_USE_ILLEGAL, &job_prop_val);

				stat = RCM_DB_PROVIDER_SetBool(
					p_job->db_handle,
					job_prop_val.value.ushortVal,
					E_XCATALOG_PROP_IS_QUOTA_RESERVED,
					XTRUE);
				XERR_OK_AB(stat);
			}
			break;

		case E_JOB_EVENT_RESOURCES_RELEASED_END:
/*it is not required to reset the property because once the disk is reserved
it is requried to be reserved until the program exists*/                
/*in some cases where the transcoding stops and then restarts need not reserve the
disk again so it is better not to reset the property*/
#if 0
			if (quota_is_reserved == XFALSE)
			{
				stat = RCM_DB_PROVIDER_GetBool(
					p_job->db_handle,
					p_transcode_job->prog_handle,
					E_XCATALOG_PROP_IS_QUOTA_RESERVED,
					XFALSE);
				XERR_OK_AB(stat);
			}
			break;
#endif            

		default:
			break;
		}
		break;

	case E_JOB_UPDATE_TYPE_JOB_UPDATE:
		p_specific = &p_update_info->info.p_job_update->specific_info;

		switch (p_update_info->info.p_job_update->type)
		{
		case E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED:
			stat = TRANSCODE_JOB_INTL_HandleCatalogPropUpdate(p_job, p_specific->xcatalog_prop, p_priority_change);
			XERR_OK_AB(stat);

			break;

		case E_RCM_JOB_UPDATE_TYPE_INTERNAL:
			/* updating internally a catalog property can be done only from
			                                          simulation enviornment and on cached prop only! */
			prop_info.propType			= E_JOB_PROP_TYPE_INTERNAL;
			prop_info.prop				= p_specific->internal_update.internal_prop;
			prop_info.propItemHandle	= PROP_USE_ILLEGAL;
			prop_value					= p_specific->internal_update.value;
			stat						= TRANSCODE_JOB_INTL_SetInternalProperty(p_job, &prop_info, &prop_value, p_priority_change);
			XERR_OK_AB(stat);

			break;

		case E_RCM_JOB_UPDATE_REQUIRED_RESOURCE:
			/* updating the job's requirements with a specific disk-instance id,
			                                 according to the quota-part-handle required by the client */
			stat = DF_GetDiskInstanceIdByQuotaPart(p_specific->quota_part_handle, &requiredDiskId);

			if (stat == X_OK)
			{
				requirement.resource_identifier.resource_type	= F_RCM_RESOURCE_TYPE_DISK;
				requirement.resource_identifier.host_id			= RCM_SINGLE_HOST;
				requirement.resource_identifier.instance_id		= requiredDiskId;

				requirement.num_uses									= 2;
				requirement.use_assignments[0].resource_use.use_type	= E_RCM_USE_TYPE_DISK_SPACE;
				requirement.use_assignments[1].resource_use.use_type	= E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;

				/* set request for specific instance */
				stat = JOB_SetInstanceRequirement(p_job, &requirement, XTRUE);
				XERR_OK_AB(stat);

				stat = JOB_GetHandle(p_job, &job_handle);
				XERR_OK_AB(stat);
				XDEBUG_LOW_REPORT_2(0u, "job 0x%x requires a specific disk-instance %d", job_handle, requiredDiskId);
			}
			else
			{
				XDEBUG_HIGH_REPORT_1(0u, "JOB_UPDATE_REQUIRED_RESOURCE: no disk instance found for the required quota-part-handle 0x%x\n", p_specific->quota_part_handle);
			}
			break;

		default:
			break;
		}
		break;

	default:
		XDEBUG_ASSERT_ZERO("unexpected");
		return X_ERROR;
	}

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		if (p_priority_change)
		{
			*p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
		}
	}

	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetProperty(_in_ RCM_JOB*                    p_job,
											   _in_ JOB_PROP_INFO*              p_prop_info,
											   _out_ RCM_JOB_PROPERTY_VALUE*    p_prop_val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_GetProperty)

	XSTATUS stat = X_OK;
	XPROGHANDLE prog_handle;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_prop_info->propType == E_JOB_PROP_TYPE_INTERNAL);
	XDEBUG_ASSERT(p_prop_info->prop >= 0);
	XDEBUG_ASSERT(p_prop_info->prop < p_job->p_factory->props_table.table_size);
	XDEBUG_ASSERT(p_prop_val);
    /*for non cached properties*/
	if (p_job->p_factory->props_table.table[p_prop_info->prop].cache_offset == ILLEGAL_CACHE_OFFSET)
	{
		prog_handle = TRANSCODE_JOB_GetProgHandle(p_job);
		XDEBUG_ASSERT(prog_handle != XPROGHANDLE_ILLEGAL);

		stat = TRANSCODE_JOB_GetCatalogProperty(p_job->db_handle, prog_handle, p_job->p_factory->props_table.table[p_prop_info->prop].external_prop, p_prop_val);
		XERR_OK_AB(stat);
	}
	else
	{
		/* cached prop */
		stat = JOB_COMMON_GetCachedProperty(p_job, p_prop_info, p_prop_val);
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetAssociatedDestination(_in_ RCM_JOB*     this,
															_out_ XLOCATOR*   p_dest)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_GetAssociatedDestination)

	XSTATUS stat = X_OK;

	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) this;
	p_rcm_un_used_var	= (char *) p_dest;



	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetAssociatedStorage(_in_ RCM_JOB*  this,
														_out_ void*    p_dest)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_GetAssociatedStorage)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE prop_val;

	stat					= JOB_GetProp(this, E_TRANSCODE_JOB_QUOTA_ID, PROP_USE_ILLEGAL, &prop_val);
	*(XQUOTA_ID *) p_dest	= prop_val.value.ulongVal;
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetEvent(_in_ RCM_JOB*           this,
											_out_ XLOCATOR_EVENT*   p_event,
											_out_ XBOOL*            p_is_null)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_GetAssociatedDestination)

	XSTATUS stat = X_OK;
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) this;
	p_rcm_un_used_var	= (char *) p_event;
	p_rcm_un_used_var	= (char *) p_is_null;


	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_FilterSortAssignOptions(_in_ RCM_JOB*                          p_job,
														   _in_ JOB_CONFIGURATION_REQUIREMENT*    p_config,
														   _in_ int num_of_assignments,
														   _in_out_ RM_CONFIGURATION_ASSIGNMENT*  p_assign_options,
														   _out_ int*                             p_options_num)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_FilterSortAssignOptions)

	XDEBUG_ASSERT(p_options_num);

	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_config;
	p_rcm_un_used_var	= (char *) p_assign_options;

	*p_options_num = num_of_assignments;

	return X_OK;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_StopCheckingConfig(_in_ RCM_JOB*           p_job,
													  _in_ RM_CONFIG_STAT*    p_config_status,
													  _out_ XBOOL*            p_stop_check)
{
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_config_status;

	*p_stop_check = XTRUE;

	return X_OK;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetFrontendType(_in_ RCM_JOB*           p_job,
												   _out_ XFRONTEND_TYPE*   p_frontend_type)
{
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_frontend_type;

	return X_OK;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetDiskContentMoveState(_in_ RCM_JOB     *p_job,
														   _out_ void        *p_dest)
{
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_dest;

	return X_OK;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetRequirementId(_in_ RCM_JOB*              p_job,
													_out_ JR_REQUIREMENT_ID*   p_requirement_id)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_GetRequirementId)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO			prop_info;
	XBOOL					bool_val;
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

	/* If an instruction to remove this recording from the catalog or to make
	             it ghost has been sent the requirement of the job should be empty.*/
	stat = JOB_GetPropBool(p_job, E_TRANSCODE_JOB_PROP_INVISIBLE, PROP_USE_ILLEGAL, &bool_val);
	XERR_OK_AB(stat);

	if (bool_val == XTRUE)
	{
		XDEBUG_LOW_REPORT_1(0u, "Job 0x%x is invisible.", job_handle);
		return stat;
	}

	/* Check the transcode status, we use the internal transcode status to be most updated
	             with PSC. */
	prop_info.prop	= E_TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS;
	stat			= JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	switch (prop_value.value.ushortVal)
    {        
        case E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE:/*not required disk OC, comment on this?*/
        case E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE:
        case E_XTRANSCODE_BOOKING_STATUS_TRANSCODING:
        case E_XTRANSCODE_BOOKING_STATUS_SUSPENDED:
             /*decoder + disk reservation + disk open credit space*/
        	*p_requirement_id = E_JR_REQUIREMENT_ID_DECODER_DISK_RESERVE_OC;

        	break;
        case E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE:
        case E_XTRANSCODE_BOOKING_STATUS_ENDED:
            /*disk reservation only*/        
        	*p_requirement_id = E_JR_REQUIREMENT_ID_DISK_RESERVATION;
        	break;

        default:
        	XDEBUG_LOW_REPORT_2(0u, "Job 0x%x with unknown internal state %d ", job_handle, prop_value.value.ushortVal);
        	break;
    }

	XDEBUG_LOW_REPORT_3(0u, "Job 0x%x, Internal state is %d JR_REQ_ID is %d ", job_handle, prop_value.value.ushortVal, *p_requirement_id);

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
	}

	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_GetInfo(_in_ RCM_JOB*        this,
										   _out_ RCM_JOB_INFO*  p_jobInfo)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_GetInfo)

	XSTATUS stat = X_OK;

	/* transcoding specific info */
	p_jobInfo->specific_info.transcode_info.prog_id = TRANSCODE_JOB_INTL_GetProgId(this);
	XDEBUG_HIGH_REPORT_1(0u, "prog id %d \n", p_jobInfo->specific_info.transcode_info.prog_id);

	/* common job info */
	stat = JOB_COMMON_GetInfo(this, p_jobInfo);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_PrintJob(_in_ RCM_JOB*  this)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char *) this;

	return X_OK;
}

PRVFUNC XSTATUS   TRANSCODE_JOB_INTL_GetPoi(_in_ RCM_JOB* p_job, _in_ POI_SET_TYPE type, _out_ POI_SET* p_poi_set)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_job;
	p_rcm_un_used_var	= (char *) p_poi_set;
	p_rcm_un_used_var	= (char *) type;

	p_poi_set->actual_pois_num = 0;

	return X_OK;
}

/*================================Virtual Functions End ===========================================*/

/*================================Private Functions Start ===========================================*/

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_CacheProperties(_in_ TRANSCODE_JOB*        p_transcode_job,
												   _in_ RCM_JOB_PARAMS_HANDLE param_bag)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_CacheProperties)

	XPROGHANDLE progHandle;
	int						prop;
	RCM_JOB_PROPERTY_VALUE	propVal;
	JOB_PROP_INFO			internal_prop_info;
	JOB_PROP_DESC			* properties;
	RCM_JOB					* p_job;
	XSTATUS					stat = X_OK;
	int						internal_size;
	int						external_size;
	XPROGRAM_ID				prog_id;
	RCM_JOB_TYPE			job_type;

	p_job = JOB_UPCAST(p_transcode_job);

	properties = p_job->p_factory->props_table.table;

	/* used to update job resources about the cached values */
	internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);

	stat = RCM_GetJobType(param_bag, &job_type);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_TRANSCODE);

	stat = RCM_GetJobProgId(param_bag, &prog_id);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1(0u, "prog id %d", prog_id);

	propVal.dataType		= E_PROP_DATA_TYPE_ULONG;
	propVal.value.ulongVal	= prog_id;
	internal_prop_info.prop = E_TRANSCODE_JOB_PROP_PROG_ID;
	stat					= JOB_COMMON_SetCachedProperty(p_job, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);

	/* in order to get the program handle all we need is the prog_id
	     to be already cached */
	progHandle = TRANSCODE_JOB_GetProgHandle(p_job);
	XDEBUG_ASSERT(progHandle != XPROGHANDLE_ILLEGAL);

	/* now go over all the cached properties, retrieve the external ones and set default values
	 * for the internal ones */
	for (prop = 0; prop < p_job->p_factory->props_table.table_size; ++prop)
	{
		if ((properties[prop].external_prop != E_XCATALOG_PROP_UNDEF) && (properties[prop].cache_offset != ILLEGAL_CACHE_OFFSET))
		{
			XDEBUG_ASSERT(properties[prop].num_uses == SINGLE_PROP_USE);

			stat = TRANSCODE_JOB_GetCatalogProperty(p_job->db_handle, progHandle, properties[prop].external_prop, &propVal);
			XERR_OK_AB(stat);

			stat = JOB_COMMON_SizeOfType(propVal.dataType, &external_size);
			XERR_OK_AB(stat);

			stat = JOB_COMMON_SizeOfType(properties[prop].prop_type, &internal_size);
			XERR_OK_AB(stat);

			XDEBUG_ASSERT(external_size == internal_size);

			internal_prop_info.prop = prop;
			stat = JOB_COMMON_SetCachedProperty(p_job, &internal_prop_info, &propVal);
			XERR_OK_AB(stat);
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_SetInternalProperty(_in_ RCM_JOB*                 p_job,
													   _in_ JOB_PROP_INFO*           p_prop_info,
													   _in_ RCM_JOB_PROPERTY_VALUE*  p_prop_val,
													   _out_ JOB_PRIORITY_CHANGE*    p_priority_change)
{
	XDEBUG_DEFINE_FUNC(SetInternalProperty)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_prop_info->propType == E_JOB_PROP_TYPE_INTERNAL);
	XDEBUG_ASSERT(p_prop_val);

	/* internal numeral properties are set by the setPropNumber with ulong value,
	 * make sure the correct value is used */
	TRANSCODE_CastPropValue(p_job, p_prop_info, p_prop_val);


	stat = JOB_COMMON_SetCachedProperty(p_job, p_prop_info, p_prop_val);
	XERR_OK_AB(stat);

	/* if priority effect is needed */
	if (p_priority_change)
	{
		/* init value */
		*p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;

		/* he updated property may effect the priority */
		if (TRANSCODE_IsPropAffectPriority(p_prop_info->prop))
		{
			stat = TRANSCODE_GetJobPriorityChange(p_job,
												  p_priority_change);
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS TRANSCODE_JOB_INTL_HandleCatalogPropUpdate(_in_ RCM_JOB*                 p_job,
														   _in_ int catalog_prop,
														   _out_ JOB_PRIORITY_CHANGE*    p_priority_change)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_HandleCatalogPropUpdate)

	XSTATUS stat = X_OK;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	int						internal_prop;
	JOB_PRIORITY_CHANGE		change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	XPROGHANDLE				prog_handle;
	JR_REQUIREMENT_ID		new_req_id;
	XBOOL					req_change = XFALSE;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_HANDLE			job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_GO(stat);
#endif

	prog_handle = TRANSCODE_JOB_GetProgHandle(p_job);
	XDEBUG_ASSERT(prog_handle != XPROGHANDLE_ILLEGAL);

	stat = JOB_FACTORY_ConvertToInternalProp(p_job->p_factory, catalog_prop, &internal_prop);
	XERR_OK_AB(stat);

	if ((internal_prop != PROP_ID_ILLEGAL) && (p_job->p_factory->props_table.table[internal_prop].cache_offset != ILLEGAL_CACHE_OFFSET))
	{
		/* if a valid and cached prop */
		if (p_job->p_factory->props_table.table[internal_prop].prop_type == E_PROP_DATA_TYPE_XDATA)
		{
			change = E_JOB_PRIORTY_EFFECT_UNKNOWN;

			prop_info.propType	= E_JOB_PROP_TYPE_INTERNAL;
			prop_info.prop		= internal_prop;
			prop_value.dataType = E_PROP_DATA_TYPE_XDATA;
			stat				= JOB_COMMON_GetXdataPropertyInfo(p_job, &prop_info, &prop_value.value.dataVal);
			XERR_OK_AB(stat);
		}
		else
		{
			stat = TRANSCODE_JOB_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
			XERR_OK_AB(stat);


			/* Set the requiremnt before the change of property since
			                       SetInternalProperty may change 'in' params */
			if ((internal_prop == E_TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS) && (prop_value.value.ushortVal > E_XTRANSCODE_BOOKING_STATUS_TRANSCODING))
			{
				req_change = XTRUE;
			}

			prop_info.propType			= E_JOB_PROP_TYPE_INTERNAL;
			prop_info.prop				= internal_prop;
			prop_info.propItemHandle	= PROP_USE_ILLEGAL;

			stat = TRANSCODE_JOB_INTL_SetInternalProperty(p_job, &prop_info, &prop_value, &change);
			XERR_OK_AB(stat);

			if (req_change)
			{
				/* Update the requirement according the needed requirement right now. */
				stat = TRANSCODE_JOB_INTL_GetRequirementId(p_job, &new_req_id);
				XERR_OK_AB(stat);

				stat = JOB_SetRequirementId(p_job, new_req_id);
				XERR_OK_AB(stat);
			}
		}

		if (p_priority_change)
		{
			*p_priority_change = change;
		}
	}

	switch (catalog_prop)
	{
	case E_XCATALOG_PROP_IS_DELETED:
		stat = TRANSCODE_JOB_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
		XERR_OK_AB(stat);

		if (prop_value.value.boolVal == XTRUE)
		{
			/* Set the property of the job so RCM will know how to treat this job
			                    until it will be removed from catalog.*/
			stat = JOB_SetPropBool(p_job, E_TRANSCODE_JOB_PROP_INVISIBLE, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
		}
		break;

	case E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS:
		stat = TRANSCODE_JOB_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
		XERR_OK_AB(stat);
		if (prop_value.value.ushortVal != E_XTRANSCODE_BOOKING_STATUS_ILLEGAL)
		{
			/* If the transcode status of this job has been changed to a valid
			                                         value and it is not a "to be deleted" job then this job is no
			                                         longer invisible and should participate in conflicts etc. */
			stat = JOB_SetPropBool(p_job, E_TRANSCODE_JOB_PROP_INVISIBLE, PROP_USE_ILLEGAL, XFALSE);
			XERR_OK_AB(stat);
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x no longer invisible", job_handle);
		}
		break;

	case E_XCATALOG_PROP_DISK_QUOTA_ID:
		stat = TRANSCODE_JOB_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
		XERR_OK_AB(stat);
		XDEBUG_LOW_REPORT_2(0u, "Job 0x%x new quota Id is %d", job_handle, prop_value.value.ulongVal);

		/* If XQUOTA_USER_ID is updated then RCM might need to update the assigned instance id.*/
		if (prop_value.value.ulongVal == XQUOTA_ID_USER)
		{
			stat = TRANSCODE_UpdateInstanceIdInCurrentJobAssignment(p_job, prop_value.value.ulongVal);
			XERR_OK_AB(stat);
		}

		break;

	default:
		break;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XPROGRAM_ID TRANSCODE_JOB_INTL_GetProgId(_in_ RCM_JOB*  p_job)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_JOB_INTL_GetProgId)

	XSTATUS stat = X_OK;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;

	prop_info.propType	= E_JOB_PROP_TYPE_INTERNAL;
	prop_info.prop		= E_TRANSCODE_JOB_PROP_PROG_ID;

	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		return XPROGRAM_ID_ILLEGAL;
	}

	return prop_value.value.ulongVal;
}

/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_CastPropValue(
	_in_ RCM_JOB                 *p_job,
	_in_ JOB_PROP_INFO           *p_prop_info,
	_in_ RCM_JOB_PROPERTY_VALUE  *p_prop_val)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_CastPropValue)

	JOB_PROP_DESC * p_prop_desc = XNULL;
	XULONG ulongVal;

	ulongVal	= p_prop_val->value.ulongVal;
	p_prop_desc = &p_job->p_factory->props_table.table[p_prop_info->prop];

	switch (p_prop_desc->prop_type)
	{
	case E_PROP_DATA_TYPE_USHORT:
		p_prop_val->value.ushortVal = (XUSHORT) ulongVal;
		break;
	case E_PROP_DATA_TYPE_SHORT:
		p_prop_val->value.shortVal = (XSHORT) ulongVal;
		break;
	default:
		break;
	}

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XBOOL TRANSCODE_IsPropAffectPriority(_in_ int prop)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_IsPropAffectPriority)

	switch (prop)
	{
	case E_TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS:

		return XTRUE;
	}

	return XFALSE;
}


PRVFUNC XSTATUS TRANSCODE_GetJobPriorityChange(
	_in_ RCM_JOB                 *p_job,
	_out_ JOB_PRIORITY_CHANGE     *p_priority_change)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_GetJobPriorityChange)

	XSTATUS stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;

	/* init value */
	*p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;


	stat = JOB_GetProp(p_job, E_TRANSCODE_JOB_PROP_INTERNAL_TRANSCODE_STATUS,
					   PROP_USE_ILLEGAL, &prop_value);
	XERR_OK_AB(stat);
	/*need to check whether to use suspended state below or not*/
	if (prop_value.value.ushortVal >= E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE &&
		prop_value.value.ushortVal <= E_XTRANSCODE_BOOKING_STATUS_TRANSCODING)
	{
		/* Jobs in active internal record state are interesting */
		*p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS TRANSCODE_UpdateInstanceIdInCurrentJobAssignment(
	_in_ RCM_JOB                         *p_job,
	_in_ XQUOTA_ID target_quota)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_UpdateInstanceIdInCurrentJobAssignment)

	XSTATUS stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	current_assignment_set;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_RESOURCE_INSTANCE_ID			target_instance_id;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	XRCM_JOB_HANDLE						job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	new_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO			info;
	XQUOTA_ID							quota_id = XQUOTA_ID_ILLEGAL;

	/* Find the disk-instance assigned to the job */
	stat = JOB_GetCurrentAssignment(p_job, &current_assignment_set);
	XERR_AB(stat == X_OK);

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	resource_id.host_id			= RCM_SINGLE_HOST;
	resource_id.instance_id		= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resource_id.resource_type	= F_RCM_RESOURCE_TYPE_DISK;
	stat						= RESOURCES_SET_FindResource(&current_assignment_set, &resource_id, &p_resource);
	XERR_OK_AB(stat);
	if (p_resource != XNULL)
	{
		/* Check that current quota is NETWORK */
		stat = DF_GetInstanceQuotaId(p_resource->resource_identifier.instance_id, &quota_id);
		XERR_OK_AB(stat);

		if (quota_id == XQUOTA_ID_NETWORK)
		{
			XDEBUG_LOW_REPORT_1(0u, "Before update resource instance id for job 0x%x", job_handle);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			RESOURCES_SET_Print(&current_assignment_set);
#endif

			/* Find the disk-instance of the user-quota on the job's physical disk */
			stat = DF_GetInstanceOnSameDisk(p_resource->resource_identifier.instance_id, target_quota, &target_instance_id);
			XERR_OK_AB(stat);

			p_resource->resource_identifier.instance_id = target_instance_id;
			/* set request for specific instance, after this function the new instace will be in required state */
			stat = JOB_SetInstanceRequirement(p_job, p_resource, XTRUE);
			XERR_OK_AB(stat);

			/*Assign resource again */
			RCM_AssignJobResources(job_handle, &new_assignment, &result, &info);
			XERR_OK_AB(stat);

			XDEBUG_LOW_REPORT_1(0u, "After update resource instance id for job 0x%x", job_handle);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			RESOURCES_SET_Print(&new_assignment);
#endif
		}
		else
		{
			XDEBUG_LOW_REPORT_2(0u, "Current quota of job 0x%x is %d", job_handle, quota_id);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u, "First time of setting quota id %d for job 0x%x, has no disk assignment", target_quota, job_handle);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TRANSCODE_IsQuotaReserved(
	_in_ TRANSCODE_JOB           *this,
	_out_ XBOOL           *p_is_reserved)
{
	XDEBUG_DEFINE_FUNC(TRANSCODE_IsQuotaReserved)

	XSTATUS stat = X_OK;
	RCM_RESOURCE_IDENTIFIER				disk_identifier;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_disk;
	RCM_USE_ASSIGNMENT					*p_use;

	*p_is_reserved = XFALSE;

	disk_identifier.host_id			= RCM_HOST_ID_ILLEGAL;
	disk_identifier.instance_id		= RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	disk_identifier.resource_type	= F_RCM_RESOURCE_TYPE_DISK;

	stat = JOB_GetCurrentAssignment((RCM_JOB *) this, &assignment);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_FindResource(&assignment, &disk_identifier, &p_disk);
	XERR_OK_AB(stat);

	if (p_disk != XNULL)
	{
		stat = RESOURCE_FindUse(p_disk, E_RCM_USE_TYPE_DISK_RESERVATION, &p_use);
		XERR_OK_AB(stat);
        /*checking the job has disk reservation in the assigned state*/
		if ((p_use != XNULL) && (p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED))
		{
			*p_is_reserved = XTRUE;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*================================Private Functions End ===========================================*/
