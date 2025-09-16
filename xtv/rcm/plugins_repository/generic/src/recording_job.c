/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements Recording Job Object.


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
#include "recording_private.h"
#include "recording_job.h"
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
#include "disk_resource_instance.h"
#include "disk_resource_factory.h"
#include "xtvtypes.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("recording_job.c", RCM)

/*****************************************************************************\
\Constants
\*****************************************************************************/
#define MAX_PROP_NAME_LENGTH    (20)  /* for debug. */
#define REC_STATE_WORD_LENGTH	(100)
#define REC_STATE_NAME_LENGTH	(10)


/*****************************************************************************\
\Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
static char RecJobStateDescription[REC_STATE_WORD_LENGTH];
static char RecJobStateName[REC_STATE_NAME_LENGTH];
#endif

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/* Recording virtual functions */
/*===========================================================================*/
PRVFUNC XSTATUS REC_CONSTRUCT(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS REC_COPY(
						  _in_	RCM_JOB		*p_job,
						  _in_	RCM_JOB		*p_other);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS REC_SET_TO_REF_POINT(
	_in_	RCM_JOB				*p_job,
	_in_	CONTEXT_REF_POINT	ref_point);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS REC_UPDATE(
							_in_	RCM_JOB				*p_job,
							_in_	JOB_UPDATE_INFO		*p_update_info,
							_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS REC_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                            num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS REC_STOP_CHECKING_CONFIG(
	_in_	RCM_JOB *p_job,
	_in_       RM_CONFIG_STAT  *p_config_status,
	_out_	XBOOL           *p_stop_check);
/*===========================================================================*/

PRVFUNC XSTATUS REC_GET_FRONTENDTYPE (
	_in_   RCM_JOB	*p_job,
    _out_  XFRONTEND_TYPE     *p_frontend_type);

/*===========================================================================*/
PRVFUNC XSTATUS REC_GET_REQUIREMENT_ID(
	_in_	RCM_JOB				*p_job,
	_out_	JR_REQUIREMENT_ID	*p_requirement_id);
/*===========================================================================*/

PRVFUNC XSTATUS Rec_Job_GetProperty (
	_in_	RCM_JOB					*p_job,
	_in_	JOB_PROP_INFO			*p_prop_info,
	_out_	RCM_JOB_PROPERTY_VALUE	*p_prop_val);

PRVFUNC XSTATUS REC_GET_ASSOCIATED_DEST (_in_   RCM_JOB           *this,
                                           _out_  XLOCATOR          *p_dest);

PRVFUNC XSTATUS REC_GET_ASSOCIATED_STORAGE (_in_   RCM_JOB       *this,
                                            _out_  void          *p_dest);

PRVFUNC XSTATUS REC_GET_DISK_CONTENT_MOVE_STATE  (_in_   RCM_JOB     *this,
                                            _out_  void        *p_dest);


PRVFUNC XSTATUS Rec_Job_GetEvent (_in_   RCM_JOB		 *this,
                                  _out_   XLOCATOR_EVENT *p_event,
								  _out_   XBOOL			*p_is_null);


PRVFUNC XSTATUS Rec_Job_GetInfo (_in_	RCM_JOB			*this,
								 _out_   RCM_JOB_INFO   *p_jobInfo);

PUBFUNC XSTATUS Rec_Job_PrintJob (_in_ RCM_JOB *this);


/* other private functions */
PRVFUNC XSTATUS UpdateImplicitProperties (
                                _in_    RCM_JOB             *p_job,
                                _in_    int                 catalog_prop,
                                _out_   JOB_PRIORITY_CHANGE *p_priority_change);

PRVFUNC XSTATUS GetEventStatusProp (_in_ RCM_JOB * const this,
									_in_ int internalProp,
									_out_ RCM_JOB_PROPERTY_VALUE *p_propVal);

PRVFUNC XSTATUS GetRecJobEstimatedSize(_in_ RCM_JOB * const this,
                                    _out_ RCM_JOB_PROPERTY_VALUE *p_propVal);

PRVFUNC XSTATUS UpdateInstanceIdInCurrentJobAssignment(
								_in_	RCM_JOB				*p_job,
								_in_    XQUOTA_ID			target_quota);
PRVFUNC XSTATUS UpdateInstanceIdInTransferJobAssignment(
								_in_	RCM_JOB				*p_job,
								_in_    XQUOTA_ID			target_quota);


/*===========================================================================*/
PRVFUNC XSTATUS REC_CacheProperties (
	_in_  REC_JOB		*p_rec_job,
	_in_  RCM_JOB_PARAMS_HANDLE	param_bag);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS HandleCatalogPropUpdate (
	_in_	RCM_JOB				*p_job,
    _in_    int                 catalog_prop,
	_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS SetInternalProperty(
	_in_	RCM_JOB				*p_job,
	_in_	JOB_PROP_INFO			*p_prop_info,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_prop_val,
	_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS REC_GetJobPriorityChange(
        _in_    RCM_JOB                 *p_job,
        _in_    REC_JOB_STRATEGY        old_strategy,
        _out_   JOB_PRIORITY_CHANGE     *p_priority_change);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XPROGRAM_ID	REC_GetProgID(_in_ RCM_JOB *p_job);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS	REC_GetPoi(
					_in_	RCM_JOB *p_job,
					_in_	POI_SET_TYPE	type,
					_out_	POI_SET	*p_poi_set);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	JR_REQUIREMENT_ID REC_GetRequirementAccordingState(
	_in_	RCM_JOB *p_job);
/*===========================================================================*/

PRVFUNC XSTATUS CastPropValue(
            _in_    RCM_JOB                 *p_job,
            _in_    JOB_PROP_INFO           *p_prop_info,
            _in_    RCM_JOB_PROPERTY_VALUE  *p_prop_val);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*===========================================================================*/
PRVFUNC	void REC_TraceRecordState(
	_in_	RCM_JOB					*p_job,
	_in_	JOB_PROP_INFO			*p_prop_info,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_old_value,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_new_value);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	void REC_StateToString(
	_in_	XUCHAR	state,
	_out_	char	str[]);
/*===========================================================================*/

#define REC_TRACE_REC_STATE(a,b,c,d)	REC_TraceRecordState(a,b,c,d)
#else
#define REC_TRACE_REC_STATE(a,b,c,d)
#endif

/*===========================================================================*/
PRVFUNC	XBOOL REC_IsPropAffectPriority(_in_	int prop);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS REC_UpdateCachedStrategy(_in_out_ REC_JOB *p_job);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS REC_SetDiskRequirementForStoredJob(	_in_	RCM_JOB	*p_job);
/*===========================================================================*/

/*****************************************************************************\
\Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RECORDING_JOB_GetStrategy(
	_in_    RCM_JOB             *p_job,
	_out_   REC_JOB_STRATEGY    *p_strategy)
{
	XDEBUG_DEFINE_FUNC(RECORDING_JOB_GetStrategy)

	XSTATUS				stat = X_OK;
	RCM_JOB_TYPE		job_type;
	REC_JOB				*p_rec_job = (REC_JOB *)p_job;
	extern unsigned int RcmSessionId;

	XDEBUG_ASSERT(p_job && p_strategy);

	/* return value init */
	*p_strategy = E_REC_JOB_STRATEGY_UNDEF;

	/* ensure the job is recording */
	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if(job_type != E_RCM_JOB_TYPE_RECORDING)
	{
		XDEBUG_ASSERT_ZERO("not a recording job");
		XERR_RAISE(stat, X_ERROR);
	}

	if(p_rec_job->strategy == E_REC_JOB_STRATEGY_UNDEF ||
		p_rec_job->strategy_caching_stamp != RcmSessionId)
	{
		stat = REC_UpdateCachedStrategy(p_rec_job);
		XERR_OK_AB(stat);
	}

	*p_strategy = p_rec_job->strategy;

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XBOOL RECORDING_JOB_IsPVOD(_in_  RCM_JOB  *p_job)
{

    XDEBUG_DEFINE_FUNC(RECORDING_JOB_IsPVOD)

    XSTATUS                 stat = X_OK;
    RCM_JOB_PROPERTY_VALUE  prop_value;
    XBOOL                   is_push;
    XQUOTA_ID               quota_id;

    stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_value);
    XERR_OK_AB(stat);
    is_push = CAST2BOOL(prop_value.value.ulongVal & F_XBOOKING_TYPE_PUSH);

    stat = JOB_GetProp(p_job, E_REC_PROP_QUOTA_ID, PROP_USE_ILLEGAL, &prop_value);
    XERR_OK_AB(stat);
    quota_id = prop_value.value.ulongVal;

    if ( is_push && quota_id == XQUOTA_ID_NETWORK ) {
        return XTRUE;
    }

	XDEBUG_EXIT_POINT;
    return XFALSE;
}

/*===========================================================================*/
PUBFUNC XBOOL RECORDING_JOB_IsBDL(_in_  RCM_JOB  *p_job)
{
    XDEBUG_DEFINE_FUNC(RECORDING_JOB_IsBDL)

    XSTATUS stat;
    XBOOL   is_bdl = XFALSE;

    stat = JOB_GetPropBool(p_job, E_REC_PROP_STRATEGY_BDL, PROP_USE_ILLEGAL, &is_bdl);
    XERR_OK_AB(stat);

XDEBUG_EXIT_POINT;
    return is_bdl;
}

/*===========================================================================*/
PUBFUNC XSTATUS RECORDING_JOB_GetApproxDiskLimit(
                                _in_    RCM_JOB     *p_job,
                                _out_   XULONG      *p_rec_limit)
{

    XDEBUG_DEFINE_FUNC(GetApproxDiskLimit)

    XSTATUS         stat = X_OK;
    XPROGHANDLE     prog_handle;

    prog_handle = REC_GetProgHandle(p_job);
	XERR_OK_AB(stat);

    stat = XQUOTA_GetLimitPerProgram(p_job->db_handle, prog_handle, p_rec_limit);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS REC_GetCatalogProperty (
										_in_	XCATHANDLE				db_handle,
										_in_	XPROGHANDLE				progHandle,
										_in_	XCATALOG_PROP	        prop,
										_out_	RCM_JOB_PROPERTY_VALUE	*p_propVal)
{
	XUSHORT		size = 0;

	XSTATUS		stat = X_OK;

	XDEBUG_DEFINE_FUNC(GetCatalogProperty)

	stat = RCM_DB_PROVIDER_GetPropertyInfo (db_handle, prop, &size,
		  &(p_propVal->dataType));
	XERR_OK_AB(stat);
    

	switch ( p_propVal->dataType ) {

		case E_PROP_DATA_TYPE_ULONG:
			XDEBUG_HIGH_REPORT_0(0u, " ulong prop \n");
			stat = RCM_DB_PROVIDER_GetNumber (db_handle, progHandle, prop, &p_propVal->value.ulongVal);
			break;

		case E_PROP_DATA_TYPE_LONG:
			XDEBUG_HIGH_REPORT_0(0u, " long prop \n");
			stat = RCM_DB_PROVIDER_GetNumber (db_handle, progHandle, prop, (XULONG *)&p_propVal->value.longVal);
			break;

		case E_PROP_DATA_TYPE_USHORT:
			XDEBUG_HIGH_REPORT_0(0u, " ushort prop \n");
			stat = RCM_DB_PROVIDER_GetShort (db_handle, progHandle, prop, &p_propVal->value.ushortVal);
			break;

		case E_PROP_DATA_TYPE_SHORT:
			XDEBUG_HIGH_REPORT_0(0u, " short prop \n");
			stat = RCM_DB_PROVIDER_GetShort (db_handle, progHandle, prop, &p_propVal->value.shortVal);
			break;

		case E_PROP_DATA_TYPE_UCHAR:
		case E_PROP_DATA_TYPE_CHAR:
			/* if length of data is more than one byte it is XDATA type */
			if ( size > 1 ) {
				XDEBUG_HIGH_REPORT_0(0u, " xdata prop \n");
				stat = RCM_DB_PROVIDER_GetBlob (db_handle, progHandle, prop, &p_propVal->value.dataVal);
			}
			else {
				if ( p_propVal->dataType == E_PROP_DATA_TYPE_UCHAR ) {
					XDEBUG_HIGH_REPORT_0(0u, " uchar prop \n");
					stat = RCM_DB_PROVIDER_GetU8 (db_handle, progHandle, prop, &p_propVal->value.ucharVal);
				}
				else {
					XDEBUG_HIGH_REPORT_0(0u, " char prop \n");
					stat = RCM_DB_PROVIDER_GetI8 (db_handle, progHandle, prop, &p_propVal->value.charVal);
				}
			}
			break;

		case E_PROP_DATA_TYPE_BOOL:
			XDEBUG_HIGH_REPORT_0(0u, " bool prop \n");
			stat = RCM_DB_PROVIDER_GetBool (db_handle, progHandle, prop, &p_propVal->value.boolVal);
			break;

		default:
			break;
	}

	XDEBUG_EXIT_POINT;
	return stat;

}

/*===========================================================================*/
PUBFUNC XPROGHANDLE REC_GetProgHandle(_in_ RCM_JOB *p_job)
{
	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE  propValue;
	JOB_PROP_INFO			internal_prop_info;
	XPROGHANDLE				prog_handle;

	XDEBUG_DEFINE_FUNC(REC_GetProgHandle)

	internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* get cached program handle (cached to avoid search over the catalog) */
	internal_prop_info.prop = E_REC_PROP_PROG_HANDLE;
	stat = JOB_COMMON_GetCachedProperty (p_job, &internal_prop_info, &propValue);
	XERR_GO(stat == X_OK);

	prog_handle = (XPROGHANDLE)(propValue.value.ushortVal);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		return XPROGHANDLE_ILLEGAL;
	}

	return prog_handle;
}

PUBFUNC XBOOL REC_IsFg(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(REC_IsFg)
	XSTATUS stat;
	REC_JOB_STRATEGY strategy;
	XBOOL ret_val = XFALSE;

	/* checking that runtime profile supports FG/BG */
	XERR_AB(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT));

	stat = RECORDING_JOB_GetStrategy(p_job, &strategy);
	XERR_AB(stat == X_OK && strategy == E_REC_JOB_STRATEGY_RECORD);

	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_FOREGROUND,
		PROP_USE_ILLEGAL, &ret_val);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return ret_val;
}

/*===========================================================================*\
\Description: Set Recording implemented functions in job virtual table.
\*===========================================================================*/
PUBFUNC XSTATUS REC_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable)
{
    XDEBUG_DEFINE_FUNC(REC_JOB_InitVirtualTable)

	XDEBUG_ASSERT(virtualTable);
	memset(virtualTable, 0, sizeof(*virtualTable));

	virtualTable->construct = REC_CONSTRUCT;
	virtualTable->copy = REC_COPY;
	virtualTable->setToRefPoint = REC_SET_TO_REF_POINT;
	virtualTable->getInfo = Rec_Job_GetInfo;
	virtualTable->getProperty = Rec_Job_GetProperty;
    virtualTable->update = REC_UPDATE;
    virtualTable->getAssociatedDest = REC_GET_ASSOCIATED_DEST;
    virtualTable->getAssociatedStorage = REC_GET_ASSOCIATED_STORAGE;
    virtualTable->getEvent = Rec_Job_GetEvent;
	virtualTable->filterSortConfigAssignments = REC_FILTER_SORT_ASSIGN_OPTIONS;
	virtualTable->stopCheckingConfiguration = REC_STOP_CHECKING_CONFIG;
	virtualTable->getPOI = REC_GetPoi;
	virtualTable->getRequirementID = REC_GET_REQUIREMENT_ID;
	virtualTable->printJob = Rec_Job_PrintJob;
	virtualTable->getFrontEndType = REC_GET_FRONTENDTYPE;
    virtualTable->getDiskContentMoveState = REC_GET_DISK_CONTENT_MOVE_STATE;

    return X_OK;
}


/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS REC_CONSTRUCT(
							   _in_	RCM_JOB		*p_job,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(REC_CONSTRUCT)

	XSTATUS					stat = X_OK;
	REC_JOB					*p_rec_job;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XPROGRAM_ID				prog_id;

	XDEBUG_ASSERT(p_job);

/* Ensure that this is an Recording job */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB_TYPE			job_type;

		if ( (param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) &&
			 (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) )
		{
			stat = RCM_GetJobType(param_bag, &job_type);
			XERR_AB(job_type == E_RCM_JOB_TYPE_RECORDING);
		}
	}
#endif

	p_rec_job = REC_DOWNCAST(p_job);

	memset( p_rec_job->cacheMemory, 0, sizeof(p_rec_job->cacheMemory) );

	/* any case fields setting */
	p_rec_job->baseJob.props_cache.p_memory = p_rec_job->cacheMemory;

	/* not default constructor */
	if( (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) &&
		(param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) )

	{

		stat = RCM_GetJobDbHandle (param_bag, &p_job->db_handle);
		XERR_OK_AB(stat);

		p_rec_job->strategy = E_REC_JOB_STRATEGY_UNDEF;

		prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

		/* Setting the prog_handle of this job */

		prop_value.dataType = E_PROP_DATA_TYPE_USHORT;
		prop_info.prop = E_REC_PROP_PROG_HANDLE;

		stat = RCM_GetJobProgId(param_bag, &prog_id);
		XERR_OK_AB(stat);

		XDEBUG_ASSERT(prog_id != XPROGRAM_ID_ILLEGAL);

		stat = RCM_DB_PROVIDER_GetEventHndlForEventId(	p_job->db_handle, prog_id,
			(XPROGHANDLE*)&prop_value.value.ushortVal);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "Caching prog_handle %u for prog_id %u",
			prop_value.value.ushortVal, prog_id);

		stat = JOB_COMMON_SetCachedProperty (p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		stat = REC_CacheProperties(p_rec_job, param_bag);
		XERR_OK_AB(stat);

        /* Setting internal flags to XFALSE */

		prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
		prop_value.value.boolVal = XFALSE;

		prop_info.prop = E_REC_PROP_REMOVING;
		stat = JOB_COMMON_SetCachedProperty (p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		prop_info.prop = E_REC_PROP_MOVING_TO_RECORDED;
		stat = JOB_COMMON_SetCachedProperty (p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		prop_info.prop = E_REC_PROP_INVISIBLE;
		stat = JOB_COMMON_SetCachedProperty (p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		prop_info.prop = E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT;
		stat = JOB_COMMON_SetCachedProperty (p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

        prop_info.prop = E_REC_PROP_IS_MONITORED;
		stat = JOB_COMMON_SetCachedProperty (p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		prop_info.prop = E_REC_PROP_STOPPED_WITHOUT_FORGO;
		stat = JOB_COMMON_SetCachedProperty (p_job, &prop_info, &prop_value);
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
		MIL_LOG_2(stat,CREATE_RECORDING_JOB__JOB_x_PROG_ID_d,
			job_handle, prog_id);
		}
	}
#endif
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_COPY(
						  _in_	RCM_JOB		*p_job,
						  _in_	RCM_JOB		*p_other)
{
	/* XDEBUG_DEFINE_FUNC(REC_COPY) */

	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_other;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_SET_TO_REF_POINT(
	_in_	RCM_JOB				*p_job,
	_in_	CONTEXT_REF_POINT	ref_point)
{
	XDEBUG_DEFINE_FUNC(REC_SET_TO_REF_POINT)

	XSTATUS					stat = X_OK;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;

	if(ref_point == E_CTX_REF_POINT_CLEAN)
	{
		prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
		prop_info.prop = E_REC_PROP_EVENT_STATUS;

		prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
		prop_value.value.ulongVal = E_XEVENT_STAT_RECORDING;

		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		prop_info.prop = E_REC_PROP_RECORD_STATE;
		prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
		prop_value.value.ulongVal = E_RECORD_STATE_UNDEF;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);

		/* Set the internal record status to TO_RECORD */
		prop_info.prop = E_REC_PROP_INTERNAL_RECORD_STATUS;
		prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
		prop_value.value.ulongVal = E_INTERNAL_REC_TO_RECORD;
		stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_UPDATE(
	_in_	RCM_JOB				*p_job,
                _in_    JOB_UPDATE_INFO     *p_update,
	_out_	JOB_PRIORITY_CHANGE *p_priority_change)
{
	XDEBUG_DEFINE_FUNC(REC_UPDATE)

	XSTATUS					stat = X_OK;
    JOB_PROP_INFO                   prop_info;
    RCM_JOB_PROPERTY_VALUE          prop_value;
    RCM_JOB_UPDATE_SPECIFIC_INFO    *p_specific;
	RCM_RESOURCE_USES_ASSIGNMENT    requirement;
	RCM_RESOURCE_INSTANCE_ID		requiredDiskId;
	XRCM_JOB_HANDLE					job_handle;

	XDEBUG_ASSERT(p_job);
    XDEBUG_ASSERT(p_update);

    if (p_priority_change) {
		*p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	}

    switch(p_update->type)
	{
     case E_JOB_UPDATE_TYPE_SET_PROPERTY:
        stat = SetInternalProperty(p_job,
                                    &p_update->info.prop_info.prop_info,
                                    &p_update->info.prop_info.prop_value,
                                    p_priority_change);
        XERR_OK_AB(stat);
		break;

     case E_JOB_UPDATE_TYPE_EVENT:
		 /* Nothing to do */
		break;

     case E_JOB_UPDATE_TYPE_JOB_UPDATE :
        p_specific = &p_update->info.p_job_update->specific_info;

        switch ( p_update->info.p_job_update->type ) {
            case E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED:
                stat = HandleCatalogPropUpdate(p_job,
                                               p_specific->xcatalog_prop,
                                               p_priority_change);
                XERR_OK_AB(stat);

				stat = UpdateImplicitProperties(p_job,
					p_specific->xcatalog_prop,
					p_priority_change);
				XERR_OK_AB(stat);

				break;

            case  E_RCM_JOB_UPDATE_TYPE_INTERNAL:
                /* updating internally a catalog property can be done only from
                   simulation enviornment and on cached prop only! */

                prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
                prop_info.prop = p_specific->internal_update.internal_prop;
                prop_info.propItemHandle = PROP_USE_ILLEGAL;
                prop_value = p_specific->internal_update.value;
                stat = SetInternalProperty(p_job, &prop_info, &prop_value,
                                           p_priority_change);
                XERR_OK_AB(stat);

				break;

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

					requirement.num_uses = 2;
					requirement.use_assignments[0].resource_use.use_type =
						E_RCM_USE_TYPE_DISK_SPACE;
					requirement.use_assignments[1].resource_use.use_type =
						E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;

					/* set request for specific instance */
					stat = JOB_SetInstanceRequirement(p_job, &requirement, XTRUE);
					XERR_OK_AB(stat);

					stat = JOB_GetHandle(p_job, &job_handle);
					XERR_OK_AB(stat);
					XDEBUG_LOW_REPORT_2(0u, "job 0x%x requires a specific disk-instance %d", job_handle, requiredDiskId);
				}
				else
				{
					XDEBUG_HIGH_REPORT_1(0u, "JOB_UPDATE_REQUIRED_RESOURCE: no disk instance found for the required quota-part-handle 0x%x\n",
						p_specific->quota_part_handle );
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

	if(stat != X_OK)
	{
        if (p_priority_change) {
			*p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
		}
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_CacheProperties (
	_in_  REC_JOB		*p_rec_job,
	_in_  RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(CacheRecProperties)

    XPROGHANDLE				progHandle;
    int						prop;
	RCM_JOB_PROPERTY_VALUE  propVal;
	JOB_PROP_INFO			internal_prop_info;
	JOB_PROP_DESC			*properties;
	RCM_JOB					*p_job;
    XSTATUS					stat = X_OK;
	int						internal_size;
	int						external_size;
	XPROGRAM_ID				prog_id;
	RCM_JOB_TYPE			job_type;
	XFRONTEND_TYPE			frontend_type;

    p_job = JOB_UPCAST(p_rec_job);

    properties = p_job->p_factory->props_table.table;
	/* used to update job resources about the cached values */
    internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);

	stat = RCM_GetJobType(param_bag, &job_type);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);

	stat = RCM_GetJobProgId(param_bag, &prog_id);
	XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "prog id %d", prog_id);

    propVal.dataType = E_PROP_DATA_TYPE_ULONG;
	propVal.value.ulongVal = prog_id;
	internal_prop_info.prop = E_REC_PROP_PROG_ID;
	stat =  JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);

	/* in order to get the program handle all we need is the prog_id
	to be already cached */
	progHandle = REC_GetProgHandle(p_job);
	XDEBUG_ASSERT(progHandle != XPROGHANDLE_ILLEGAL);

	/* caching frontend type */
	stat = RCM_GetFrontEndType (param_bag, &frontend_type);
	XERR_OK_AB(stat);

	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = frontend_type;
	internal_prop_info.prop = E_REC_PROP_FRONTEND_TYPE;
    stat =  JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
    XERR_AB(stat == X_OK);


    /* now go over all the cached properties, retrieve the external ones and set default values
     * for the internal ones */

    for (prop = 0;  prop < p_job->p_factory->props_table.table_size;  ++prop)
	{
        if( (properties[prop].external_prop != E_XCATALOG_PROP_UNDEF) &&
		(properties[prop].cache_offset != ILLEGAL_CACHE_OFFSET) )
		{
			XDEBUG_ASSERT(properties[prop].num_uses == SINGLE_PROP_USE);

			stat = REC_GetCatalogProperty(p_job->db_handle, progHandle,
				properties[prop].external_prop, &propVal);
			XERR_OK_AB(stat);

			stat = JOB_COMMON_SizeOfType(propVal.dataType, &external_size);
			XERR_OK_AB(stat);

			stat = JOB_COMMON_SizeOfType(properties[prop].prop_type, &internal_size);
			XERR_OK_AB(stat);

			XDEBUG_ASSERT(external_size == internal_size);

			internal_prop_info.prop = prop;
			stat = JOB_COMMON_SetCachedProperty (p_job, &internal_prop_info, &propVal);
			XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			if(prop == E_REC_PROP_RECORD_STATE)
			{
				REC_StateToString(propVal.value.ucharVal, RecJobStateName);

				XDEBUG_LOW_REPORT_1(0u, "caching record state %s", RecJobStateName);
			}
#endif
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS UpdateImplicitProperties (
                                _in_    RCM_JOB             *p_job,
                                _in_    int                 catalog_prop,
                                _out_   JOB_PRIORITY_CHANGE *p_priority_change)
{
	XDEBUG_DEFINE_FUNC(UpdateImplicitProperties)

	XSTATUS stat = X_OK;

	/* Eitan : Add updates for implicit properties, which might be updated asynchronously
	and cause fundamental discrepancies between catalog and cache.
	Problem with FG to BG - DEST_ID is updated before STRATEGY_FG
	but RCM reads STRATEGY_FG from the cache and expects the FG_DEST_XLOCATOR
	to be valid.

	Temporary DD patch, as there are also problems with creating the FG_DEST_XLOCATOR
	on the fly - checking with Moriah for the reason. */
    switch (catalog_prop)
	{
	case E_XCATALOG_PROP_FG_DEST_ID:
		if(FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT))
		{
			stat = HandleCatalogPropUpdate(p_job,
				E_XCATALOG_PROP_STRATEGY_FOREGROUND,
				p_priority_change);
			XERR_OK_AB(stat);
			/* A priority change is unknown when updating more than one property
			(at least 1 implicit) in a single REC_UPDATE. */
			*p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
		}
		break;

	default:
		/* p_priority_change should not be written in this case because it has
		a previous value that should be overridden only to indicate the change
		has any effect */
		break;
	} /* switch */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
 Description: Implementation of Job virtual functions interface.
              Returns the requested property value.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Rec_Job_GetProperty (
	_in_	RCM_JOB					*p_job,
	_in_	JOB_PROP_INFO			*p_prop_info,
	_out_	RCM_JOB_PROPERTY_VALUE	*p_prop_val)
{
	XDEBUG_DEFINE_FUNC(Rec_Job_GetProperty)

    XSTATUS             stat = X_OK;
	XPROGHANDLE         prog_handle;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_prop_info->propType == E_JOB_PROP_TYPE_INTERNAL);
	XDEBUG_ASSERT(p_prop_info->prop >= 0);
	XDEBUG_ASSERT(p_prop_info->prop < p_job->p_factory->props_table.table_size);
	XDEBUG_ASSERT(p_prop_val);

	if(p_job->p_factory->props_table.table[p_prop_info->prop].cache_offset ==
		ILLEGAL_CACHE_OFFSET)
	{
        /* non cached prop */
		if(p_job->p_factory->props_table.table[p_prop_info->prop].external_prop
			== E_XCATALOG_PROP_UNDEF)
		{
			switch (p_prop_info->prop)
			{
				case E_REC_PROP_IS_STORED :
				case E_REC_PROP_IS_ACTIVE :
					stat = GetEventStatusProp (p_job, p_prop_info->prop, p_prop_val);
					XERR_OK_AB(stat);
					break;
				case E_REC_PROP_ESTIMATED_SIZE :
					stat = GetRecJobEstimatedSize(p_job, p_prop_val);
					XERR_OK_AB(stat);
					break;
				default:
					break;
			}
		}
		else
		{
			prog_handle = REC_GetProgHandle(p_job);
			XDEBUG_ASSERT(prog_handle != XPROGHANDLE_ILLEGAL);

            /* TBD - add special handling for duration prop, check IsScehduleInfoAvailable */

			stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle,
				p_job->p_factory->props_table.table[p_prop_info->prop].external_prop,
				p_prop_val);
			XERR_OK_AB(stat);
		}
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

/*---------------------------------------------------------------------------*\
 Description: Implementation of Job virtual functions interface.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Rec_Job_GetInfo (_in_  RCM_JOB		  *this,
                                 _out_ RCM_JOB_INFO   *p_jobInfo)
{
	XDEBUG_DEFINE_FUNC(Rec_Job_GetInfo)

    XSTATUS     stat = X_OK;
	XBOOL				is_null;
	XBOOL				record_strategy = XFALSE;
	XBOOL				is_reminder = XFALSE;
	XLOCATOR_EVENT		locator_event;

    /* recording specific info */
    p_jobInfo->specific_info.recording_info.prog_id = REC_GetProgID(this);
    XDEBUG_HIGH_REPORT_1(0u, "prog id %d \n",
		p_jobInfo->specific_info.recording_info.prog_id );

	if(p_jobInfo->specific_info.recording_info.prog_id == 0xFFFFFFFE)
	{
		p_jobInfo->specific_info.recording_info.prog_id = 0;
	}

	/* find if this a recording or reminder */
	stat = JOB_GetPropBool(this, E_REC_PROP_STRATEGY_RECORD, PROP_USE_ILLEGAL, &record_strategy);
	XERR_OK_AB(stat);

	stat = JOB_GetPropBool(this, E_REC_PROP_IS_REMINDER, PROP_USE_ILLEGAL, &is_reminder);
	XERR_OK_AB(stat);

	if((XFALSE == record_strategy) && (XTRUE == is_reminder))
	{
		/* job is reminder */
		p_jobInfo->specific_info.recording_info.rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_REMINDER;
	}
	else
	{
		/* job is record */
		p_jobInfo->specific_info.recording_info.rec_job_strategy = E_XRCM_REC_JOB_STRATEGY_RECORD;
	}

	stat = Rec_Job_GetEvent (this, &locator_event, &is_null);
	XERR_OK_AB(stat);

	XMW_LOCATOR_MakeFromLocatorEvent(&locator_event, &(p_jobInfo->specific_info.recording_info.locator));
	
    /* common job info */
    stat = JOB_COMMON_GetInfo (this, p_jobInfo);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS REC_GET_ASSOCIATED_DEST (
	_in_   RCM_JOB		   *this,
	_out_  XLOCATOR         *p_dest)
{
	XDEBUG_DEFINE_FUNC(REC_GET_ASSOCIATED_DEST)

    XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	propValue;
	REC_JOB_STRATEGY		rec_job_strategy = E_REC_JOB_STRATEGY_UNDEF;

	if(XFALSE == FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_FG_BG_SUPPORT))
	{
		XDEBUG_ASSERT_ZERO("FG/BG not supported by runtime profile");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = RECORDING_JOB_GetStrategy(this, &rec_job_strategy);
	XERR_AB(stat == X_OK);

	/* If job is FG recording its associated display is retrieved, else NULL
	locator is provided */
	if ((rec_job_strategy == E_REC_JOB_STRATEGY_RECORD) && (REC_IsFg(this) == XTRUE))
	{
		/* set the allocated data for getting Job's locator */
		propValue.value.dataVal.data = (XUCHAR *)p_dest;
		propValue.value.dataVal.length = sizeof(*p_dest);

        stat = JOB_GetProp(this, E_REC_PROP_LOCATOR_DISPLAY, PROP_USE_ILLEGAL, &propValue);
		XERR_OK_AB(stat);
	}
	else
	{
		stat = XMW_LOCATOR_MakeNull(p_dest);
		XERR_OK_AB(stat);
	}

    XDEBUG_EXIT_POINT;

	return stat;
}

/*---------------------------------------------------------------------------*\
 Description: Returns the quota id associated with this job.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS REC_GET_ASSOCIATED_STORAGE (_in_   RCM_JOB     *this,
                                            _out_  void        *p_dest)
{
	XDEBUG_DEFINE_FUNC(REC_GET_ASSOCIATED_STORAGE)

    XSTATUS                 stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_val;

    stat = JOB_GetProp (this, E_REC_PROP_QUOTA_ID, PROP_USE_ILLEGAL, &prop_val);
    *(XQUOTA_ID*)p_dest = prop_val.value.ulongVal;
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
 Description: Returns the content movement state of the job.
 Added the below API for ehdd support
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS REC_GET_DISK_CONTENT_MOVE_STATE (_in_   RCM_JOB     *this,
                                            _out_  void        *p_dest)
{
	XDEBUG_DEFINE_FUNC(REC_GET_DISK_CONTENT_MOVE_STATE)

    XSTATUS                 stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_val;

    /*initializing with the default value*/
    *(XCATALOG_CONTENT_MOVE_STATE*)p_dest = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

    /*it will get the disk content movement state, the value will be of type XCATALOG_CONTENT_MOVE_STATE*/
    stat = JOB_GetProp (this, E_REC_PROP_DISK_CONTENT_STATE, PROP_USE_ILLEGAL, &prop_val);
	XERR_OK_AB(stat);
    *(XCATALOG_CONTENT_MOVE_STATE*)p_dest = prop_val.value.ulongVal;

    XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*\
 Description: Implementation of Job virtual functions interface.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Rec_Job_GetEvent (_in_		RCM_JOB			*this,
                                     _out_  XLOCATOR_EVENT *p_event,
									 _out_   XBOOL			*p_is_null)
{
	XDEBUG_DEFINE_FUNC(Rec_Job_GetEvent)

    XSTATUS              stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	 propValue;

   propValue.dataType = E_PROP_DATA_TYPE_UNDEF;
	*p_is_null = XFALSE;

    propValue.value.dataVal.data = (XUCHAR *)p_event;
    propValue.value.dataVal.length = sizeof(*p_event);

    stat = JOB_GetProp(this, E_REC_PROP_LOCATOR_EVENT, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;

}


/*---------------------------------------------------------------------------*\
 Description: Implementation of Job virtual functions interface .
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS Rec_Job_PrintJob (_in_ RCM_JOB *this)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)this;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_GET_FRONTENDTYPE (
	_in_   RCM_JOB	*p_job,
    _out_  XFRONTEND_TYPE     *p_frontend_type)
{
	XDEBUG_DEFINE_FUNC(REC_GET_FRONTENDTYPE)

	XSTATUS		stat = X_OK;
	JOB_PROP_INFO prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
    XBOOL                   p_is_null;
    XLOCATOR                locator;
    XLOCATOR_EVENT          locator_event;


	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_frontend_type);

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	prop_info.prop = E_REC_PROP_FRONTEND_TYPE;

	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_GO(stat);

	*p_frontend_type = (XFRONTEND_TYPE)prop_value.value.ulongVal;

    /*in some case NIT information will not be available ,  by default XINVALID_FRONTEND
    will be set, so we will have to query the front end type from core and set it,
    below is the change for that*/
    if(*p_frontend_type == XINVALID_FRONTEND)
    {
      stat =  Rec_Job_GetEvent(p_job,&locator_event,&p_is_null);
      XERR_OK_GO(stat);

      XMW_LOCATOR_MakeFromLocatorEvent(&locator_event, &locator);

      stat = XMW_LOCATOR_GetFrontEndType (&locator, p_frontend_type);
      XERR_OK_GO(stat);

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


/*---------------------------------------------------------------------------*\
  Description: Returns the value of an internal properties which are derived from
                E_XCATALOG_PROP_EVENT_STATUS catalog property.
  Parameters:
    - internalProp: the required internal property
    - p_propVal:    the returned property value
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetEventStatusProp (_in_ RCM_JOB * const this,
                                    _in_ int internalProp,
                                    _out_ RCM_JOB_PROPERTY_VALUE *p_propVal)
{
	XDEBUG_DEFINE_FUNC(GetEventStatusProp)

    XSTATUS stat = X_OK;
	char	propName[MAX_PROP_NAME_LENGTH];
	JOB_PROP_INFO internal_prop_info;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_USE_ASSIGNMENT					*p_use;
	RCM_RESOURCE_IDENTIFIER				res_id = {
		F_RCM_RESOURCE_TYPE_DISK, RCM_HOST_ID_ILLEGAL,
			RCM_RESOURCE_INSTANCE_ID_ILLEGAL
	};
    XBOOL   no_openCredit = XFALSE;
    XBOOL   has_fixedDisk = XFALSE;

	XDEBUG_HIGH_REPORT_1(0u, "internalProp = %d",internalProp);

	internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	internal_prop_info.prop = E_REC_PROP_IS_TEMP;
    stat = JOB_COMMON_GetCachedProperty(this, &internal_prop_info, p_propVal);
    XERR_OK_AB(stat);

	if (p_propVal->value.boolVal == XFALSE)
	{
		/* Job is not a temp catalog entry */
		internal_prop_info.prop = E_REC_PROP_EVENT_STATUS;
        stat = JOB_COMMON_GetCachedProperty(this, &internal_prop_info, p_propVal);

		switch (internalProp)
		{
		case E_REC_PROP_IS_STORED:
			strcpy(propName, "STORED");

			/* init value */
            p_propVal->value.boolVal = XFALSE;

			stat = JOB_GetCurrentAssignment(this, &assignment);
			XERR_OK_AB(stat);

			stat = RESOURCES_SET_FindResource(&assignment, &res_id, &p_resource);
			XERR_OK_AB(stat);

			if(p_resource)
			{
                stat = RESOURCE_FindUse(p_resource,
                                        E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE,
                                        &p_use);
				XERR_OK_AB(stat);

				if((p_use == XNULL) ||
					(p_use->state == E_RCM_USE_ASSIGNMENT_STATE_RELEASING))
                {
                    no_openCredit = XTRUE;
				}
                stat = RESOURCE_FindUse(p_resource,
                                        E_RCM_USE_TYPE_DISK_SPACE,
                                        &p_use);
				XERR_OK_AB(stat);

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
				if(p_use == XNULL)
				{
					XRCM_JOB_HANDLE handle;

					stat = JOB_GetHandle(this, &handle);
					XERR_OK_AB(stat);

					XDEBUG_LOW_REPORT_1(0u, "Job 0x%x with disk instance without disk space use",
						handle);
				}
#endif
				/* CQ 100853 - it is possible that the disk space use is completely released
				before the OC is released therefore p_use may be null. In this case it is
				identical to the case fix disk is in releasing */
				if (p_use != XNULL && p_use->state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)
                {
                    /* CQ 92772 - make sure event losing resources before
                      entering body state will not be considered stored  */
                    has_fixedDisk = XTRUE;
                }
                if ( no_openCredit && has_fixedDisk ) {
                    p_propVal->value.boolVal = XTRUE;
                }
			}

			/*
			if((result == XFALSE) &&
				(p_propVal->value.ulongVal == E_XEVENT_STAT_RECORDED ||
				p_propVal->value.ulongVal == E_XEVENT_STAT_PARTIAL_RECORDED))
			{
				result = XTRUE;
			}
			*/

			break;
		case E_REC_PROP_IS_ACTIVE:
			strcpy(propName, "ACTIVE");
			if (p_propVal->value.ulongVal == E_XEVENT_STAT_RECORDING ||
				p_propVal->value.ulongVal == E_XEVENT_STAT_PARTIAL_RECORDING)
			{
				p_propVal->value.boolVal = XTRUE;
			}
			else
			{
				p_propVal->value.boolVal = XFALSE;
			}
			break;
		default:
			XDEBUG_ASSERT_ZERO("not supposed to be called with other props");
			break;
		}

		XDEBUG_HIGH_REPORT_2(0u, "job found %s %s",
		((p_propVal->value.boolVal == XTRUE) ? "" : "NOT"),
		propName);

	} /* if (job is not temp) */
	else
	{
		p_propVal->value.boolVal = XFALSE;
		XDEBUG_HIGH_REPORT_0(0u, "job is TEMP");
	} /* Job is temporary */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS GetRecJobEstimatedSize(_in_ RCM_JOB * const this,
                                    _out_ RCM_JOB_PROPERTY_VALUE *p_propVal)
/*!<
  \Description: Returns the estimated size of a recording job, see
				XCATALOG_GetProgramSize in xtv1_037.h for details.
  \Parameters:
      \- this : The job which size is estimated.
      \- p_propVal : Place holder for result.
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetRecJobEstimatedSize)

	XSTATUS stat;

	XPROGHANDLE prog_handle;

	RCM_JOB_TYPE		job_type;

	stat = JOB_GetType (this, &job_type);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(job_type == E_RCM_JOB_TYPE_RECORDING);

	/* Set program handle */
	prog_handle = REC_GetProgHandle(this);

    stat = RCM_DB_PROVIDER_GetApproxRemainingEventSize(this->db_handle, prog_handle,
                                            &(p_propVal->value.ulongVal));
	XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "Event estimated size is %d", p_propVal->value.ulongVal);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS UpdateInstanceIdInCurrentJobAssignment(
								_in_	RCM_JOB				*p_job,
								_in_    XQUOTA_ID			target_quota)
{
	XDEBUG_DEFINE_FUNC(UpdateInstanceIdInCurrentJobAssignment)

	XSTATUS								stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	current_assignment_set;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_RESOURCE_INSTANCE_ID			target_instance_id;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	XRCM_JOB_HANDLE						job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	new_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO 			info;
	XQUOTA_ID							quota_id = XQUOTA_ID_ILLEGAL;

	/* Find the disk-instance assigned to the job */
	stat = JOB_GetCurrentAssignment(p_job, &current_assignment_set);
	XERR_AB( stat==X_OK );

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	resource_id.host_id = RCM_SINGLE_HOST;
	resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;
	stat = RESOURCES_SET_FindResource(&current_assignment_set, &resource_id, &p_resource);
	XERR_OK_AB(stat);
	if(p_resource != XNULL)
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
			stat = DF_GetInstanceOnSameDisk(p_resource->resource_identifier.instance_id,target_quota, &target_instance_id);
			XERR_OK_AB(stat);

			p_resource->resource_identifier.instance_id = target_instance_id;
			/* set request for specific instance, after this function the new instace will be in required state */
			stat = JOB_SetInstanceRequirement(p_job, p_resource, XTRUE);
			XERR_OK_AB(stat);

			/*Assign resource again */
			RCM_AssignJobResources(job_handle, &new_assignment,&result,&info);
			XERR_OK_AB(stat);

			XDEBUG_LOW_REPORT_1(0u, "After update resource instance id for job 0x%x", job_handle);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			RESOURCES_SET_Print(&new_assignment);
#endif
		}
		else
		{
			XDEBUG_LOW_REPORT_2(0u, "Current quota of job 0x%x is %d",job_handle,quota_id);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u, "First time of setting quota id %d for job 0x%x, has no disk assignment",target_quota, job_handle);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS UpdateInstanceIdInTransferJobAssignment(
								_in_	RCM_JOB				*p_job,
								_in_    XQUOTA_ID			target_quota)
{
	XDEBUG_DEFINE_FUNC(UpdateInstanceIdInTransferJobAssignment)

	XSTATUS								stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	current_assignment_set;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_RESOURCE_INSTANCE_ID			target_instance_id;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	XRCM_JOB_HANDLE						job_handle;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	new_assignment;
	RCM_ASSIGNMENT_REQUEST_STATUS		result;
	RCM_JOB_FAIL_REASON_INFO 			info;
    DISK_CAPABILITY_FLAG                capability_flag = E_DISK_CAPABILITY_FLAG_UNDEF;

	/* Find the disk-instance assigned to the job */
	stat = JOB_GetCurrentAssignment(p_job, &current_assignment_set);
	XERR_AB( stat==X_OK );

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	resource_id.host_id = RCM_SINGLE_HOST;
	resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;
	stat = RESOURCES_SET_FindResource(&current_assignment_set, &resource_id, &p_resource);
	XERR_OK_AB(stat);
	if(p_resource != XNULL)
	{
		/* Check that current instance capability is internal */
		stat = DF_GetInstanceCapability(p_resource->resource_identifier.instance_id, &capability_flag);
		XERR_OK_AB(stat);

		if (capability_flag == E_DISK_CAPABILITY_FLAG_INTERNAL)
		{
			XDEBUG_LOW_REPORT_1(0u, "Before update resource instance id for job 0x%x", job_handle);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			RESOURCES_SET_Print(&current_assignment_set);
#endif

			/* Find the disk-instance of the user-quota on the job's physical disk */
			stat = DF_GetInstanceOnExternalDisk(target_quota, &target_instance_id);
			XERR_OK_AB(stat);

			p_resource->resource_identifier.instance_id = target_instance_id;
			/* set request for specific instance, after this function the new instace will be in required state */
			stat = JOB_SetInstanceRequirement(p_job, p_resource, XTRUE);
			XERR_OK_AB(stat);

			/*Assign resource again */
			RCM_AssignJobResources(job_handle, &new_assignment,&result,&info);
			XERR_OK_AB(stat);

			XDEBUG_LOW_REPORT_1(0u, "After update resource instance id for job 0x%x", job_handle);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			RESOURCES_SET_Print(&new_assignment);
#endif
		}
		else
		{
            //XDEBUG_ASSERT(capability_flag == E_DISK_CAPABILITY_FLAG_INTERNAL);
			XDEBUG_LOW_REPORT_0(0u, "job which needs to be updated has already assigned with external disk instance id, so update is not required ");
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u, "First time of setting quota id %d for job 0x%x, has no disk assignment",target_quota, job_handle);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS HandleCatalogPropUpdate (
	_in_	RCM_JOB				*p_job,
	_in_    int                 catalog_prop,
	_out_	JOB_PRIORITY_CHANGE *p_priority_change)
{
    XDEBUG_DEFINE_FUNC(HandleCatalogPropUpdate)

	XSTATUS					stat = X_OK;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XBOOL                   bool_val;
	int						internal_prop;
	JOB_PRIORITY_CHANGE		change = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	XPROGHANDLE				prog_handle;
	JR_REQUIREMENT_ID		new_req_id;
	XBOOL					req_change = XFALSE;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XRCM_JOB_HANDLE			job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	stat = JOB_GetHandle (p_job, &job_handle);
	XERR_OK_GO(stat);
#endif

	prog_handle = REC_GetProgHandle(p_job);
	XDEBUG_ASSERT(prog_handle != XPROGHANDLE_ILLEGAL);

    stat = JOB_FACTORY_ConvertToInternalProp(p_job->p_factory,
                                             catalog_prop, &internal_prop);
    XERR_OK_AB(stat);

    if ( (internal_prop != PROP_ID_ILLEGAL) &&
          (p_job->p_factory->props_table.table[internal_prop].cache_offset
            != ILLEGAL_CACHE_OFFSET) )
	{
		/* if a valid and cached prop */
		if(p_job->p_factory->props_table.table[internal_prop].prop_type ==
			E_PROP_DATA_TYPE_XDATA)
		{
			change = E_JOB_PRIORTY_EFFECT_UNKNOWN;

			prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
			prop_info.prop = internal_prop;
			prop_value.dataType = E_PROP_DATA_TYPE_XDATA;
			stat = JOB_COMMON_GetXdataPropertyInfo(p_job,
												   &prop_info,
												   &prop_value.value.dataVal);
			XERR_OK_AB(stat);

			stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
			XERR_OK_AB(stat);
		}
		else
		{
			stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
			XERR_OK_AB(stat);

			if ( (internal_prop == E_REC_PROP_INTERNAL_RECORD_STATUS) &&
				(prop_value.value.ulongVal != E_INTERNAL_REC_STOP_REQ) )
			{
				stat = JOB_SetPropBool(p_job, E_REC_PROP_STOPPED_WITHOUT_FORGO, PROP_USE_ILLEGAL, XFALSE);
				XERR_OK_AB(stat);
			}

			if ( (internal_prop == E_REC_PROP_INTERNAL_RECORD_STATUS) &&
				(prop_value.value.ulongVal == E_INTERNAL_REC_RECORDED) )
			{
				stat = JOB_SetPropBool(p_job, E_REC_PROP_MOVING_TO_RECORDED, PROP_USE_ILLEGAL, XFALSE);
				XERR_OK_AB(stat);
			}

			/* Set the requiremnt before the change of property since
			SetInternalProperty may change 'in' params */
			if ( (internal_prop == E_REC_PROP_INTERNAL_RECORD_STATUS) &&
				(prop_value.value.ulongVal > E_INTERNAL_REC_RECORDING) )
			{
				req_change = XTRUE;
			}

			prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
			prop_info.prop = internal_prop;
			prop_info.propItemHandle = PROP_USE_ILLEGAL;

			stat = SetInternalProperty(p_job, &prop_info, &prop_value, &change);
			XERR_OK_AB(stat);

			if (internal_prop == E_REC_PROP_INTERNAL_RECORD_STATUS)
			{
				/* Record status changed --> Do not override requirement */
				stat = JOB_SetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT, PROP_USE_ILLEGAL, XFALSE);
				XERR_OK_AB(stat);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
				XDEBUG_LOW_REPORT_1(0u, "Stopping override of job 0x%x", job_handle);
#endif
			}

			if(req_change)
			{
				/* Update the requirement according the needed requirement right now. */
				stat = REC_GET_REQUIREMENT_ID(p_job, &new_req_id);
				XERR_OK_AB(stat);

				stat = JOB_SetRequirementId (p_job, new_req_id);
				XERR_OK_AB(stat);
			}

		}

		if (p_priority_change)
		{
			*p_priority_change = change;
		}
	}

	switch (catalog_prop) {
	/* CQ87640 - mark jobs that are about to be deleted */
		case E_XCATALOG_PROP_IS_DELETED:
		stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
		XERR_OK_AB(stat);

		if (prop_value.value.boolVal == XTRUE)
		{
			/* Set the property of the job so RCM will know how to treat this job
			until it will be removed from catalog.*/
			stat = JOB_SetPropBool(p_job, E_REC_PROP_REMOVING, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
			stat = JOB_SetPropBool(p_job, E_REC_PROP_INVISIBLE, PROP_USE_ILLEGAL, XTRUE);
			XERR_OK_AB(stat);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x should be removed from catalog", job_handle);
#endif
		}
			break;
		case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
			stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
			XERR_OK_AB(stat);
			if (prop_value.value.ulongVal != E_INTERNAL_REC_NONE)
			{
				stat = JOB_GetPropBool(p_job, E_REC_PROP_REMOVING, PROP_USE_ILLEGAL, &bool_val);
				XERR_OK_AB(stat);

				if (bool_val != XTRUE)
				{
					/* If the record status of this job has been changed to a valid
					   value and it is not a "to be deleted" job then this job is no
					   longer invisible and should participate in conflicts etc. */
					stat = JOB_SetPropBool(p_job, E_REC_PROP_INVISIBLE, PROP_USE_ILLEGAL, XFALSE);
					XERR_OK_AB(stat);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
					XDEBUG_LOW_REPORT_1(0u, "job 0x%x no longer invisible", job_handle);
#endif
				}
			}
			break;
		case E_XCATALOG_PROP_INTERNAL_REMIND_STATUS:
			stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
			XERR_OK_AB(stat);
			if (prop_value.value.ulongVal != E_INTERNAL_REM_NONE)
			{
				stat = JOB_GetPropBool(p_job, E_REC_PROP_REMOVING, PROP_USE_ILLEGAL, &bool_val);
				XERR_OK_AB(stat);

				if (bool_val != XTRUE)
				{
					/* If the remind status of this job has been changed to a valid
					   value and it is not a "to be deleted" job then this job is no
					   longer invisible and should participate in conflicts etc. */
					stat = JOB_SetPropBool(p_job, E_REC_PROP_INVISIBLE, PROP_USE_ILLEGAL, XFALSE);
					XERR_OK_AB(stat);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
					XDEBUG_LOW_REPORT_1(0u, "job 0x%x no longer invisible", job_handle);
#endif
				}
			}
			break;
		case E_XCATALOG_PROP_SAVE_FROM_RB:
			/* Recordings in RB change their internal record status only when
			RB is stopped. If RCM sent an instruction to stop a recording that
			is part of RB we will acknowledge that instruction is read by
			this property. Its value doesn't matter for unsetting the
			E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT flag */
			stat = JOB_SetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT, PROP_USE_ILLEGAL, XFALSE);
			XERR_OK_AB(stat);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			XDEBUG_LOW_REPORT_1(0u, "Stopping override of job 0x%x", job_handle);
#endif
			break;
		case E_XCATALOG_PROP_DISK_QUOTA_ID:
			stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
			XERR_OK_AB(stat);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			XDEBUG_LOW_REPORT_2(0u, "Job 0x%x new quota Id is %d",job_handle,prop_value.value.ulongVal);
#endif

			/* If XQUOTA_USER_ID is updated then RCM might need to update the assigned instance id.
              In NDSqc00173612 the problem was that saved event fro metwork to user, still have
              instance id that represent network quota, and thus they were filtered out in disk conflict*/

			if ( prop_value.value.ulongVal == XQUOTA_ID_USER )
			{
				stat = UpdateInstanceIdInCurrentJobAssignment(p_job,prop_value.value.ulongVal);
				XERR_OK_AB(stat);
			}
			break;
            case E_XCATALOG_PROP_CONTENT_MOVE_STATE:
                stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, catalog_prop, &prop_value);
                XERR_OK_AB(stat);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
                XDEBUG_LOW_REPORT_2(0u, "Job 0x%x new quota Id is %d",job_handle,prop_value.value.ulongVal);
#endif

                if ( prop_value.value.ulongVal == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE )
                {
                    memset(&prop_value,0,sizeof(RCM_JOB_PROPERTY_VALUE));
                    /*get the disk quota id to on which the job is transferred*/
                    stat = REC_GetCatalogProperty(p_job->db_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &prop_value);
                    XERR_OK_AB(stat);

                    stat = UpdateInstanceIdInTransferJobAssignment(p_job,prop_value.value.ulongVal);
                    XERR_OK_AB(stat);
                }
			break;


		default:
			break;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*
 Description: Sets new value of a cached property, returns whether the change
              may affect the priority of the job.
*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetInternalProperty(
	_in_	RCM_JOB					*p_job,
	_in_	JOB_PROP_INFO			*p_prop_info,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_prop_val,
	_out_	JOB_PRIORITY_CHANGE		*p_priority_change)
{
    XDEBUG_DEFINE_FUNC(SetInternalProperty)

	XSTATUS					stat = X_OK;
    REC_JOB_STRATEGY        old_strategy;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_prop_info->propType == E_JOB_PROP_TYPE_INTERNAL);
	XDEBUG_ASSERT(p_prop_val);

    /* internal numeral properties are set by the setPropNumber with ulong value,
     * make sure the correct value is used */
    CastPropValue(p_job, p_prop_info, p_prop_val);


#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
	RCM_JOB_PROPERTY_VALUE  old_value;

    old_value.dataType = E_PROP_DATA_TYPE_UNDEF;
    stat = JOB_COMMON_GetCachedProperty(p_job, p_prop_info, &old_value);
    XERR_OK_AB(stat);

    REC_TRACE_REC_STATE(p_job, p_prop_info, &old_value, p_prop_val);
	}
#endif

    /* Caching strategy of job before the update */
    stat = RECORDING_JOB_GetStrategy(p_job, &old_strategy);
    XERR_OK_AB(stat);

	stat = JOB_COMMON_SetCachedProperty(p_job, p_prop_info, p_prop_val);
	XERR_OK_AB(stat);

    stat = REC_UpdateCachedStrategy((REC_JOB *)p_job);
    XERR_OK_AB(stat);

    /* if priority effect is needed */
    if(p_priority_change) {

        /* init value */
        *p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;

        /* he updated property may effect the priority */
        if( REC_IsPropAffectPriority(p_prop_info->prop))
        {
            stat = REC_GetJobPriorityChange(p_job,
                                            old_strategy,
                                            p_priority_change);
        }
    }

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*
 Description: Returns whether the change may affect the priority of the job.
*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS REC_GetJobPriorityChange(
        _in_    RCM_JOB                 *p_job,
        _in_    REC_JOB_STRATEGY        old_strategy,
        _out_   JOB_PRIORITY_CHANGE     *p_priority_change)
{
    XDEBUG_DEFINE_FUNC(REC_GetJobPriorityChange)

	XSTATUS					stat = X_OK;
    REC_JOB_STRATEGY        new_strategy;
    RCM_JOB_PROPERTY_VALUE  prop_value;
    XBOOL                   is_interesting = XFALSE;

    /* init value */
    *p_priority_change = E_JOB_PRIORTY_EFFECT_UNCHANGED;

    stat = RECORDING_JOB_GetStrategy(p_job, &new_strategy);
    XERR_OK_AB(stat);

    if ( new_strategy == E_REC_JOB_STRATEGY_RECORD )
    {
        /* otherwise: reminder, invisible, dummy RB etc. are not interesting */
        is_interesting = XTRUE;
    }

    /* check only changes to startegy and recording changes */
    if ( (new_strategy != old_strategy) || is_interesting)
    {
        stat = JOB_GetProp(p_job, E_REC_PROP_INTERNAL_RECORD_STATUS,
                            PROP_USE_ILLEGAL, &prop_value);
        XERR_OK_AB(stat);

        if(prop_value.value.ulongVal >= E_INTERNAL_REC_TO_RECORD &&
            prop_value.value.ulongVal <= E_INTERNAL_REC_RECORDING)
        {
            /* Jobs in active internal record state are interesting */
            *p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
        }
        else
        {
            /* Jobs that are scheduled to start soon are also interesting */
            XTIME current;

            stat = TDATE_GetCurrent(&current);
            if(stat != X_OK)
            {
                stat = X_OK;
                *p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
            }
            else
            {
                /* If time is ready ... */
                stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_value);
                XERR_OK_AB(stat);

                /* If the job is about to start soon */
                if(prop_value.value.ulongVal < (current.time + FF_TIME_PERIOD + FF_MARGIN) &&
                    prop_value.value.ulongVal >= current.time)
                {
                    *p_priority_change = E_JOB_PRIORTY_EFFECT_UNKNOWN;
                }
            }/* endif time is valid */
        }/* endif not in recording status */
    }/* endif interesting change */

    XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS CastPropValue(
            _in_    RCM_JOB                 *p_job,
            _in_    JOB_PROP_INFO           *p_prop_info,
            _in_    RCM_JOB_PROPERTY_VALUE  *p_prop_val)
{
	XDEBUG_DEFINE_FUNC(CastPropValue)

    JOB_PROP_DESC  *p_prop_desc = XNULL;
    XULONG         ulongVal;

    ulongVal = p_prop_val->value.ulongVal;
	p_prop_desc = &p_job->p_factory->props_table.table[p_prop_info->prop];

    switch ( p_prop_desc->prop_type ) {

        case E_PROP_DATA_TYPE_USHORT:
            p_prop_val->value.ushortVal = (XUSHORT)ulongVal;
            break;
        case E_PROP_DATA_TYPE_SHORT:
            p_prop_val->value.shortVal = (XSHORT)ulongVal;
            break;
        default:
            break;
    }

    return X_OK;
}

/*===========================================================================*/
PRVFUNC XPROGRAM_ID	REC_GetProgID(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(REC_GetProgID)

	XSTATUS					stat = X_OK;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	prop_info.prop = E_REC_PROP_PROG_ID;

	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		return XPROGRAM_ID_ILLEGAL;
	}

	return prop_value.value.ulongVal;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
	_in_        int                            num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num)
{
	XDEBUG_DEFINE_FUNC(REC_FILTER_SORT_ASSIGN_OPTIONS)

	XDEBUG_ASSERT(p_options_num);

	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config;
	p_rcm_un_used_var = (char*)p_assign_options;

	*p_options_num = num_of_assignments;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_STOP_CHECKING_CONFIG(
			_in_			RCM_JOB *p_job,
			_in_			RM_CONFIG_STAT  *p_config_status,
			_out_			XBOOL           *p_stop_check)
{
	/* Next lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;
	p_rcm_un_used_var = (char*)p_config_status;

	*p_stop_check = XTRUE;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS REC_GET_REQUIREMENT_ID(
	_in_	RCM_JOB				*p_job,
	_out_	JR_REQUIREMENT_ID	*p_requirement_id)
{
	XDEBUG_DEFINE_FUNC(REC_GET_REQUIREMENT_ID)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	JOB_PROP_INFO           prop_info;
    XBOOL                   is_temp;
    XBOOL                   is_monitored;
    XBOOL                   bool_val;
	REC_JOB_STRATEGY		strategy;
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

	/* Override requirement and set it as current assignment */
	stat = JOB_GetPropBool(p_job, E_REC_PROP_REQUIRE_CURRENT_ASSIGNMENT,
        PROP_USE_ILLEGAL, &bool_val);
	XERR_OK_AB(stat);
	if(bool_val == XTRUE)
	{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_1(0u, "Overriding requirement for job 0x%x - require current assignment", job_handle);
#endif
		*p_requirement_id = E_JR_REQUIREMENT_ID_CURRENT_ASSIGNMENT;
		return stat;
	}

	/* If an instruction to remove this recording from the catalog or to make
	it ghost has been sent the requirement of the job should be empty.*/
	stat = JOB_GetPropBool(p_job, E_REC_PROP_INVISIBLE,
		PROP_USE_ILLEGAL, &bool_val);
	XERR_OK_AB(stat);

	if(bool_val == XTRUE)
	{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_1(0u, "Job 0x%x is invisible.", job_handle);
#endif
		return stat;
	}

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_TEMP, PROP_USE_ILLEGAL, &is_temp);
	XERR_OK_AB(stat);

    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MONITORED, PROP_USE_ILLEGAL, &is_monitored);
	XERR_OK_AB(stat);

    if(is_temp && !is_monitored)
	{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_1(0u, "Job 0x%x is TEMP", job_handle);
#endif
		return stat;
	}

	/* Check the record status, we use the internal record status to be most updated
	with PSC. */
	prop_info.prop = E_REC_PROP_INTERNAL_RECORD_STATUS;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	switch(prop_value.value.ulongVal)
	{
	case E_INTERNAL_REC_TO_RECORD:
	case E_INTERNAL_REC_START_REQ:
	case E_INTERNAL_REC_RECORDING:

		stat = RECORDING_JOB_GetStrategy(p_job, &strategy);
		XERR_OK_AB(stat);

		switch(strategy)
		{
		case E_REC_JOB_STRATEGY_TOGGLED_OFF:
			*p_requirement_id = E_JR_REQUIREMENT_ID_DISK_FIX;
			stat = REC_SetDiskRequirementForStoredJob(p_job);
			break;
		case E_REC_JOB_STRATEGY_RECORD:
			*p_requirement_id = REC_GetRequirementAccordingState(p_job);
			break;
		case E_REC_JOB_STRATEGY_RB_DUMMY:
			*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
			XDEBUG_WARNING_1(0u, "Job 0x%x is RB dummy",job_handle);
#endif
			break;

		default:
			XDEBUG_ERROR_1(0u, "Unexpected strategy %d",strategy);
			XDEBUG_ASSERT_ZERO("Unexpected strategy");
			break;

		}

		break;

	case E_INTERNAL_REC_STOP_REQ:
	case E_INTERNAL_REC_RECORDED:
		*p_requirement_id = E_JR_REQUIREMENT_ID_DISK_FIX;

		stat = REC_SetDiskRequirementForStoredJob(p_job);
		break;

	case E_INTERNAL_LIVE_CHANNEL:
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_1(0u, "Job 0x%x with empty requirement because E_INTERNAL_LIVE_CHANNEL",
			job_handle);
#endif
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
		break;
	case E_INTERNAL_REC_NONE:
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_1(0u, "Job 0x%x with empty requirement id because E_INTERNAL_REC_NONE",
			job_handle);
#endif
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
		break;
	default:
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_LOW_REPORT_2(0u, "Job 0x%x with unknown internal state %d ",
			job_handle,	prop_value.value.ulongVal);
#endif
		break;
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_3(0u, "Job 0x%x, Internal state is %d JR_REQ_ID is %d ",
		job_handle, prop_value.value.ulongVal, *p_requirement_id);
#endif

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_requirement_id = E_JR_REQUIREMENT_ID_EMPTY;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	REC_GetPoi(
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
	XDEBUG_DEFINE_FUNC(REC_GetPoi)

	XSTATUS					stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	prop_value;
	XRCM_JOB_HANDLE			job_handle;
	XULONG					start_time = 0;
	XULONG					duration = 0;
	REC_JOB_STRATEGY		strategy;
    XBOOL                   isTemp;
	XTIME					current_time;

	/* safe init */

	XDEBUG_ASSERT(FW_CFG_FUNCS_GetConfigFlagState(E_FW_CONFIG_FLAG_JOB_MONITORING));

	XDEBUG_ASSERT(p_poi_set);
	XDEBUG_ASSERT(p_poi_set->pois_list);
	p_poi_set->actual_pois_num = 0;

	/* Find the job handle */
	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);

	/* If the job is in temp mode return no poi*/
    stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_TEMP, PROP_USE_ILLEGAL, &isTemp);
	XERR_OK_AB(stat);
    if ( isTemp == XTRUE )
	{
		XDEBUG_HIGH_REPORT_1(0u, "job [0x%x] is temp and has no POIs", job_handle);
		return X_OK;
	}

	stat = RECORDING_JOB_GetStrategy(p_job, &strategy);
	XERR_OK_AB(stat);

	if(strategy != E_REC_JOB_STRATEGY_RECORD)
	{
		XDEBUG_HIGH_REPORT_2(0u, "job [0x%x] strategy is not RECORD and has no POIs (strategy = %d)",
			job_handle, strategy);
		return X_OK;
	}

	/* Find the start time */
    stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_value);
	XERR_OK_AB(stat);
    start_time = prop_value.value.ulongVal;
	p_poi_set->pois_list[0].time = start_time;
	p_poi_set->pois_list[0].type = E_POI_TYPE_START_BODY;

	/* Find the duration time */
    stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &prop_value);
	XERR_OK_AB(stat);
	/* duration is in milli */
	duration = prop_value.value.ulongVal/1000;

	/* if the start or duration are illegal, the job is in init stage and
	should be ignored */
	if(start_time != 0 && duration != 0)
	{
		XDEBUG_ASSERT(p_poi_set->pois_list_size >= 2);

		p_poi_set->pois_list[0].job = job_handle;
		p_poi_set->pois_list[0].time = start_time;
		p_poi_set->pois_list[0].type = E_POI_TYPE_START_BODY;

		p_poi_set->pois_list[1].job = job_handle;
		p_poi_set->pois_list[1].time = start_time + duration;
		p_poi_set->pois_list[1].type = E_POI_TYPE_END_BODY;

		p_poi_set->actual_pois_num = 2;

		stat = TDATE_GetCurrent(&current_time);
		if(stat != X_OK)
		{
			XDEBUG_WARNING_1(0u, "time is not available job 0x%x ignores EIT",
				job_handle);
			stat = X_OK;
		}
		else
		{
			stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);

			if(prop_value.value.ucharVal == E_RECORD_STATE_BODY)
			{
				if(current_time.time < start_time)
				{
					/* If job is in BODY, but its SKEVT start did not arrive yet,
					it is because early EIT */
					p_poi_set->pois_list[0].time = current_time.time;

					XDEBUG_LOW_REPORT_1(0u, "Job 0x%x updates its start due to early EIT",
						job_handle);
				}
				else if(type == E_POI_SET_TYPE_LATE_EIT_EXTENSION &&
					p_poi_set->pois_list[1].time <= current_time.time)
				{
					/* Modify the end point according the EIT only if EIT extension
					is requird */
					p_poi_set->pois_list[1].time = current_time.time + LATE_EIT_EXTENSION;

					XDEBUG_LOW_REPORT_1(0u, "Job 0x%x updates its end due to late EIT",
						job_handle);
				}
			}/* endif job in BODY */
		}/* endif valid time */
	}
	else
	{
		XDEBUG_HIGH_REPORT_3(0u, "job [0x%x] has no POIs start: %d duration: %d",
			job_handle, start_time, duration);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC	JR_REQUIREMENT_ID REC_GetRequirementAccordingState(
	_in_	RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(REC_GetRequirementAccordingState)

	XSTATUS								stat = X_OK;
	RCM_JOB_PROPERTY_VALUE				prop_value;
	JOB_PROP_INFO						prop_info;
	JR_REQUIREMENT_ID					result = E_JR_REQUIREMENT_ID_EMPTY;

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	prop_info.prop = E_REC_PROP_RECORD_STATE;
	stat = JOB_COMMON_GetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	switch(prop_value.value.ucharVal)
	{
	case E_RECORD_STATE_PRE_TUNE:
	case E_RECORD_STATE_SGT:
	case E_RECORD_STATE_BODY:
	case E_RECORD_STATE_EGT:
	case E_RECORD_STATE_PAST_EGT:
		result = E_JR_REQUIREMENT_ID_TUNER_DISK_OC;
		/* if a specific disk-instance is already assigned for this event in the catalog - set it in the job's requirements */
		stat = REC_SetDiskRequirementForStoredJob(p_job);
		break;
	case E_RECORD_STATE_STOPPING:
	case E_RECORD_STATE_STOPPED:
		XDEBUG_ASSERT_ZERO("THis record state has to be assert by Cperl");
		break;
	default:
		XDEBUG_WARNING_1(0u, "%d is an irrelevant record state", prop_value.value.ucharVal);
	}

	XDEBUG_EXIT_POINT;

	return result;
}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
/*===========================================================================*/
PRVFUNC	void REC_TraceRecordState(
	_in_	RCM_JOB					*p_job,
	_in_	JOB_PROP_INFO			*p_prop_info,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_old_value,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_new_value)
{
	XDEBUG_DEFINE_FUNC(REC_TraceRecordState)

	XSTATUS			stat = X_OK;
	XRCM_JOB_HANDLE	job_handle;

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	sprintf(RecJobStateDescription, "job 0x%lx ", job_handle);

	switch(p_prop_info->prop)
	{
	case E_REC_PROP_EVENT_STATUS:

		if(p_old_value->dataType != E_PROP_DATA_TYPE_UNDEF &&
			p_old_value->value.ulongVal == p_new_value->value.ulongVal)
		{
			return;
		}

		strcat(RecJobStateDescription, "becomes ");

		switch(p_new_value->value.ulongVal)
		{
		case E_XEVENT_STAT_RECORDED:
		case E_XEVENT_STAT_PARTIAL_RECORDED:
			strcat(RecJobStateDescription, "STORED");
			break;
		case E_XEVENT_STAT_FAILED_RECORDING:
			strcat(RecJobStateDescription, "FAILED");
			break;
		default:
			return;
		}

		break;

	case E_REC_PROP_RECORD_STATE:

		if(p_old_value->dataType == E_PROP_DATA_TYPE_UNDEF)
		{
			strcat(RecJobStateDescription, "state set to ");
			REC_StateToString(p_new_value->value.ucharVal, RecJobStateName);
			strcat(RecJobStateDescription, RecJobStateName);
		}
		else
		{
			if(p_old_value->value.ucharVal == p_new_value->value.ucharVal)
			{
				return;
			}

			strcat(RecJobStateDescription, "from ");
			REC_StateToString(p_old_value->value.ucharVal, RecJobStateName);
			strcat(RecJobStateDescription, RecJobStateName);
			strcat(RecJobStateDescription, " to ");
			REC_StateToString(p_new_value->value.ucharVal, RecJobStateName);
			strcat(RecJobStateDescription, RecJobStateName);
		}
		break;

	default:
		return;
	}

	XDEBUG_LOW_REPORT_1(0u, "%s", RecJobStateDescription);

	XDEBUG_EXIT_POINT;

	return;
}

/*===========================================================================*/
PRVFUNC	void REC_StateToString(
	_in_	XUCHAR	state,
	_out_	char	str[])
{
	switch(state)
	{
	case E_RECORD_STATE_UNDEF:
		strcpy(str, "UNDEF");
		break;
	case E_RECORD_STATE_PRE_TUNE:
		strcpy(str, "PTT");
		break;
	case E_RECORD_STATE_SGT:
		strcpy(str, "SGT");
		break;
	case E_RECORD_STATE_SREX:
		strcpy(str, "SREX");
		break;
	case E_RECORD_STATE_BODY:
		strcpy(str, "BODY");
		break;
	case E_RECORD_STATE_EREX:
		strcpy(str, "EREX");
		break;
	case E_RECORD_STATE_EGT:
		strcpy(str, "EGT");
		break;
	case E_RECORD_STATE_PAST_EGT:
		strcpy(str, "PAST EGT");
		break;
	case E_RECORD_STATE_STOPPING:
		strcpy(str, "STOPPING");
		break;
	case E_RECORD_STATE_STOPPED:
		strcpy(str, "STOPPED");
		break;
	default:
		sprintf(str, "UNKNOWN(%d)", state);
		break;
	}
}
#endif

/*===========================================================================*/
PRVFUNC	XBOOL REC_IsPropAffectPriority(_in_	int prop)
{
	XDEBUG_DEFINE_FUNC(REC_IsPropAffectPriority)

	switch(prop)
	{
	case E_REC_PROP_START_TIME:
	case E_REC_PROP_DURATION:
	case E_REC_PROP_EVENT_STATUS:
	case E_REC_PROP_RECORD_STATE:
	case E_REC_PROP_FG_DEST_ID:
	case E_REC_PROP_INTERNAL_RECORD_STATUS:
	case E_REC_PROP_IS_TEMP:
	case E_REC_PROP_IS_PLAYING:
	case E_REC_PROP_IS_FOREGROUND:
	case E_REC_PROP_IS_REMINDER:
	case E_REC_PROP_IS_KEEP:
	case E_REC_PROP_IS_TEMP_BG:
	case E_REC_PROP_STRATEGY_RECORD:
	case E_REC_PROP_REMOVING:
	case E_REC_PROP_IS_PVOD_EXPIRY:
		return XTRUE;
	}

	return XFALSE;
}


/*===========================================================================*/
PRVFUNC	XSTATUS REC_UpdateCachedStrategy(_in_out_ REC_JOB *p_job)
/*!<
	\Description: Instructs the job to update the cached strategy. Upon
	successful completion of this call the p_job->strategy is updated to
	current strategy and p_job->strategy_caching_stamp is updated to current
	RcmSessionId.
	\Parameters:
		\- p_job : The job to update.
	\Returns:
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(REC_UpdateCachedStrategy)

	XSTATUS stat = X_OK;

	RCM_JOB_PROPERTY_VALUE	prop_val;
	XBOOL					is_rb;
	XBOOL					is_sfrb;
	XBOOL					bool_val;
	extern unsigned int		RcmSessionId;

	/* init of field */
	p_job->strategy = E_REC_JOB_STRATEGY_UNDEF;

	stat = JOB_GetPropBool((RCM_JOB *)p_job, E_REC_PROP_INVISIBLE,PROP_USE_ILLEGAL,&bool_val);
	XERR_OK_AB(stat);

	/* if recording invisible we have to return E_REC_JOB_STRATEGY_INVISIBLE
	always (do not change return value until the end of the function) */
	if(bool_val == XTRUE)
	{
		p_job->strategy = E_REC_JOB_STRATEGY_INVISIBLE;
	}
	else
	{
		/* find if this a recording or reminder */
		stat = JOB_GetPropBool((RCM_JOB *)p_job, E_REC_PROP_STRATEGY_RECORD, PROP_USE_ILLEGAL, &bool_val);
		XERR_OK_AB(stat);

		/* if recording strategy */
		if(bool_val == XFALSE)
		{
			/* job is reminder */
			p_job->strategy = E_REC_JOB_STRATEGY_REMINDER;
		}
		else
		{
			/* extracting RB prop */
			stat = JOB_GetPropBool((RCM_JOB *)p_job, E_REC_PROP_IS_RB, PROP_USE_ILLEGAL, &is_rb);
			XERR_OK_AB(stat);

			/* extracting SFRB prop */
			stat = JOB_GetPropBool((RCM_JOB *)p_job, E_REC_PROP_IS_SFRB, PROP_USE_ILLEGAL, &is_sfrb);
			XERR_OK_AB(stat);

			/* finding RB dummy and Toggled off recording */
			if(is_rb == XTRUE && is_sfrb == XFALSE)
			{
				p_job->strategy = E_REC_JOB_STRATEGY_RB_DUMMY;

				stat = JOB_GetProp((RCM_JOB *)p_job, E_REC_PROP_RB_LAST_SAVE_POINT,
					PROP_USE_ILLEGAL, &prop_val);
				XERR_OK_AB(stat);

				if(prop_val.value.ulongVal > 0)
				{
					p_job->strategy = E_REC_JOB_STRATEGY_TOGGLED_OFF;
				}
			}
			else
			{
				p_job->strategy = E_REC_JOB_STRATEGY_RECORD;
			}
		}/* endif recording strategy */
	}/* endif recording is visible */

	/* Update the caching stamp */
	p_job->strategy_caching_stamp = RcmSessionId;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_job->strategy = E_REC_JOB_STRATEGY_UNDEF;
	}

	return stat;
}

/*===========================================================================*/

PRVFUNC	XSTATUS REC_SetDiskRequirementForStoredJob(	_in_	RCM_JOB	*p_job)
{
	XDEBUG_DEFINE_FUNC(SetDiskRequirementForStoredJob)

	XSTATUS		stat = X_OK;
	XRCM_JOB_HANDLE					job_handle;
	XQUOTA_ID						quotaId;
	/*using XDEVMAN_MAX_UNIQUE_DISK_ID_LEN , change is for EHDD,
	previously XTV_DISK_LABEL_LENGTH was used, since XDEVMAN_MAX_UNIQUE_DISK_ID_LEN
	sizw ismore we are using it*/
	XUCHAR							diskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN] = {0,};
	RCM_RESOURCE_INSTANCE_ID		diskInstanceId;
	RCM_RESOURCE_USES_ASSIGNMENT    requirement;
	XPROGHANDLE         prog_handle;

	/* Get the quota-id of the stored job */
	stat = REC_GET_ASSOCIATED_STORAGE(p_job, &quotaId);
	XERR_OK_AB(stat);

	/* Get the disk-label of the stored job */
	prog_handle = REC_GetProgHandle(p_job);
	XDEBUG_ASSERT(prog_handle != XPROGHANDLE_ILLEGAL);


	stat = RCM_PROJ_GetDiskLabel(p_job->db_handle, prog_handle, diskLabel);
	XERR_OK_AB(stat);

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	if (*diskLabel != 0)
	{
		XDEBUG_LOW_REPORT_3(0u, "Job 0x%x, quota-id: %d, disk-label: %s", job_handle, quotaId, diskLabel);

		/*search for corresponding disk-instance, or create one, if not exists */
		DF_GetDiskInstance_CreateIfNotExist(quotaId, diskLabel, &diskInstanceId);

		/*update the job's requirement to include the specific disk-instance */
		requirement.resource_identifier.resource_type =
			F_RCM_RESOURCE_TYPE_DISK;
		requirement.resource_identifier.host_id =
			RCM_SINGLE_HOST;
		requirement.resource_identifier.instance_id = diskInstanceId;

		requirement.num_uses = 1;
		requirement.use_assignments[0].resource_use.use_type =
			E_RCM_USE_TYPE_DISK_SPACE;

		/* set request for specific instance */
		stat = JOB_SetInstanceRequirement(p_job, &requirement, XFALSE);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "job 0x%x is stored on disk-instance %d (requires fix-disk-space on this disk)", job_handle, diskInstanceId);
	}
	else {
		XDEBUG_LOW_REPORT_1(0u, "couldn't read disk-label of recording job 0x%x from catalog. leave the job with no specific required disk", job_handle);
		stat = X_OK;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

