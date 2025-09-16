/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements RCM Job API.


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xdebug_ng.h"
#include "rcm.h"
#include "jobs_api.h"
#include "job.h"
#include "job_private.h"
#include "rcm_proj_defs.h"
#include "resource_uses.h"
#include "job_factory.h"
#include <string.h> /* for memcpy */
#include "assigner.h"
#include "rcm_proj_funcs.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("job.c", RCM)

#define JOB_VALIDATE_VIRTUAL_FUNCTION(p_job, func_name, stat) \
	if(!(p_job->p_factory->jobInterfaceVT.func_name)){ \
	XDEBUG_ASSERT_ZERO("function not defined"); \
	XERR_RAISE(stat, X_ERROR);}

#define JOB_CALL_VIRTUAL_FUNCTION(p_job, func, stat)	\
	JOB_VALIDATE_VIRTUAL_FUNCTION(p_job, func, stat)\
	stat = p_job->p_factory->jobInterfaceVT.func

#ifdef DEBUG_RESOURCES_STATE
extern PUBFUNC XSTATUS RCM_PROJ_DumpResourceState (
                                        _in_  RCM_RESOURCE_USES_ASSIGNMENT *p_res,
                                        _in_  RCM_JOB *p_job);
#endif

/* Job common data size assuming the handles of the job, its parent and
its child are the only common props of a job. */

#ifdef ENABLE_LP64_SUPPORT
#define JOB_COMMON_DATA_SIZE	(2*12)
#else
#define JOB_COMMON_DATA_SIZE	(12)
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************\
	\Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
  \Private Functions declarations
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS JOB_RemoveRequiredInstances(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	void JOB_InitFields(_in_out_ RCM_JOB *p_job);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS JOB_CloneData(
	_in_	RCM_JOB	*p_original,
	_out_	RCM_JOB *p_clone);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XSTATUS JOB_InvalidateCommonData(_in_ RCM_JOB *p_job);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC	XBOOL IsUseMatchState(
	_in_ RCM_USE_ASSIGNMENT			*p_use,
	_in_ RCM_USE_ASSIGNMENT_STATE	states_list[],
	_in_ int						list_size);
/*===========================================================================*/

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Construct(
	_in_	RCM_JOB		*p_job,
	_in_	RCM_JOB_PARAMS_HANDLE	param_bag)
{
	XDEBUG_DEFINE_FUNC(JOB_Construct)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(param_bag != RCM_JOB_PARAMS_HANDLE_ILLEGAL);

	JOB_InitFields(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, construct, stat)(p_job, param_bag);
	/* if stat is error this means the parameters not relevant for this type
	this error is handled by the factory */
	XERR_OK_GO(stat);

	stat = JOB_InvalidateCommonData(p_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Destruct(
	_in_	RCM_JOB		*p_job)
{
	XDEBUG_DEFINE_FUNC(JOB_Construct)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	stat = JR_Destruct(&p_job->job_resources);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Clone(
	_in_	RCM_JOB	*p_original,
	_out_	RCM_JOB *p_clone)
{
	XDEBUG_DEFINE_FUNC(JOB_Clone)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_original);
	XDEBUG_ASSERT(p_clone);

	JOB_InitFields(p_clone);

	/* clone jr */
	stat = JR_Clone(&p_original->job_resources, &p_clone->job_resources);
	XERR_OK_AB(stat);

	/* applying the default constructor - with null params */
	JOB_CALL_VIRTUAL_FUNCTION(p_clone, construct, stat)(p_clone, RCM_JOB_PARAMS_CLONE_HANDLE);

	/* clone the job's data */
	stat = JOB_CloneData(p_original, p_clone);
	XERR_OK_AB(stat);

	stat = JOB_InvalidateCommonData(p_clone);
	XERR_OK_AB(stat);

	/* call the job's virtual clone method to complete the cloning action */
	JOB_CALL_VIRTUAL_FUNCTION(p_clone, copy, stat)(p_clone, p_original);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetToReferencePoint(
	_in_	RCM_JOB				*p_job,
	_in_	CONTEXT_REF_POINT	ref_point)
{
	XDEBUG_DEFINE_FUNC(JOB_SetToReferencePoint)

	XSTATUS				stat = X_OK;
	XCHAR				job_common_data[JOB_COMMON_DATA_SIZE];
	XRCM_JOB_HANDLE		parent_handle;
	XRCM_JOB_HANDLE		self_handle;
	RCM_JOB				*p_parent_job;


	XDEBUG_ASSERT(p_job);

	/* store identifies unique to job (like job handle, parent and child */
	memcpy(job_common_data, p_job->props_cache.p_memory, JOB_COMMON_DATA_SIZE);

	stat = JOB_GetHandle(p_job, &self_handle);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(self_handle != XRCM_JOB_HANDLE_ILLEGAL);

	stat = JOBS_GetClonedJobParent(self_handle, &parent_handle);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(parent_handle != XRCM_JOB_HANDLE_ILLEGAL);

	stat = JOBS_GetJobByHandle(parent_handle, &p_parent_job);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(p_parent_job);


/*	JOB_InitFields(p_job); */

	/* applying the default constructor - with null params */
	JOB_CALL_VIRTUAL_FUNCTION(p_job, construct, stat)(p_job, RCM_JOB_PARAMS_CLONE_HANDLE);

	/* clone the job's data */
	stat = JOB_CloneData(p_parent_job, p_job);
	XERR_OK_AB(stat);

	stat = JOB_InvalidateCommonData(p_job);
	XERR_OK_AB(stat);

	/* call the job's virtual clone method to complete the cloning action */
	JOB_CALL_VIRTUAL_FUNCTION(p_job, copy, stat)(p_job, p_parent_job);
	XERR_OK_AB(stat);

	if(ref_point == E_CTX_REF_POINT_CLEAN)
	{
		stat = JR_CleanAssignment(p_job);
		XERR_OK_AB(stat);
	}
	else
	{

		stat = JR_Destruct (&p_job->job_resources);
		XERR_OK_AB(stat);

		/* clone jr */
		stat = JR_Clone(&p_parent_job->job_resources, &p_job->job_resources);
		XERR_OK_AB(stat);
	}

	/* restore identifies unique to job (like job handle, parent and child */
	memcpy(p_job->props_cache.p_memory, job_common_data, JOB_COMMON_DATA_SIZE);


	if(p_job->p_factory->jobInterfaceVT.setToRefPoint)
	{
		stat = p_job->p_factory->jobInterfaceVT.
			setToRefPoint(p_job, ref_point);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetType(
	_in_    RCM_JOB			*p_job,
                            _out_   RCM_JOB_TYPE *p_type)
{
	XDEBUG_DEFINE_FUNC(JOB_GetType)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_type);

	*p_type = p_job->p_factory->type;

	return stat;
}
PUBFUNC XSTATUS JOB_GetTypeByHandle(_in_ XRCM_JOB_HANDLE job_handle, _out_ RCM_JOB_TYPE* p_type)
{
   XDEBUG_DEFINE_FUNC(JOB_GetTypeByHandle)
   XSTATUS   stat = XSTATUS_OK;
   RCM_JOB* p_job;
   stat = OBC_RetrieveObject(job_handle, (OBC_OBJECT*)&p_job);
   if (stat != XSTATUS_OK)
   {
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
   XDEBUG_ERROR_1(0u, "Could not find job handle 0x%x", job_handle);
#endif /* DEBUG */
      stat = XSTATUS_OK_NO_SUCH_JOB;
   }
   XERR_OK_GO(stat);
   *p_type = p_job->p_factory->type;
   XDEBUG_EXIT_POINT;
   if(stat != XSTATUS_OK)
   {
      XDEBUG_ERROR_1(0u, "No job was found for job handle 0x%x ", job_handle);
      *p_type = E_RCM_JOB_TYPE_UNDEF;
   }
   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetInfo(
	_in_    RCM_JOB			*p_job,
	_out_   RCM_JOB_INFO	*p_job_info)
{
	XDEBUG_DEFINE_FUNC(JOB_GetInfo)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getInfo, stat)(p_job, p_job_info);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPriority(
	_in_    RCM_JOB			*p_job,
	_in_    E_JOB_PRIORITY	priority)
{
	XDEBUG_DEFINE_FUNC(JOB_SetPriority)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job != XNULL);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, setPriority, stat)(p_job, priority);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS	JOB_UpdateJobStrategy (
								_in_		RCM_JOB			*p_job,
								_in_		XULONG			strategy)
{
	XDEBUG_DEFINE_FUNC(JOB_UpdateJobStrategy)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job != XNULL);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, updateStrategy, stat)(p_job, strategy);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetProp(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
	_out_  RCM_JOB_PROPERTY_VALUE   *p_prop_value)
{
    XDEBUG_DEFINE_FUNC(JOB_GetProp)

    XSTATUS         stat = X_OK;
    JOB_PROP_INFO   propInfo;

	XDEBUG_ASSERT(p_job);

    propInfo.propType = E_JOB_PROP_TYPE_INTERNAL;
    propInfo.prop = prop;
    propInfo.propItemHandle = useHandle;

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getProperty, stat)(
                              p_job, &propInfo, p_prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetPropBool(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _out_  XBOOL                   *p_value)
{
    XDEBUG_DEFINE_FUNC(JOB_GetPropBool)

    XSTATUS                 stat = X_OK;
    JOB_PROP_INFO           propInfo;
    RCM_JOB_PROPERTY_VALUE  propValue;

	XDEBUG_ASSERT(p_job);

    propInfo.propType = E_JOB_PROP_TYPE_INTERNAL;
    propInfo.prop = prop;
    propInfo.propItemHandle = useHandle;

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getProperty, stat)(
                              p_job, &propInfo, &propValue);
	XERR_OK_AB(stat);
    *p_value = propValue.value.boolVal;

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPropBool(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _in_   XBOOL                    value)
{
    XDEBUG_DEFINE_FUNC(JOB_SetPropBool)

    XSTATUS              stat = X_OK;
    JOB_UPDATE_INFO      updateInfo;

	XDEBUG_ASSERT(p_job);

    updateInfo.type = E_JOB_UPDATE_TYPE_SET_PROPERTY;
    updateInfo.info.prop_info.prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    updateInfo.info.prop_info.prop_info.prop = prop;
    updateInfo.info.prop_info.prop_info.propItemHandle = useHandle;
    updateInfo.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_BOOL;
    updateInfo.info.prop_info.prop_value.value.boolVal = value;

	/* execute the update */
	JOB_CALL_VIRTUAL_FUNCTION(p_job, update, stat)(
                              p_job, &updateInfo, XNULL);
	XERR_OK_AB(stat);

	stat = JOBS_UpdateDB(p_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPropNumber(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _in_   XULONG                    value)
{
    XDEBUG_DEFINE_FUNC(JOB_SetPropNumber)

    XSTATUS              stat = X_OK;
    JOB_UPDATE_INFO      updateInfo;

	XDEBUG_ASSERT(p_job);

    updateInfo.type = E_JOB_UPDATE_TYPE_SET_PROPERTY;
    updateInfo.info.prop_info.prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    updateInfo.info.prop_info.prop_info.prop = prop;
    updateInfo.info.prop_info.prop_info.propItemHandle = useHandle;
    updateInfo.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
    updateInfo.info.prop_info.prop_value.value.ulongVal = value;

	/* execute the update */
	JOB_CALL_VIRTUAL_FUNCTION(p_job, update, stat)(
                              p_job, &updateInfo, XNULL);
	XERR_OK_AB(stat);

	stat = JOBS_UpdateDB(p_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetPropData(
    _in_   RCM_JOB                  *p_job,
    _in_   int                      prop,
    _in_   PROP_USE_HANDLE          useHandle,
    _in_   XDATA                    *p_value)
{
    XDEBUG_DEFINE_FUNC(JOB_SetPropData)

    XSTATUS              stat = X_OK;
    JOB_UPDATE_INFO      updateInfo;
	XDEBUG_ASSERT(p_job);

    updateInfo.type = E_JOB_UPDATE_TYPE_SET_PROPERTY;
    updateInfo.info.prop_info.prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
    updateInfo.info.prop_info.prop_info.prop = prop;
    updateInfo.info.prop_info.prop_info.propItemHandle = useHandle;

    /* char values are updates as xdata */
    if ( p_value->length == 1 ) {
        updateInfo.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_UCHAR;
        updateInfo.info.prop_info.prop_value.value.ucharVal = *(p_value->data);
    }
    else if(p_value->length == 2){
        updateInfo.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_USHORT;
        updateInfo.info.prop_info.prop_value.value.ushortVal = (XUSHORT)(*((XUSHORT*)(p_value->data)));
    }
    else {
        updateInfo.info.prop_info.prop_value.dataType = E_PROP_DATA_TYPE_XDATA;
        updateInfo.info.prop_info.prop_value.value.dataVal.data = p_value->data;
        updateInfo.info.prop_info.prop_value.value.dataVal.length = p_value->length;
    }


	/* execute the update */
	JOB_CALL_VIRTUAL_FUNCTION(p_job, update, stat)(
                              p_job, &updateInfo, XNULL);
	XERR_OK_AB(stat);

	stat = JOBS_UpdateDB(p_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetEvent(
    _in_   RCM_JOB                  *p_job,
    _in_   JOB_EVENT                event,
    _in_   int                      payload,
    _out_  JOB_PRIORITY_CHANGE      *p_priority_change)
{
    XDEBUG_DEFINE_FUNC(JOB_SetEvent)

    XSTATUS             stat = X_OK;
    JOB_UPDATE_INFO     updateInfo;

	XDEBUG_ASSERT(p_job);

    updateInfo.type = E_JOB_UPDATE_TYPE_EVENT;
    updateInfo.info.event_info.event = event;
    updateInfo.info.event_info.payload = payload;

	/* execute the update */
	JOB_CALL_VIRTUAL_FUNCTION(p_job, update, stat)(
                              p_job, &updateInfo, p_priority_change);
	XERR_OK_AB(stat);

    /* hooks to notify after events */
    switch(event)
    {
        case E_JOB_EVENT_ASSIGN_START:
            stat = JR_RequirementChangeTakeEffect(p_job);
            XERR_OK_AB(stat);

            /* The order of these calls is extremely important.
            The JR must cache the current requirement only after
            the requirement takes effect */

            stat = JR_BeginAssignmentProcess(p_job);
            XERR_OK_AB(stat);
            break;
        case E_JOB_EVENT_RESOURCES_RELEASED_START:
            stat = JR_RequirementChangeTakeEffect(p_job);
            XERR_OK_AB(stat);
            break;
        default:
            break;
    }

	stat = JOBS_UpdateDB(p_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_Update(
	_in_	RCM_JOB				*p_job,
	_in_	JOB_UPDATE_INFO		*p_update_info,
	_out_	JOB_PRIORITY_CHANGE *p_priority_change)
{
	XDEBUG_DEFINE_FUNC(JOB_Update)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_update_info);

	if(p_update_info->type == E_JOB_UPDATE_TYPE_EVENT)
	{
        stat = JOB_SetEvent(p_job,
                            p_update_info->info.event_info.event,
                            p_update_info->info.event_info.payload,
                            p_priority_change);
        XERR_OK_AB(stat);
    }
    else {
        /* execute the update */
        JOB_CALL_VIRTUAL_FUNCTION(p_job, update, stat)(
                                p_job, p_update_info, p_priority_change);
        XERR_OK_AB(stat);

        stat = JOBS_UpdateDB(p_job);
        XERR_OK_AB(stat);
    }

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetAssociatedDisplay(
	_in_    RCM_JOB		*p_job,
                                         _out_   XLOCATOR          *p_dest)
{
	XDEBUG_DEFINE_FUNC(JOB_GetAssociatedDisplay)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getAssociatedDest, stat)(p_job, p_dest);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetAssociatedStorage(
                        _in_    RCM_JOB     *p_job,
                        _out_   void        *p_dest)
{
    XDEBUG_DEFINE_FUNC(JOB_GetAssociatedStorage)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

    JOB_CALL_VIRTUAL_FUNCTION(p_job, getAssociatedStorage, stat)(p_job, p_dest);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetContentMoveState(
                        _in_    RCM_JOB     *p_job,
                        _out_   void        *p_dest)
{
    XDEBUG_DEFINE_FUNC(JOB_GetContentMoveState)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

    /*get the transfer state of the job*/
    JOB_CALL_VIRTUAL_FUNCTION(p_job, getDiskContentMoveState, stat)(p_job, p_dest);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetEvent (
	_in_    RCM_JOB			*p_job,
                              _out_   XLOCATOR_EVENT      *p_event,
							  _out_	  XBOOL				  *p_is_null)
{
	XDEBUG_DEFINE_FUNC(JOB_GetEvent)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getEvent, stat)(p_job, p_event, p_is_null);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_NotifyClientRetry (_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JOB_NotifyClientRetry)

	XSTATUS				stat = X_OK;
	XRCM_JOB_HANDLE		job_handle;
	RCM_CLIENT_EX		client;	
	XBOOL				is_all_assigned = XFALSE;
	RM_CONFLICT_INFO	conf_info;
	XPROGRAM_ID				prog_id;
	RCM_JOB_FAIL_REASON_INFO  failure_info; 
	int	i;
	int j;

#ifdef RCM_PATCHES
	RCM_JOB_TYPE		job_type;
#endif /* RCM_PATCHES */

	/* Get job's handle */
	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

    XDEBUG_LOW_REPORT_1(0u, "job_handle = 0x%x", job_handle);

#ifdef RCM_PATCHES

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if(job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER)
	{
		XDEBUG_LOW_REPORT_1(0u, "job 0x%x is RB and a RETRY for it is dropped",
			job_handle);

		return stat;
	}

#endif /* RCM_PATCHES */

	/* Check if job can receive all of its required resources
	with ASSIGNED status. If not drop retry notification */
	stat = ASSIGNER_AssignResources(job_handle, XTRUE /* query_only */,
		&is_all_assigned, &conf_info);
	XERR_AB(stat==X_OK);

	/* Get job's client */
	stat = JOBS_GetClientByHandle (p_job->client_handle, &client);
	XERR_OK_AB(stat);

	if (is_all_assigned == XFALSE)
	{
		if ( conf_info.type == E_RM_CONF_INFO_TYPE_NO_RESOURCES)
		{
			for(i = 0 ; i < conf_info.info.conf_configs.num_of_configs ; ++i)
			{
				for(j = 0 ;
					j < conf_info.info.conf_configs.configurations[i].list_size ;
					++j)
				{
					if(conf_info.info.conf_configs.\
						configurations[i].resources_list[j] == F_RCM_RESOURCE_TYPE_DISK )
					{	
						failure_info.reason = E_RCM_JOB_FAIL_REASON_DISK_CANT_START;
						failure_info.num_jobs = 0;
						stat = RCM_PROJ_JobGetProgId ( job_handle, &prog_id );
						XERR_OK_AB(stat);
						if ( client.set_fail_reason )
						{
							XDEBUG_LOW_REPORT_2( 0u, "Job 0x%x for prog_id %d setting disk can't allocate reason", 
													job_handle, prog_id );
							client.set_fail_reason(prog_id, failure_info );
						}
						break;
					}
				}
			}
		}
		XDEBUG_LOW_REPORT_1(0u, "job 0x%x cannot assign all of its resources RETRY is dropped",
			job_handle);
	}
	else
	{
	/* Notify client to retry it's assignment */
	client.retry_assignment (job_handle);

	XDEBUG_LOW_REPORT_1(0u, "Retry sent for job_handle = 0x%x", job_handle);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetRequirement(
	_in_	RCM_JOB			*p_job,
	_out_	JOB_REQUIREMENT	*p_requirement)
{
	/* XDEBUG_DEFINE_FUNC(JOB_GetRequirement) */

	return JR_GetJobRequirement(p_job, p_requirement);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetRequirementId(
	_in_	RCM_JOB				*p_job,
    _in_	JR_REQUIREMENT_ID	requirement_id)
{
	return JR_SetJobRequirementId(p_job, requirement_id);
}


/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetRequiredResourcesOnly(
	_in_    RCM_JOB			*p_job,
	_out_	JOB_REQUIREMENT		*p_requirement)
{
	XDEBUG_DEFINE_FUNC(JOB_GetRequiredResourcesOnly)

	XSTATUS	stat = X_OK;
	/* the job's assignment */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	/* temp resources set for substraction */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	temp;
	/* index over configurations in requirement */
	int config_idx;

	/* ensuring nulls */
	XDEBUG_ASSERT(p_job && p_requirement);

	/* getting job's assignment */
	stat = JOB_GetCurrentAssignment(p_job, &assignment);
	XERR_OK_AB(stat);
	/* strip assignment to holdings only */
	stat = JOB_RemoveRequiredInstances(&assignment);
	XERR_OK_AB(stat);

	/* getting job's requirement */
	stat = JOB_GetRequirement(p_job, p_requirement);
	XERR_OK_AB(stat);

	for(config_idx = 0 ; config_idx < p_requirement->num_configs ; ++config_idx)
	{
		temp = p_requirement->configs[config_idx].resources;
        stat = RESOURCES_SETS_GetSubstruction(
			&temp, &assignment, &p_requirement->configs[config_idx].resources);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_requirement->num_configs = 0;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetInstanceRequirement(
	_in_	RCM_JOB							*p_job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_requirement,
	_in_    XBOOL							bOverride)
{
	/* XDEBUG_DEFINE_FUNC(JOB_SetInstanceRequirement) */

	return JR_SetInstanceRequirement(p_job, p_requirement, bOverride);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetResourceAssignment(
	_in_ RCM_JOB						*p_job,
                            _in_        RCM_RESOURCE_USES_ASSIGNMENT     *p_res_assign)
{
	/* XDEBUG_DEFINE_FUNC(JOB_SetResourceAssignment) */

#ifdef DEBUG_RESOURCES_STATE
	RCM_PROJ_DumpResourceState (p_res_assign, p_job);
#endif


	return JR_SetResourceAssignment(p_job, p_res_assign);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetCurrentAssignment(
	_in_    RCM_JOB								*p_job,
	_out_   RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment)
{
    /* XDEBUG_DEFINE_FUNC(JOB_GetCurrentAssignment) */

	return JR_GetCurrentAssignment(p_job, p_assignment);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_BeginAssignmentUpdate(_in_ RCM_JOB *p_job)
{
    /* XDEBUG_DEFINE_FUNC(JOB_BeginAssignmentUpdate) */

	return JR_BeginAssignmentUpdate(p_job);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_EndAssignmentUpdate(_in_ RCM_JOB *p_job)
{
    /* XDEBUG_DEFINE_FUNC(JOB_EndAssignmentUpdate) */

	return JR_EndAssignmentUpdate(p_job);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetUnnecessaryResources(
	_in_	RCM_JOB								*p_job,
	_out_   RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment)
{
    /* XDEBUG_DEFINE_FUNC(JOB_GetUnnecessaryResources) */

	return JR_GetUnnecessaryResources(p_job, p_assignment);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_SetActiveConfigurationId(
	_in_	RCM_JOB						*p_job,
                                    _in_        JR_CONFIG_REQUIREMENT_ID		config_id)
{
    /* XDEBUG_DEFINE_FUNC(JOB_SetActiveConfigurationId) */

	return JR_SetActiveConfigurationId(p_job, config_id);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetActiveConfigurationId(
	_in_ RCM_JOB					*p_job,
                                    _in_       JR_CONFIG_REQUIREMENT_ID		*p_config_id)
{
    /* XDEBUG_DEFINE_FUNC(JOB_GetActiveConfigurationId) */

	return JR_GetActiveConfigurationId(p_job, p_config_id);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FilterSortConfigAssignment(
	_in_        RCM_JOB							*p_job,
	_in_        JOB_CONFIGURATION_REQUIREMENT	*p_config,
					_in_        int								num_of_assignmnets,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT    	*p_assign_options,
	_out_       int                             *p_options_num)
{
	XDEBUG_DEFINE_FUNC(JOB_FilterSortConfigAssignment)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, filterSortConfigAssignments, stat)(
		p_job, p_config, num_of_assignmnets, p_assign_options, p_options_num);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOB_StopCheckingConfiguration(
	_in_    RCM_JOB			*p_job,
	_in_    RM_CONFIG_STAT  *p_config_status,
	_out_	XBOOL           *p_stop_check)
{
	XDEBUG_DEFINE_FUNC(JOB_StopCheckingConfiguration)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, stopCheckingConfiguration, stat)(
		p_job, p_config_status, p_stop_check);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetAssignmentResult(
	_in_	RCM_JOB							*p_job,
	_out_	RCM_ASSIGNMENT_REQUEST_STATUS	*p_result)
{
	/* XDEBUG_DEFINE_FUNC(JOB_GetAssignmentResult) */

	return JR_EndAssignmentProcess(p_job, p_result);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetRequirementStatus(
	_in_	RCM_JOB					*p_job,
	_out_	JOB_REQUIREMENT_STATUS	*p_status)
{
	return JR_GetRequirementStatus(p_job, p_status);
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_GetPOI(
	_in_	RCM_JOB			*p_job,
	_in_	POI_SET_TYPE	type,
	_out_	POI_SET			*p_poi_set)
{
	XDEBUG_DEFINE_FUNC(JOB_GetPOI)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getPOI, stat)(p_job, type, p_poi_set);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOB_Printjob (_in_ RCM_JOB *p_job)
{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_DEFINE_FUNC(JOB_Printjob)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, printJob, stat)(p_job);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
#else
	{
		p_rcm_un_used_var = (char*)p_job;
	}

	return X_OK;
#endif
}

/*===========================================================================*/
PUBFUNC	XSTATUS JOB_GetHandle(
	_in_	RCM_JOB			*p_job,
							_out_	XRCM_JOB_HANDLE *p_handle)
/*!<
  \Description: Returns the job handle of given job object.
  If some error occured returns XRCM_JOB_HANDLE_ILLEGAL.
  \Parameters:
      \- this : Job object which handle is retrieved.
	  \- p_handle	: The job's handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(JOB_GetHandle)

    XSTATUS                 stat = X_OK;
	RCM_JOB_PROPERTY_VALUE	propVal;

	/* Get job's handle */
    stat = JOB_GetProp(p_job, E_COMMON_PROP_JOB_HANDLE, PROP_USE_ILLEGAL, &propVal);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
	if (stat != X_OK)
	{
		propVal.value.ulongVal = XRCM_JOB_HANDLE_ILLEGAL;
	}
	*p_handle = propVal.value.ulongVal;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_IsAssociatedWithResource(
	_in_	RCM_JOB							*p_job,
	_in_	JOB_ASSOCIATION_WITH_RESOURCE	*p_association,
	_out_	XBOOL							*p_is_associated,
	_out_	RCM_RESOURCE_IDENTIFIER			*p_resource_id,
	_out_	RCM_USE_ASSIGNMENT				*p_use)
{
	XDEBUG_DEFINE_FUNC(JOB_IsAssociatedWithResource)

	XSTATUS stat = X_OK;

	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	RCM_USE_ASSIGNMENT					*p_actual_use = XNULL;
	RCM_RESOURCE_IDENTIFIER				res_id = {
		F_RCM_RESOURCE_TYPE_NONE, RCM_HOST_ID_ILLEGAL,
		RCM_RESOURCE_INSTANCE_ID_ILLEGAL};

	USES_ITERATOR	use_itr = XNULL;

	/* return value init */
	*p_is_associated = XFALSE;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_association);
	XDEBUG_ASSERT(p_association->num_states >= 0);
	XDEBUG_ASSERT(p_is_associated);

	stat = JOB_GetCurrentAssignment(p_job, &assignment);
	XERR_OK_AB(stat);

	res_id.resource_type = p_association->resource_type;

	stat = RESOURCES_SET_FindResource(&assignment, &res_id, &p_resource);
	XERR_OK_AB(stat);

	if(p_resource)
	{
		if(p_association->use_type != E_RCM_USE_TYPE_UNDEF)
		{
			stat = RESOURCE_FindUse(
				p_resource, p_association->use_type, &p_actual_use);
			XERR_OK_AB(stat);

			if( (p_actual_use != XNULL) &&
				(XTRUE == IsUseMatchState(p_actual_use,
				p_association->use_states, p_association->num_states)) )
			{
				*p_is_associated = XTRUE;
			}
		}/* endif specific use type is required */
		else
		{
			stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
			XERR_OK_AB(stat);

			while( (p_actual_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
			{
				if(XTRUE == IsUseMatchState(p_actual_use,
					p_association->use_states, p_association->num_states))
				{
					*p_is_associated = XTRUE;
					break;
				}
			}
		}/* endif any use type is acceptable */
	}/* endif resource was found in job's assignment */

	if(*p_is_associated == XTRUE)
	{
		if(p_resource_id)
		{
			XDEBUG_ASSERT(p_resource);
			*p_resource_id = p_resource->resource_identifier;
		}

		if(p_use)
		{
			XDEBUG_ASSERT(p_actual_use);
			*p_use = *p_actual_use;
		}
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_is_associated = XFALSE;
	}

	if(use_itr)
	{
		XDEBUG_ASSERT(USES_ITERATOR_Close(use_itr) == X_OK);
	}

	return stat;
}

PUBFUNC XSTATUS JOB_GetRequirementId( _in_ XRCM_JOB_HANDLE job_handle, _out_ JR_REQUIREMENT_ID* p_requirement_id)
{
	XSTATUS  stat = X_OK;
   RCM_JOB* p_job;

	XDEBUG_DEFINE_FUNC(JOB_GetRequirementId);

   stat = JOBS_GetJobByHandle (job_handle, &p_job);
	XERR_OK_AB(stat);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getRequirementID, stat)(p_job, p_requirement_id);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}
PUBFUNC XSTATUS JOB_GetFrontEndType( _in_ RCM_JOB *p_job, _out_ XFRONTEND_TYPE *p_frontend_type )
{
	XDEBUG_DEFINE_FUNC(JOB_GetFrontEndType)

	XSTATUS             stat = X_OK;

	XDEBUG_ASSERT(p_job);

	JOB_CALL_VIRTUAL_FUNCTION(p_job, getFrontEndType, stat)(p_job, p_frontend_type);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS JOB_RemoveRequiredInstances(
	_in_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resources_set)
/*!<
	\Description: removes resource uses from the requirement if the assignment
	includes them in holding state.
	\Parameters:
		\- requirement :
		\- p_resources_set :
	set configurations.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JOB_RemoveRequiredInstances)

	XSTATUS							stat = X_OK;
	XSTATUS							res_itr_stat = X_ERROR;
	XSTATUS							use_itr_stat = X_ERROR;

	/* references */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;

	RESOURCES_ITERATOR					res_itr;
	USES_ITERATOR						use_itr;

	res_itr_stat = RESOURCES_SET_GetResourcesIterator(p_resources_set, &res_itr);
	XERR_OK_AB(res_itr_stat);

	while ( (p_resource = RESOURCES_ITERATOR_GetNext(res_itr)) != XNULL )
	{
		use_itr_stat = RESOURCE_GetUsesIterator(p_resource, &use_itr);
		XERR_OK_AB(use_itr_stat);

		while ( (p_use = USES_ITERATOR_GetNext(use_itr)) != XNULL )
		{
			/* remove from requirement uses that are not held by the
			job, which means neither pending nor assigned modes. */

			XDEBUG_ASSERT(p_use->state > E_RCM_USE_ASSIGNMENT_STATE_UNDEF &&
				p_use->state < E_RCM_USE_ASSIGNMENT_STATE_LAST);

			if(p_use->state == E_INTERNAL_RESOURCE_USE_STATE_REQUIRED)
			{
				stat = RESOURCE_RemoveUse(p_resource, p_use);
				XERR_OK_AB(stat);
			}
		}/* end loop over all uses in resource */
		/* check if the resource has any uses */
		if(p_resource->num_uses == 0)
		{
			/* remove the resource */
			stat = RESOURCES_SET_RemoveResource(p_resources_set, p_resource);
			XERR_OK_AB(stat);
		}
		if ( use_itr_stat == X_OK )
		{
			USES_ITERATOR_Close(use_itr);
		}
	}/* end loop over all resources in assignment */

	XDEBUG_EXIT_POINT;

	if( res_itr_stat == X_OK )
	{
		RESOURCES_ITERATOR_Close(res_itr);
	}

	return stat;
}

/*===========================================================================*/
PRVFUNC	void JOB_InitFields(_in_out_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JOB_InitFields)

	XDEBUG_ASSERT(p_job);

	p_job->props_cache.p_memory = XNULL;
	p_job->props_cache.propBitSet = 0L;

	JR_Init (&(p_job->job_resources));
}

/*===========================================================================*/
PRVFUNC	XSTATUS JOB_CloneData(
	_in_	RCM_JOB	*p_original,
	_out_	RCM_JOB *p_clone)
/*!<
	\Description: Copies the props cache from original to clone. Then corrupts
	all XDATA fields and common properties.
	\Parameters:
		\- p_origianl:
		\- p_clone:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JOB_CloneData)

	XSTATUS				stat = X_OK;
	JOB_PROP_DESC		*p_prop_desc;
	int					i;
	int					size;

	XDEBUG_ASSERT(p_original);
	XDEBUG_ASSERT(p_original->props_cache.p_memory);
	XDEBUG_ASSERT(p_clone);
	XDEBUG_ASSERT(p_clone->props_cache.p_memory);

	/* copy the props cache */
	size = p_clone->p_factory->instances_cache_size;
	memcpy(
		p_clone->props_cache.p_memory, p_original->props_cache.p_memory, size);
	p_clone->props_cache.propBitSet = p_original->props_cache.propBitSet;

	/* corrupt XDATA fields */
	for(i = 0 ; i < p_clone->p_factory->props_table.table_size ; ++i)
	{
		p_prop_desc = &p_clone->p_factory->props_table.table[i];

		if(p_prop_desc->prop_type == E_PROP_DATA_TYPE_XDATA &&
			p_prop_desc->cache_offset != ILLEGAL_CACHE_OFFSET)
		{
			/* for all cached XDATA props */
			size = sizeof(XDATA)*(p_prop_desc->num_uses);
			/* corrupt the XDATA fields */
			memset(&(p_clone->props_cache.p_memory[p_prop_desc->cache_offset]),
				0, size);
		}
	}

	p_clone->props_cache.propBitSet = p_original->props_cache.propBitSet;
	p_clone->db_handle = p_original->db_handle;
	
	return stat;
}

/*===========================================================================*/
PRVFUNC	XSTATUS JOB_InvalidateCommonData(_in_ RCM_JOB *p_job)
/*!<
	\Description: Sets invalid data in job's common properties.
	\Parameters:
		\- p_job:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JOB_InvalidateCommonData)

	XSTATUS stat = X_OK;
	JOB_PROP_INFO			prop_info;
	RCM_JOB_PROPERTY_VALUE	prop_value;

	XDEBUG_ASSERT(p_job);

	prop_info.propType = E_JOB_PROP_TYPE_INTERNAL;
	prop_value.dataType = E_PROP_DATA_TYPE_ULONG;
	prop_value.value.ulongVal = XRCM_JOB_HANDLE_ILLEGAL;

	/* setting illegal job handle */
	prop_info.prop = E_COMMON_PROP_JOB_HANDLE;
	stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	/* setting illegal job handle for corresponding in parent context*/
	prop_info.prop = E_COMMON_PROP_JOB_PARENT;
	stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	/* setting illegal job handle for corresponding in child context*/
	prop_info.prop = E_COMMON_PROP_JOB_CHILD;
	stat = JOB_COMMON_SetCachedProperty(p_job, &prop_info, &prop_value);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PRVFUNC	XBOOL IsUseMatchState(
	_in_ RCM_USE_ASSIGNMENT			*p_use,
	_in_ RCM_USE_ASSIGNMENT_STATE	states_list[],
	_in_ int						list_size)
{
	int i;

	if(list_size == 0)
	{
		return XTRUE;
	}

	for(i = 0 ; i < list_size ; ++i)
	{
		if(p_use->state == states_list[i])
		{
			return XTRUE;
		}
	}

	return XFALSE;
}
