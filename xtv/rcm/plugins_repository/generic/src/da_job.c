/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This file implements Data Acquisition Job Object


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
#include "da_private.h"
#include "da_job.h"
#include "xt_t048.h"
#include "type2str.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("da_job.c", RCM)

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
PRVFUNC XSTATUS DA_CONSTRUCT(
							 _in_	RCM_JOB		*pJob,
							 _in_	RCM_JOB_PARAMS_HANDLE	param_bag);

PRVFUNC XSTATUS DA_COPY(
						_in_	RCM_JOB		*pJob,
						_in_	RCM_JOB		*pOther);


PRVFUNC XSTATUS DA_GET_PROPERTY(
								_in_   RCM_JOB					*pJob,
								_in_   JOB_PROP_INFO			*pPropInfo,
								_out_  RCM_JOB_PROPERTY_VALUE	*pPropValue);

PRVFUNC XSTATUS DA_UPDATE(
						  _in_	RCM_JOB				*pJob,
						  _in_	JOB_UPDATE_INFO		*pUpdateInfo,
						  _out_	JOB_PRIORITY_CHANGE *pPriorityChange);

PRVFUNC XSTATUS DA_DEBUG_PRINT(_in_	RCM_JOB	*pJob);

PRVFUNC XSTATUS DA_GET_REQUIREMENT_ID(
									  _in_	RCM_JOB				*pJob,
									  _out_	JR_REQUIREMENT_ID	*pRequirementId);

PRVFUNC	XSTATUS	DA_GET_POI(
						   _in_	RCM_JOB *pJob,
						   _in_	POI_SET_TYPE	type,
						   _out_	POI_SET	*pPoiSet);

PRVFUNC XSTATUS DA_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*pJob,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*pJonfig,
	_in_        int								numOfAssignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*pAssignOptions,
	_out_		int								*pOptionsNum);

PRVFUNC XSTATUS DA_STOP_CHECKING_CONFIG(
										_in_	RCM_JOB *pJob,
										_in_    RM_CONFIG_STAT  *pConfigStatus,
										_out_	XBOOL           *pStopCheck);

PRVFUNC XSTATUS DA_GET_RCM_INFO(
								_in_   RCM_JOB		*pJob,
								_out_  RCM_JOB_INFO *pJobInfo);

PRVFUNC XSTATUS DA_GET_EVENT(
							 _in_   RCM_JOB			*pJob,
							 _out_   XLOCATOR_EVENT  *pEvent,
							 _out_  XBOOL			*p_is_null);

PRVFUNC XSTATUS DA_SET_PRIORITY(
								_in_   RCM_JOB				*pJob,
								_in_   E_JOB_PRIORITY	priority);
								
PRVFUNC XSTATUS DA_GET_ASSOCIATED_STORAGE(
											_in_   RCM_JOB	*p_job,
											_out_  void     *p_dest);

/*===========================================================================*/


/*****************************************************************************\
	\Private Functions
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS DA_CacheProperties(
	_in_out_	RCM_JOB		*pJob,
	_in_		RCM_JOB_PARAMS_HANDLE	param_bag);


/*****************************************************************************\
	\Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DA_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable)
{
    XDEBUG_DEFINE_FUNC(DA_JOB_InitVirtualTable)

	XDEBUG_ASSERT(virtualTable != XNULL);

	memset(virtualTable, 0, sizeof(*virtualTable));

	/* set the virtual table for job */
	virtualTable->construct = DA_CONSTRUCT;
	virtualTable->copy = DA_COPY;
	virtualTable->update = DA_UPDATE;
	virtualTable->getProperty = DA_GET_PROPERTY;
	virtualTable->printJob = DA_DEBUG_PRINT;
	virtualTable->getRequirementID = DA_GET_REQUIREMENT_ID;
	virtualTable->getPOI = DA_GET_POI;
	virtualTable->filterSortConfigAssignments = DA_FILTER_SORT_ASSIGN_OPTIONS;
	virtualTable->stopCheckingConfiguration = DA_STOP_CHECKING_CONFIG;
	virtualTable->getInfo = DA_GET_RCM_INFO;
	virtualTable->getEvent = DA_GET_EVENT;
	virtualTable->setPriority = DA_SET_PRIORITY;
	virtualTable->getAssociatedStorage = DA_GET_ASSOCIATED_STORAGE;
	virtualTable->getFrontEndType = NULL;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS DA_CONSTRUCT(
							   _in_	RCM_JOB		*pJob,
							   _in_	RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(DA_CONSTRUCT)

	XSTATUS					stat = X_OK;
	DA_JOB					*pDaJob;
	JOB_PROP_INFO			propInfo;
	XDATA					xdata;

	XDEBUG_ASSERT(pJob != XNULL);

/* Ensure that this is an DA job */
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	{
		RCM_JOB_TYPE			job_type;

		if ( (param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) &&
			 (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) )
		{
			stat = RCM_GetJobType(param_bag, &job_type);	
			XERR_AB(job_type == E_RCM_JOB_TYPE_DATA_ACQUISITION);
		}
	}
#endif

	pDaJob = DA_DOWNCAST(pJob);

	/* any case fields setting */
	pDaJob->baseJob.props_cache.p_memory = pDaJob->cacheMemory;

	/* setting XDATA fields */
	propInfo.propType	= E_JOB_PROP_TYPE_INTERNAL;

	/* setting event locator */
	propInfo.prop = E_DA_PROP_LOCATOR_EVENT;
	xdata.length = sizeof(pDaJob->eventLoc);
	xdata.data = (XUCHAR *)&(pDaJob->eventLoc);
	stat = JOB_COMMON_SetXdataPropertyInfo(pJob, &propInfo, &xdata);
	XERR_OK_AB(stat);

	/* not default constructor */
	if( (param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL) &&
		(param_bag != RCM_JOB_PARAMS_CLONE_HANDLE) )
	{
		stat = DA_CacheProperties(pJob, param_bag);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DA_COPY(
						_in_	RCM_JOB		*pJob,
						_in_	RCM_JOB		*pOther)
{
	XDEBUG_DEFINE_FUNC(DA_COPY)

	XSTATUS	stat = X_OK;
	DA_JOB	*pDaJob;
	DA_JOB	*pDaOther;

	XDEBUG_ASSERT(pJob);
	XDEBUG_ASSERT(pOther);

	pDaJob = DA_DOWNCAST(pJob);
	pDaOther = DA_DOWNCAST(pOther);

	stat = XMW_LOCATOR_EVENT_Copy(&pDaJob->eventLoc, &pDaOther->eventLoc);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;

}



/*===========================================================================*/
PRVFUNC XSTATUS DA_UPDATE(
						  _in_	RCM_JOB				*pJob,
						  _in_	JOB_UPDATE_INFO		*pUpdate,
						  _out_	JOB_PRIORITY_CHANGE *pPriorityChange)
{
	XDEBUG_DEFINE_FUNC(DA_UPDATE)

    XSTATUS	stat = X_OK;
	
	XDEBUG_ASSERT(pJob != XNULL);
    XDEBUG_ASSERT(pUpdate != XNULL);

	if (pPriorityChange != XNULL) {
		*pPriorityChange = E_JOB_PRIORTY_EFFECT_UNCHANGED;
	}

    switch(pUpdate->type) 
	{

	case E_JOB_UPDATE_TYPE_EVENT:
        /* For the moment nothing to do */
		break;

	case E_JOB_UPDATE_TYPE_SET_PROPERTY:
         /* Set property */

		 XDEBUG_ASSERT(pUpdate->info.prop_info.prop_info.propType == E_JOB_PROP_TYPE_INTERNAL);

		 stat = JOB_COMMON_SetCachedProperty(pJob, 
			 &(pUpdate->info.prop_info.prop_info), 
			 &(pUpdate->info.prop_info.prop_value));
		 XERR_OK_AB(stat);

		 break;

	default:
		XDEBUG_ERROR_1(0u, "Unexpected update type, got type %d ", pUpdate->type);
		XDEBUG_ASSERT_ZERO("unexpected");
		return X_ERROR;
	}

	XDEBUG_EXIT_POINT;

	if (stat != X_OK)
	{
		if(pPriorityChange != XNULL)
		{
			*pPriorityChange = E_JOB_PRIORTY_EFFECT_UNCHANGED;
		}
	}

	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS DA_GET_PROPERTY(
								_in_   RCM_JOB					*pJob,
								_in_   JOB_PROP_INFO			*pPropInfo,
								_out_  RCM_JOB_PROPERTY_VALUE	*pPropValue)
{
	XDEBUG_DEFINE_FUNC(DA_GET_PROPERTY)

	XSTATUS		stat = X_OK;

	XDEBUG_ASSERT(pJob != XNULL);
	XDEBUG_ASSERT(pPropInfo != XNULL);
	XDEBUG_ASSERT(pPropValue != XNULL);

	if(pPropInfo->propType != E_JOB_PROP_TYPE_INTERNAL)
	{
		XDEBUG_ASSERT_ZERO("not supported");
		return X_ERROR;
	}

	/* cached prop */
	stat = JOB_COMMON_GetCachedProperty(pJob, pPropInfo, pPropValue);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DA_DEBUG_PRINT(_in_	RCM_JOB				*pJob)
{
	
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_DEFINE_FUNC(DA_DEBUG_PRINT)

	XSTATUS					stat = X_OK;
	DA_JOB					*pDaJob;
	XULONG					priority;
	JOB_PROP_INFO			propInfo;
	RCM_JOB_PROPERTY_VALUE	propValue;
	XUCHAR					eventString[PSCTYPE_MAX_LOCATOR_STRING_LEN];

	XDEBUG_ASSERT(pJob);

	/* extract cached props */
	propInfo.propType = E_JOB_PROP_TYPE_INTERNAL;

	/* extracting priority */
	propInfo.prop = E_DA_PROP_PRIORITY;
	stat = JOB_COMMON_GetCachedProperty(pJob, &propInfo, &propValue);
	XERR_OK_AB(stat);
	priority = propValue.value.ulongVal;

	pDaJob = DA_DOWNCAST(pJob);
	
	stat = TYPE2STR_XlocatorEvent(&pDaJob->eventLoc, eventString);
	if(stat != X_OK)
	{
		XERR_RECOVER(stat);
	}

	XDEBUG_LOW_REPORT_2(0u, "cached data acquisition props: eventLoc[%s], priority[%d]",
		eventString, priority);

	XDEBUG_EXIT_POINT;

	return stat;

#else
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)pJob;

	return X_OK;
#endif
}

/*===========================================================================*/
PRVFUNC XSTATUS DA_GET_RCM_INFO(
								_in_   RCM_JOB		*pJob,
								_out_  RCM_JOB_INFO *pJobInfo)
{
	XDEBUG_DEFINE_FUNC(DA_GET_RCM_INFO)

	XSTATUS   stat = X_OK;

	XDEBUG_ASSERT(pJob != XNULL);
	XDEBUG_ASSERT(pJobInfo != XNULL);

	/* Only for assignment info */
	/* common job info */
	stat = JOB_COMMON_GetInfo (pJob, pJobInfo);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS DA_GET_REQUIREMENT_ID(
									  _in_	RCM_JOB				*pJob,
									  _out_	JR_REQUIREMENT_ID	*pRequirementId)
{
	XDEBUG_DEFINE_FUNC(DA_GET_REQUIREMENT_ID)

	XSTATUS					stat = X_OK;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)pJob;
	
	XDEBUG_ASSERT(pJob != XNULL);
	XDEBUG_ASSERT(pRequirementId != XNULL);

	*pRequirementId = E_JR_REQUIREMENT_ID_TUNER;

	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DA_GET_EVENT(
							 _in_   RCM_JOB			*pJob,
							 _out_   XLOCATOR_EVENT  *pEvent,
							  _out_  XBOOL			*p_is_null)
{
	XDEBUG_DEFINE_FUNC(DA_GET_EVENT)

	XSTATUS		stat = X_OK;
	DA_JOB		*pDaJob;

	XDEBUG_ASSERT(pJob != XNULL);
	XDEBUG_ASSERT(pEvent != XNULL);
	XDEBUG_ASSERT(p_is_null != XNULL);

	*p_is_null = XFALSE;

	pDaJob = DA_DOWNCAST(pJob);

	stat = XMW_LOCATOR_EVENT_Copy(pEvent, &pDaJob->eventLoc);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS	DA_GET_POI(
						   _in_			RCM_JOB			*pJob,
						   _in_			POI_SET_TYPE	type,
						   _out_		POI_SET			*pPoiSet)
{
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)pJob;
	rcm_un_used_var = (XULONG)type;


	pPoiSet->actual_pois_num = 0;
	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS DA_FILTER_SORT_ASSIGN_OPTIONS(
	_in_		RCM_JOB							*pJob,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*pConfig,
	_in_        int								numOfAssignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*pAssignOptions,
	_out_		int								*pOptionsNum)
{
	XDEBUG_DEFINE_FUNC(DA_FILTER_SORT_ASSIGN_OPTIONS)

	XDEBUG_ASSERT(pOptionsNum != XNULL);

	/* Next 3 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)pJob;
	p_rcm_un_used_var = (char*)pConfig;
	p_rcm_un_used_var = (char*)pAssignOptions;

	*pOptionsNum = numOfAssignments;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC XSTATUS DA_STOP_CHECKING_CONFIG(
										_in_	RCM_JOB			*pJob,
										_in_    RM_CONFIG_STAT  *pConfigStatus,
										_out_	XBOOL           *pStopCheck)
{
	
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)pJob;
	p_rcm_un_used_var = (char*)pConfigStatus;

	*pStopCheck = XTRUE;

	return X_OK;
}

PRVFUNC XSTATUS DA_SET_PRIORITY(
								_in_   RCM_JOB				*pJob,
								_in_   E_JOB_PRIORITY		priority)
{
	XDEBUG_DEFINE_FUNC(DA_SET_PRIORITY)
	
	XSTATUS					stat = X_OK;
	JOB_PROP_INFO			internal_prop_info;
	RCM_JOB_PROPERTY_VALUE	propVal;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)pJob;
	
	internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;

	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = priority;
	internal_prop_info.prop = E_DA_PROP_PRIORITY;
    stat = JOB_COMMON_SetCachedProperty (pJob, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;

}

/*===========================================================================*/
PRVFUNC XSTATUS DA_GET_ASSOCIATED_STORAGE(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest)
{
    XDEBUG_DEFINE_FUNC(DA_GET_ASSOCIATED_STORAGE)

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_job;

    *(XQUOTA_ID *)p_dest = XQUOTA_ID_ILLEGAL;

    return X_OK;
}

/*****************************************************************************\
	\Private Functions Bodies
\*****************************************************************************/

PRVFUNC XSTATUS DA_CacheProperties(
	_in_out_	RCM_JOB		*pJob,
	_in_		RCM_JOB_PARAMS_HANDLE	param_bag)
{
    XDEBUG_DEFINE_FUNC(DA_CacheProperties)

    XSTATUS							stat = X_OK;
	JOB_PROP_INFO					internal_prop_info;
	RCM_JOB_PROPERTY_VALUE			propVal;
	DA_JOB		*pDaJob;
	E_JOB_PRIORITY					priority;
	XLOCATOR						*p_locator;

	pDaJob = DA_DOWNCAST(pJob);

	/* Validation of given parameters were done in calling function DA_CONSTRUCT */

	internal_prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	
	/* setting the data */

	/*==== xlocator event ===*/
	stat = RCM_GetJobSourceLocator(param_bag, &p_locator);
	XERR_OK_AB(stat);
	
    stat = XMW_LOCATOR_EVENT_MakeFromLocator(p_locator,  &pDaJob->eventLoc);
	XERR_OK_AB(stat);

	/*=== priority ===*/
	stat = RCM_GetJobPriorityBefore(param_bag, &priority);
	XERR_OK_AB(stat);

	propVal.dataType = E_PROP_DATA_TYPE_ULONG;
    propVal.value.ulongVal = priority;
	internal_prop_info.prop = E_DA_PROP_PRIORITY;
    stat = JOB_COMMON_SetCachedProperty (pJob, &internal_prop_info, &propVal);
	XERR_OK_AB(stat);

  	XDEBUG_EXIT_POINT;

	return stat;
}

