/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Project specific file for registering plugins and 
  cutomizing projects with project specific behavior

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/


/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "observed_container.h"
#include "xtv1_037.h"
#include "rcm_cfg.h"
#include "job_factory.h"
#include "plugin_factories.h"
#include "assigner.h"
#include "resource_factory.h"
#include "tuner_resource_factory.h"
#include "disk_resource_factory.h"
#include "disk_resource_instance.h"
#include "assignment_policy.h"
#include "cdl_private.h"
#include "ip_resource_factory.h"
#include "xt_t048.h"
#include "fw_configurator_funcs.h"
#include "plg_configurator_funcs.h"
#include "disk_imm_conf.h"
#include "x37_psched.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("configurator.c", RCM)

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
PRVFUNC XSTATUS CONFIG_IsConfTypeValid(_in_		XRCM_CONFLICT_TYPE	conflict_type,
									   _in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfStrategyValid(_in_		XRCM_STRATEGY_VAL	strategy,
										   _in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfProgramIdValid(_in_	XPROGRAM_ID			program_id,
										   _in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfLiveSourceValid(_in_	XLOCATOR			*p_source,
											 _in_	CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfLiveDestValid(_in_		XLOCATOR			*p_dest,
										   _in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfLiveStrategyValid(_in_		XULONG				live_strategy,
											   _in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfLivePriorityValid(_in_		E_JOB_PRIORITY	priority,
											   _in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfLiveTunerValid(_in_		int					specific_physical_tuner,
											_in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfQuotaIdValid(_in_		XQUOTA_ID			quota_id,
										  _in_		CONFLICT_INFO	*p_info);
PRVFUNC XSTATUS CONFIG_IsConfInfoComplete(_in_		CONFLICT_INFO	*p_info);

PRVFUNC XSTATUS CONFIG_GetMemBuffer(_out_ void	**p_buffer,
									_out_ int	*p_size);

PRVFUNC XSTATUS CheckTunerImmediate(_in_ XRCM_CONFLICT_TYPE conflict_type);

PRVFUNC	XSTATUS	CONFIG_GetDiskAssignmentStrategy(
					_in_		XRCM_JOB_HANDLE				job_handle, 
					_in_		RCM_USE_TYPE				use_type,
					_out_		DISK_ASSIGNMENT_STRATEGY	*p_assignment_strategy);

PRVFUNC XSTATUS CONFIG_GetDiskImmediateResolutionStrategy(
					_out_		E_DISK_IMM_RESOLUTION_STRATEGY	*p_resolution_strategy);
PRVFUNC XSTATUS CONFIG_GetLocatorStatus(_in_	XLOCATOR	*locator,
										_out_	LOCATOR_STATUS		*p_status);


PRVFUNC XSTATUS CONFIG_GetObcDescriptionTable(
	_out_ OBC_DESCRIPTION	**p_table_ref,
	_out_ XULONG			*p_table_size);

PRVFUNC XBOOL CONFIG_IsViewTypeRelevant(_in_ RCM_VIEW_ID view_id);


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*\
	\Description: Configuration of the RCM components (jobs, views etc)
				  Specific for each project.
\*===========================================================================*/

PUBFUNC XSTATUS CONFIGURATOR_Init(void)
{
	XDEBUG_DEFINE_FUNC(CONFIGURATOR_Init)

	XSTATUS								stat;
	int									i = 0;
	int									j = 0;
	RCM_JOB_FACTORY						*p_jobFactory = XNULL;
	RESOURCE_FACTORY					*p_resource_factory;
	RCM_RESOURCE_USES_ASSIGNMENT		resources[MAX_RESOURCE_INSTANCES];
	CONFLICT_FACTORY					*p_conflict_factory;
	XUSHORT								numQuotaParts = 0;
	XQUOTA_PART_HANDLE					quotaPartHandle;

	XDEBUG_LOW_REPORT_0(0u, "IQ2");

	/**** add the required job types ****/

	REC_FACTORY_CreateFactory(&p_jobFactory);
	RCM_CFG_AddJobType (p_jobFactory);

    LIVE_FACTORY_CreateFactory(&p_jobFactory);
	RCM_CFG_AddJobType(p_jobFactory);

    RB_FACTORY_CreateFactory(&p_jobFactory);
    RCM_CFG_AddJobType(p_jobFactory);

	DA_FACTORY_CreateFactory(&p_jobFactory);
    RCM_CFG_AddJobType(p_jobFactory);

	STREAMING_JOB_FACTORY_CreateFactory(&p_jobFactory);
	RCM_CFG_AddJobType(p_jobFactory);

#ifdef XTVSER_FEATURE_PDL
	CDL_FACTORY_CreateFactory(&p_jobFactory);
    RCM_CFG_AddJobType(p_jobFactory);
#endif /* XTVSER_FEATURE_PDL */

	/**** add the required resource types ****/
	/*Initiate tuner factory */
	TF_Init();
	stat = TF_GetFactory( &p_resource_factory );
	XERR_GO(stat==0);
	stat = RCM_CFG_AddResourceFactory( p_resource_factory );

	/* create tuners instances and add them to tuner_factory */
	for ( i = 0; i < MAX_TUNERS; ++i)
	{
		resources[i].resource_identifier.host_id = RCM_SINGLE_HOST;
		/*First tuner id will be 1 */
		resources[i].resource_identifier.instance_id = i+1;
		resources[i].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
		stat = RCM_CFG_AddResourceInstance(&resources[i]);
		XERR_AB(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u, "Init tuner instance number %d\n",i);
	}

	/*Initiate disk factory */
	DF_Init();
	stat = DF_GetFactory( &p_resource_factory );
	XERR_AB(stat == X_OK);
	stat = RCM_CFG_AddResourceFactory( p_resource_factory );
	XERR_AB(stat == X_OK);

	/* Create disk instance per each qouta-part, and add them to disk_factory */
	numQuotaParts = 1; /* by default - at least one part should exist */
	/* start with NETWORK quota */
	stat = XQUOTA_GetNumOfParts(XQUOTA_ID_NETWORK, &numQuotaParts);
	for (i = 0; i < numQuotaParts; ++i) 
	{
		stat = XQUOTA_GetPartHandleFromIndex(XQUOTA_ID_NETWORK, i, &quotaPartHandle);
		XERR_AB(stat == X_OK);
		resources[i].resource_identifier.host_id = RCM_SINGLE_HOST; 
		resources[i].resource_identifier.instance_id = quotaPartHandle;
		resources[i].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
		stat = RCM_CFG_AddResourceInstance(&resources[i]);
	}
	/* now, USER quota */
	stat = XQUOTA_GetNumOfParts(XQUOTA_ID_USER, &numQuotaParts);
	for (j = 0; j < numQuotaParts; ++j) 
	{
		stat = XQUOTA_GetPartHandleFromIndex(XQUOTA_ID_USER, j, &quotaPartHandle);
		XERR_AB(stat == X_OK);
		resources[i+j].resource_identifier.host_id = RCM_SINGLE_HOST; 
		resources[i+j].resource_identifier.instance_id = quotaPartHandle;
		resources[i+j].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
		stat = RCM_CFG_AddResourceInstance(&resources[i+j]);
	}


#ifdef XTVSER_FEATURE_PDL
	/*Initiate ip factory */
	IP_Init();
	stat = IP_GetFactory( &p_resource_factory );
	XERR_AB(stat == X_OK);
	stat = RCM_CFG_AddResourceFactory( p_resource_factory );
	XERR_AB(stat == X_OK);

	/* Create ip instance and add it to ip_factory */
	/* for single ip. */
	resources[0].resource_identifier.host_id = RCM_SINGLE_HOST;
	resources[0].resource_identifier.instance_id = RCM_SINGLE_INSTANCE_ID;
	resources[0].resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_IP;
	stat = RCM_CFG_AddResourceInstance(&resources[0]);
	XERR_AB(stat == X_OK);
#endif /* PDL feature */

	/* Add Disk Immediate Conflict Factory */
	DISK_IMM_FACTORY_GetFactory(&p_conflict_factory);
	stat = RCM_CFG_AddConflictType(p_conflict_factory);
	XDEBUG_HIGH_REPORT_1(0u, "Adding disk immediate factory 0x%x", p_conflict_factory);
	XERR_AB(stat == X_OK);

    /* Add Disk Save Conflict Factory */
    DISK_SAVE_FACTORY_GetFactory(&p_conflict_factory);
	stat = RCM_CFG_AddConflictType(p_conflict_factory);
    XDEBUG_HIGH_REPORT_1(0u, "Adding disk save factory 0x%x", p_conflict_factory);
	XERR_AB(stat == X_OK);

	/* Add Tuner Immediate Conflict Factory */
	TUNER_IMM_FACTORY_GetFactory(&p_conflict_factory);
	stat = RCM_CFG_AddConflictType(p_conflict_factory);
	XDEBUG_HIGH_REPORT_1(0u, "Adding tuner immediate factory 0x%x", p_conflict_factory);
	XERR_AB(stat == X_OK);

    /* Add Tuner Booking Conflict Factory. Setting the limitation on the number
	of conflicts to the maximum available since it dictated from the maximal 
	number of destinations (2 in this project) */
    stat = TUNER_BOOK_FACTORY_GetFactory(2, 
		&p_conflict_factory);
	XERR_OK_AB(stat);

	stat = RCM_CFG_AddConflictType(p_conflict_factory);
	XDEBUG_HIGH_REPORT_1(0u, "Adding tuner booking factory 0x%x", p_conflict_factory);
	XERR_AB(stat == X_OK);

	/* Add Reminder Booking Conflict Factory */
	REMINDER_BOOK_FACTORY_GetFactory(&p_conflict_factory);
	stat = RCM_CFG_AddConflictType(p_conflict_factory);
	XDEBUG_HIGH_REPORT_1(0u, "Adding reminder booking factory 0x%x", p_conflict_factory);
	XERR_AB(stat == X_OK);

	/* Add Disk Booking Conflict Factory */
	DISK_BOOK_FACTORY_GetFactory(&p_conflict_factory);
	stat = RCM_CFG_AddConflictType(p_conflict_factory);
	XDEBUG_HIGH_REPORT_1(0u, "Adding disk booking factory 0x%x", p_conflict_factory);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS PLG_CFG_FUNCS_Get(_out_ PLG_CONFIG_FUNCS **p_funcs_addr)
{
	XDEBUG_DEFINE_FUNC(PLG_CFG_FUNCS_Get)
	
	static int initializer = 0;
	static PLG_CONFIG_FUNCS plg_funcs;

	XDEBUG_ASSERT(p_funcs_addr);

	if(0 == initializer)
	{
	/* Set the configurator project specific plug-ins functions */
	memset(&plg_funcs, 0, sizeof(plg_funcs));
	plg_funcs.get_disk_assignment_strategy = CONFIG_GetDiskAssignmentStrategy;
	plg_funcs.get_disk_immediate_resolution_strategy = CONFIG_GetDiskImmediateResolutionStrategy;
	plg_funcs.get_locator_status = CONFIG_GetLocatorStatus;
	plg_funcs.get_obc_description_table = CONFIG_GetObcDescriptionTable;
	plg_funcs.is_view_type_relevant = CONFIG_IsViewTypeRelevant;
	
		initializer = 1;
}

	*p_funcs_addr = &plg_funcs;
	return X_OK;
}

PUBFUNC XSTATUS FW_CFG_FUNCS_Get(_out_ FW_CONFIG_FUNCS **p_funcs_addr)
{
	XDEBUG_DEFINE_FUNC(FW_CFG_FUNCS_Get)
	
	static FW_CONFIG_FUNCS fw_funcs;
	static int initializer = 0;
		
	XDEBUG_ASSERT(p_funcs_addr);

	if(0 == initializer)
	{
	/* Set the configurator project specific FW functions */
	memset(&fw_funcs, 0, sizeof(fw_funcs));
	fw_funcs.is_conf_type_valid = CONFIG_IsConfTypeValid;
	fw_funcs.is_conf_strategy_valid = CONFIG_IsConfStrategyValid;
	fw_funcs.is_conf_program_id_valid = CONFIG_IsConfProgramIdValid;
	fw_funcs.is_conf_live_source_valid = CONFIG_IsConfLiveSourceValid;
	fw_funcs.is_conf_live_dest_valid = CONFIG_IsConfLiveDestValid;
	fw_funcs.is_conf_live_strategy_valid = CONFIG_IsConfLiveStrategyValid;
	fw_funcs.is_conf_live_priority_valid = CONFIG_IsConfLivePriorityValid;
	fw_funcs.is_conf_live_tuner_valid = CONFIG_IsConfLiveTunerValid;
	fw_funcs.is_conf_quota_id_valid = CONFIG_IsConfQuotaIdValid;
	fw_funcs.is_conf_info_complete = CONFIG_IsConfInfoComplete;
		fw_funcs.get_mem_buffer = CONFIG_GetMemBuffer;

		initializer = 1;
	}

	*p_funcs_addr = &fw_funcs;
	return X_OK;
}

PUBFUNC XBOOL FW_CFG_FUNCS_GetConfigFlagState(_in_ int flag)
{
	XDEBUG_DEFINE_FUNC(FW_CFG_FUNCS_GetConfigFlagState)

	XBOOL ret_val;
	
	switch(flag)
{
	case E_PLG_CONFIG_FLAG_SINGLE_EPG:
	case E_PLG_CONFIG_FLAG_PROMISED_LIVE_SAFETY:
		ret_val = XTRUE;
		break;

	default:
		ret_val = XFALSE;
}

	return ret_val;
}

/*****************************************************************************\
\Private Functions bodies
\*****************************************************************************/

PRVFUNC XSTATUS CONFIG_IsConfTypeValid(_in_		XRCM_CONFLICT_TYPE	conflict_type,
									   _in_		CONFLICT_INFO		*p_info)
{
	XSTATUS stat = X_OK;
		
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_info;

	/* Return an error if conflict type is not supported by XRCM_GetConflictHandle */
	switch (conflict_type)
	{
	case E_XRCM_TYPE_TUNER_IMMEDIATE:
	case E_XRCM_TYPE_TUNER_BOOKING:
	case E_XRCM_TYPE_DISK_BOOKING:
	case E_XRCM_TYPE_DISK_SAVE:
	case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
		/* Do nothing */
		break;
	default:
		stat = XRCM_ERR_INVALID_PARAMS;
		break;
	} /* switch */
	return stat;
}


PRVFUNC XSTATUS CONFIG_IsConfStrategyValid(_in_		XRCM_STRATEGY_VAL	strategy,
										   _in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CONFIG_IsConfStrategyValid)
	
	XSTATUS stat = X_OK;

	/* Setting a strategy is valid only for tuner immediate conflicts */
	if (E_XRCM_TYPE_TUNER_IMMEDIATE == p_info->conflict_type) 
	{		
	if ( ((E_XRCM_STRATEGY_VAL_CHECK_AHEAD == p_info->conflict_strategy) &&
		  (E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD == strategy)
		 ) ||
		 ((E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD == p_info->conflict_strategy) &&
		  (E_XRCM_STRATEGY_VAL_CHECK_AHEAD == strategy)
		 )
	   )
	{
		/* Another strategy that excludes the new strategy was already set */
		XERR_RAISE (stat, XRCM_ERR_INVALID_PARAMS);
	}
	}
	else if (E_XRCM_TYPE_TUNER_BOOKING == p_info->conflict_type) 
	{
		if ( ((E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS == p_info->conflict_strategy) &&
			  (E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS == strategy)
			 ) ||
			 ((E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS == p_info->conflict_strategy) &&
			  (E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS == strategy)
			 )
		   )
		{
			/* Another strategy that excludes the new strategy was already set */
			XERR_RAISE (stat, XRCM_ERR_INVALID_PARAMS);
		}

	}
	else 
	{
		/* Setting strategies not supported for conflict type */
		XERR_RAISE(stat, XRCM_ERR_INVALID_PARAMS);
	} 
	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS CONFIG_IsConfProgramIdValid(_in_	XPROGRAM_ID		program_id,
										   _in_		CONFLICT_INFO	*p_info)
{
	XSTATUS stat = X_OK;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)program_id;

	switch (p_info->conflict_type)
	{
	case E_XRCM_TYPE_TUNER_BOOKING:
	case E_XRCM_TYPE_DISK_BOOKING:
	case E_XRCM_TYPE_DISK_SAVE:
	case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
		/* Do nothing */
		break;
	default:
		stat = XRCM_ERR_INVALID_PARAMS;
		break;
	} /* switch */

	return stat;
}	
									   
PRVFUNC XSTATUS CONFIG_IsConfLiveSourceValid(_in_	XLOCATOR		*p_source,
											 _in_	CONFLICT_INFO	*p_info)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_source;

	return CheckTunerImmediate(p_info->conflict_type);
}	
										 
PRVFUNC XSTATUS CONFIG_IsConfLiveDestValid(_in_		XLOCATOR		*p_dest,
										   _in_		CONFLICT_INFO	*p_info)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_dest;

	return CONFIG_IsConfLiveSourceValid(p_dest, p_info);
}

PRVFUNC XSTATUS CONFIG_IsConfLiveStrategyValid(_in_		XULONG			live_strategy,
											   _in_		CONFLICT_INFO	*p_info)
{
	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)live_strategy;

	return CheckTunerImmediate(p_info->conflict_type);
}					   

PRVFUNC XSTATUS CONFIG_IsConfLivePriorityValid(_in_		E_JOB_PRIORITY	priority,
											   _in_		CONFLICT_INFO	*p_info)
{
	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)priority;

	return CheckTunerImmediate(p_info->conflict_type);
}

PRVFUNC XSTATUS CONFIG_IsConfLiveTunerValid(_in_		int				specific_physical_tuner,
											_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CONFIG_IsConfLiveTunerValid)
	XSTATUS stat = X_OK;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)specific_physical_tuner;

	stat = CheckTunerImmediate(p_info->conflict_type);
	XERR_OK_GO(stat);

	if ( (p_info->specific_info.live_info.strategy & F_XPVR_LIVE_STRATEGY_USE_TUNER) == 0)
	{
		/* It is illegal to set a specific tuner without setting the correct strategy */
		stat = XRCM_ERR_INVALID_PARAMS;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}
											
PRVFUNC XSTATUS CONFIG_IsConfQuotaIdValid(_in_		XQUOTA_ID		quota_id,
										  _in_		CONFLICT_INFO	*p_info)
{
	XSTATUS stat = X_OK;

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)quota_id;

	
	if (E_XRCM_TYPE_DISK_SAVE != p_info->conflict_type)
	{
		/* Function is legal only for conflicts of type disk_save */
		stat = XRCM_ERR_INVALID_PARAMS;
	}
	return stat;
}

PRVFUNC XSTATUS CONFIG_IsConfInfoComplete(_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CONFIG_IsConfInfoComplete)

	XSTATUS stat = X_OK;

	switch (p_info->conflict_type)
	{
	case E_XRCM_TYPE_TUNER_IMMEDIATE:

		/* TBD: add validation of locators, once all middlewares support it correctly. See also CQ125807 */

		if ( ( (p_info->specific_info.live_info.strategy & F_XPVR_LIVE_STRATEGY_USE_TUNER) != 0) &&
			 (p_info->specific_info.live_info.specific_physical_tuner == RCM_RESOURCE_INSTANCE_ID_ILLEGAL) 
		   )
		{
			XERR_RAISE(stat, XRCM_ERR_INVALID_PARAMS);
		}
		break;
	case E_XRCM_TYPE_TUNER_BOOKING:
	case E_XRCM_TYPE_DISK_BOOKING:
	case E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING:
		if (p_info->specific_info.cat_item_info.program_id == XPROGRAM_ID_ILLEGAL)
		{
			XERR_RAISE(stat, XRCM_ERR_INVALID_PARAMS);
		}
		break;
	case E_XRCM_TYPE_DISK_SAVE:
		if ( (p_info->specific_info.cat_item_info.program_id == XPROGRAM_ID_ILLEGAL) ||
			 (p_info->additional_info.disk_info.quota_id == XQUOTA_ID_ILLEGAL) 
		   )
		{
			XERR_RAISE(stat, XRCM_ERR_INVALID_PARAMS);
		}
		break;
	default:
		/* Conflict type not supported for GetConflictHandle */
		stat = XRCM_ERR_INVALID_PARAMS;
		break;
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS CONFIG_GetLocatorStatus(_in_	XLOCATOR		*locator,
										_out_	LOCATOR_STATUS	*p_status)
{
	XDEBUG_DEFINE_FUNC(CONFIG_GetLocatorStatus)

	XSTATUS stat = X_OK;
	
	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)locator;

	/* safe init */
	*p_status = E_LOCATOR_STATUS_NONE;

	return stat;
}
PRVFUNC XSTATUS CONFIG_GetMemBuffer(_out_ void	**p_buffer,
									_out_ int	*p_size)
{
	static char mem_pool[1024 * 30];
	*p_buffer = (void*)mem_pool;
	*p_size = sizeof(mem_pool);
	return X_OK;
}


PRVFUNC	XSTATUS	CONFIG_GetDiskAssignmentStrategy(
					_in_		XRCM_JOB_HANDLE				job_handle, 
					_in_		RCM_USE_TYPE				use_type,
					_out_		DISK_ASSIGNMENT_STRATEGY	*p_assignment_strategy)	
{
	XDEBUG_DEFINE_FUNC(CONFIGURATOR_GetDiskAssignmentStrategy)

	XSTATUS			stat = X_OK;
	RCM_JOB			*p_job;
	RCM_JOB_TYPE	job_type;
	CDL_JOB			*p_cdl_job;
	
	/* Init returned parameter */
	*p_assignment_strategy = E_DISK_ASSIGNMENT_STRATEGY_UNDEF;
	
	/* Fixed disk is can be assigned without any checking */
	if ( use_type == E_RCM_USE_TYPE_DISK_SPACE )
	{
		*p_assignment_strategy = E_DISK_ASSIGNMENT_STRATEGY_NO_RESTRCIRTION;
	}
	else
	{
		stat = JOBS_GetJobByHandle(job_handle, &p_job);
		XERR_OK_AB(stat);

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		switch(job_type)
		{
			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
				XDEBUG_ASSERT(use_type ==  E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE);
				*p_assignment_strategy = E_DISK_ASSIGNMENT_STRATEGY_NO_RESTRCIRTION;
				break;

			case E_RCM_JOB_TYPE_RECORDING:
				XDEBUG_ASSERT(use_type ==  E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE);
				*p_assignment_strategy = E_DISK_ASSIGNMENT_STRATEGY_ABOVE_DISK_LIMIT;
				break;

			case E_RCM_JOB_TYPE_CDL:
				p_cdl_job = (CDL_JOB*)p_job;
				if ( (p_cdl_job->assign_purpose & F_RCM_ASSIGN_PURPOSE_DISK_RESERVATION) != 0 )
				{
					XDEBUG_ASSERT(use_type ==  E_RCM_USE_TYPE_DISK_RESERVATION);
					*p_assignment_strategy = E_DISK_ASSIGNMENT_STRATEGY_RESERVATION_IGNORE_CURRENT_RECORDING;
				}
				else if ( (p_cdl_job->assign_purpose & F_RCM_ASSIGN_PURPOSE_IP_DOWNLOAD) != 0 )
				{
					XDEBUG_ASSERT(use_type ==  E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE);
					*p_assignment_strategy = E_DISK_ASSIGNMENT_STRATEGY_ABOVE_DISK_LIMIT;
					break;
				}
				else
				{
					XDEBUG_ERROR_1(0u, "Unexpected assign purpose %d. CDL should assign only disk reservation",
						p_cdl_job->assign_purpose);
					XDEBUG_ASSERT_ZERO("Unexpected assign purpose");
				}		
				break;

			default:
				XDEBUG_ERROR_1(0u, "Unexpected job type %d", job_type );
				XDEBUG_ASSERT_ZERO("Unexpected job type");

				break;
		}/* switch */
	}

	XDEBUG_EXIT_POINT;
	
	return stat;
}

PRVFUNC XSTATUS CONFIG_GetDiskImmediateResolutionStrategy(
					_out_		E_DISK_IMM_RESOLUTION_STRATEGY	*p_resolution_strategy)
{
	*p_resolution_strategy = E_DISK_IMM_RESOLUTION_STRATEGY_ABOVE_LIMIT;
	return X_OK;
}

/* Returns XRCM_ERR_INVALID_PARAMS if conflict_type is different than E_XRCM_TYPE_TUNER_IMMEDIATE
X_OK otherwise */
PRVFUNC XSTATUS CheckTunerImmediate(_in_ XRCM_CONFLICT_TYPE conflict_type)
{
	XSTATUS stat = X_OK;
	if (E_XRCM_TYPE_TUNER_IMMEDIATE != conflict_type)
	{
		stat = XRCM_ERR_INVALID_PARAMS;
	} 
	return stat;
}

/* Implementation of CFG_GET_OBC_DESCRIPTION_TABLE by this configurator */
PRVFUNC XSTATUS CONFIG_GetObcDescriptionTable(
	_out_ OBC_DESCRIPTION	**p_table_ref,
	_out_ XULONG			*p_table_size)
{
	static OBC_DESCRIPTION obc_table[] = {
		/*	Size											Default	*/
		/*	-------------------------------------------------------------------------------------------------------	*/
		{	RCM_MAX_JOBS,									XTRUE},
		{	MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT,	XFALSE},
		{	MAX_JOBS_IN_FF,									XFALSE}
	};

	*p_table_ref = obc_table;
	*p_table_size = (sizeof(obc_table)/sizeof(obc_table[0]));

	return X_OK;
}

/* Implentation of CFG_IS_VIEW_TYPE_RELEVANT by this configurator */
PRVFUNC XBOOL CONFIG_IsViewTypeRelevant(_in_ RCM_VIEW_ID view_id)
{
	XBOOL ret_val;

		switch(view_id)
		{
			/* Preventing views relevant to tuner immediate conflict interaction 
			with user and FF */
		case E_RCM_VIEW_ACTIVE_BG_ID:
			ret_val = XFALSE;
		break;

		default:
			ret_val = XTRUE;
		break;
		}

	return ret_val;
}

