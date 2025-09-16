/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements the JOBS API.


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "rcm_common.h"
#include "jobs_api.h"
#include "job.h"
#include "job_private.h"
#include "job_factory.h"
#include "observed_container.h"
#include "contexts_manager.h"
#include "xt_t048.h"
#include "job_resources_private.h"
/* includes for query only support */
#include "job_resources.h"
#include "job_resources_private.h"
#include "contexts_manager.h"

#include "type2str.h"/* For debug printing*/
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("jobs_api.c", RCM)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static RCM_JOB_FACTORY	*job_factories[JOBS_MAX_JOB_FACTORIES];
static int				first_free_factory = 0;

static RCM_CLIENT_EX	job_clients[JOBS_MAX_CLIENTS];
static int				first_free_client = 0;

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC RCM_JOB_FACTORY* getFactoryByType (_in_ RCM_JOB_TYPE job_type);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XRCM_JOB_HANDLE JOBS_AddJobToCurrentOBC(_in_ RCM_JOB	*p_job);
/*===========================================================================*/

/*****************************************************************************\
  \ Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_Init(void)
{
    XSTATUS  stat = X_OK;

    XDEBUG_DEFINE_FUNC(JOBS_Init)

	first_free_factory = 0;
	first_free_client = 0;

	stat = JR_Private_Init();
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS JOBS_ResetFlags(void)
{

	first_free_client = 0;


}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS	JOBS_AddJobFactory(_in_	RCM_JOB_FACTORY	*p_job_factory)
{
    XSTATUS  stat = X_OK;

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	int i;
#endif

    XDEBUG_DEFINE_FUNC(JOBS_AddJobFactory)

	/* validate jobs factory */
	XDEBUG_ASSERT(p_job_factory);
	XDEBUG_ASSERT(p_job_factory->props_table.table);

	if (first_free_factory == JOBS_MAX_JOB_FACTORIES)
	{
		XDEBUG_ASSERT_ZERO("job factories list is full");
        XERR_RAISE(stat, X_ERROR);
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	for(i = 0 ; i < first_free_factory ; ++i)
	{
		XDEBUG_ASSERT(job_factories[i] != p_job_factory);
	}
#endif

	job_factories[first_free_factory] = p_job_factory;

	++first_free_factory;

    XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_AddJobsClient(
	_in_	RCM_CLIENT_EX		*p_client,
	_out_	RCM_CLIENT_HANDLE	*p_handle)
{
    XSTATUS		stat = X_OK;
	int			i;

  XDEBUG_DEFINE_FUNC(JOBS_AddJobsClient)

    if (first_free_client == JOBS_MAX_CLIENTS)
	{
		XDEBUG_ASSERT_ZERO("job clients list is full");
        XERR_RAISE(stat, X_ERROR);
	}

	for(i = 0 ; i < first_free_client ; ++i)
	{
		/* ensuring there is no other client with given name */
		XDEBUG_ASSERT(strcmp(job_clients[i].name, p_client->name));
	}

    job_clients[first_free_client] = *p_client;

	*p_handle = (RCM_CLIENT_HANDLE)(first_free_client + 1);

	++first_free_client;

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetClientByHandle(
	_in_  RCM_CLIENT_HANDLE  clientHandle,
	_out_ RCM_CLIENT_EX         *p_client)
{
    XSTATUS  stat = X_OK;
    int      clientEntry;

    XDEBUG_DEFINE_FUNC(JOBS_GetClientByHandle)

    clientEntry = (int)clientHandle - 1;

    if ( clientEntry > JOBS_MAX_CLIENTS)
	{
		XDEBUG_ASSERT_ZERO("Illegal Client Handle");
        XERR_RAISE(stat, X_ERROR);
    }

	*p_client = job_clients[clientEntry];

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_CreateJob(
	_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
	_in_	RCM_CLIENT_HANDLE	clientHandle,
	_out_	XRCM_JOB_HANDLE		*p_jobHandle)
{
    XSTATUS              stat = X_OK;
    RCM_JOB              *p_job = XNULL;
    RCM_JOB_FACTORY			*p_job_factory = XNULL;
	RCM_JOB_TYPE		 job_type;

    XDEBUG_DEFINE_FUNC(JOBS_CreateJob)

	/* safe init */
	*p_jobHandle = XRCM_JOB_HANDLE_ILLEGAL;

	stat = RCM_GetJobType(param_bag, &job_type);
	XERR_AB(stat== X_OK);

    p_job_factory = getFactoryByType(job_type);
	XERR_AB(stat == X_OK);

	if(!p_job_factory)
	{
		XDEBUG_ASSERT_ZERO("unknown job type");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = JOB_FACTORY_CreateJob(p_job_factory, param_bag,
		clientHandle, &p_job);
	XERR_GO(stat == X_OK && p_job);

	*p_jobHandle = JOBS_AddJobToCurrentOBC(p_job);
	if(*p_jobHandle == XRCM_JOB_HANDLE_ILLEGAL)
	{
		XERR_RAISE(stat, X_ERROR);
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    JOB_Printjob (p_job);
#endif

	XDEBUG_LOW_REPORT_2(0u, "job 0x%x was created by %s",
		*p_jobHandle, p_job_factory->name);

    XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_jobHandle = XRCM_JOB_HANDLE_ILLEGAL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_CloneJob(
	_in_	XRCM_JOB_HANDLE		job_handle,
	_in_	RCM_CLIENT_HANDLE	client_handle,
	_out_	XRCM_JOB_HANDLE     *p_clone_job_handle)
{
	XDEBUG_DEFINE_FUNC(JOBS_CloneJob)

	XSTATUS			stat = X_OK;
	RCM_JOB			*p_original_job = XNULL;
	RCM_JOB			*p_clone_job = XNULL;
	XRCM_JOB_HANDLE	temp_handle;

	/* safe init */
	*p_clone_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

	stat = JOBS_GetJobByHandle(job_handle, &p_original_job);
	XERR_OK_AB(stat);

	if(!p_original_job)
	{
		XDEBUG_ASSERT_ZERO("job not found");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = JOBS_GetJobClonedChild(job_handle, &temp_handle);
	XERR_OK_AB(stat);

	if(temp_handle != XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_ASSERT_ZERO("job already has a child");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = JOB_FACTORY_CloneJob(p_original_job->p_factory, p_original_job,
		client_handle, &p_clone_job);
	XERR_OK_AB(stat);

	if(!p_clone_job)
	{
		XDEBUG_ASSERT_ZERO("job not cloned");
		XERR_RAISE(stat, X_ERROR);
	}

	*p_clone_job_handle = JOBS_AddJobToCurrentOBC(p_clone_job);
	if(*p_clone_job_handle == XRCM_JOB_HANDLE_ILLEGAL)
	{
		XERR_RAISE(stat, X_ERROR);
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	JOB_Printjob (p_clone_job);
#endif

	XDEBUG_HIGH_REPORT_2(0u, "original: 0x%x clone: 0x%x",
		job_handle, *p_clone_job_handle);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_clone_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_SetJobToReferencePoint(
	_in_	XRCM_JOB_HANDLE		job_handle,
	_in_	CONTEXT_REF_POINT	ref_point)
{
	XDEBUG_DEFINE_FUNC(JOBS_SetJobToReferencePoint)

	XSTATUS			stat = X_OK;
	RCM_JOB			*p_job = XNULL;

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_OK_AB(stat);
	XDEBUG_ASSERT(p_job);

	stat = JOB_SetToReferencePoint(p_job, ref_point);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_DestroyJob(_in_ XRCM_JOB_HANDLE job_handle)
{
	RCM_JOB			*p_job = XNULL;
	RCM_JOB_TYPE	job_type;
	RCM_JOB_FACTORY *p_job_factory = XNULL;
    XSTATUS			stat = X_OK;
	XRCM_JOB_HANDLE	attached_job;

    XDEBUG_DEFINE_FUNC(JOBS_DestroyJob)

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
    XERR_AB(stat == X_OK);

	if(!p_job)
	{
		/* job already removed, do nothing */
		XERR_RAISE(stat, X_OK);
	}

	/* remove the child clone from its parent */
	stat = JOBS_GetClonedJobParent(job_handle, &attached_job);
	XERR_OK_AB(stat);

	if(attached_job != XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_ASSERT_ZERO("destrying not a default context job");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = JOBS_GetJobClonedChild(job_handle, &attached_job);
	XERR_OK_AB(stat);

	if(attached_job != XRCM_JOB_HANDLE_ILLEGAL)
	{
		XDEBUG_ASSERT_ZERO("job has a living child clone");
		XERR_RAISE(stat, X_ERROR);
	}

	/* remove job from OBC */
	stat = OBC_RemoveItem(job_handle);
	XERR_AB(stat == X_OK);

	stat = OBC_CompleteActions();
	XERR_AB(stat == X_OK);

    stat = JOB_GetType(p_job, &job_type);
    XERR_AB(stat == X_OK);

	p_job_factory = getFactoryByType(job_type);
    XERR_AB(stat == X_OK);

	if(!p_job_factory)
	{
		XDEBUG_ASSERT_ZERO("unknown job type");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = JOB_FACTORY_DestroyJob(p_job_factory, p_job);
    XERR_AB(stat == X_OK);

	XDEBUG_LOW_REPORT_2(0u, "Job 0x%x type %d was destroyed", job_handle, job_type);
	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetJobByHandle(
	_in_  XRCM_JOB_HANDLE   jobHandle,
									 _out_ RCM_JOB			**p_job)
{
    XSTATUS   stat = X_OK;

    XDEBUG_DEFINE_FUNC(JOBS_GetJobByHandle)

	/* safe init */
	XDEBUG_ASSERT(p_job);
	*p_job = XNULL;

	stat = OBC_RetrieveObject(jobHandle, (OBC_OBJECT*)p_job);

	if (stat != X_OK)
	{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
		XDEBUG_ERROR_1(0u, "Could not find job handle 0x%x", jobHandle);
#endif /* DEBUG */
		stat = XSTATUS_OK_NO_SUCH_JOB;
	}

    XERR_OK_GO(stat);

    XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		XDEBUG_ERROR_1(0u, "No job was found for job handle 0x%x ", jobHandle);
		*p_job = XNULL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetJobInfo(
	_in_   XRCM_JOB_HANDLE  jobHandle,
	_out_  RCM_JOB_INFO	   *p_info)
{
    XSTATUS   stat = X_OK;
    RCM_JOB  *p_job;

    XDEBUG_DEFINE_FUNC(JOBS_GetJobInfo)

	stat = JOBS_GetJobByHandle (jobHandle, &p_job);
    XERR_GO(stat == X_OK);

    stat = JOB_GetInfo (p_job, p_info);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_SetJobPriority(
									_in_  XRCM_JOB_HANDLE  jobHandle,
									_in_  E_JOB_PRIORITY	priority)
{
    XSTATUS   stat = X_OK;
    RCM_JOB  *p_job;

    XDEBUG_DEFINE_FUNC(JOBS_SetJobPriority)

	stat = JOBS_GetJobByHandle (jobHandle, &p_job);
    XERR_GO(stat == X_OK);

    stat = JOB_SetPriority (p_job, priority);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_IsSameService(_in_   XRCM_JOB_HANDLE   jobHandle1,
                                   _in_   XRCM_JOB_HANDLE   jobHandle2,
                                   _out_  XBOOL             *p_isSame)
{
    XSTATUS             stat = X_OK;
    RCM_JOB             *p_job[2];
    XLOCATOR_EVENT      events[2];
	XBOOL				is_null[2];

    XDEBUG_DEFINE_FUNC(JOBS_IsSameService)

    stat = JOBS_GetJobByHandle (jobHandle1, &p_job[0]);
    XERR_GO(stat == X_OK);

    stat = JOBS_GetJobByHandle (jobHandle2, &p_job[1]);
    XERR_GO(stat == X_OK);

	stat = JOB_GetEvent(p_job[0], &events[0], &is_null[0]);
    XERR_GO(stat == X_OK);

	stat = JOB_GetEvent(p_job[1], &events[1], &is_null[1]);
    XERR_GO(stat == X_OK);

	if ((is_null[0] == XTRUE) || (is_null[1] == XTRUE))
	{
		*p_isSame = XFALSE;
	}
	else
	{
    stat = XMW_LOCATOR_IsSameService (&events[0], &events[1], p_isSame);

	/* CQ72089, CQ72553 */
	if (stat != X_OK)
	{
		/* The assumption is that if the return status is not X_OK
		then the jobs do not refer to the same service list, e.g. if one
		of the locator events is null */
		*p_isSame = XFALSE;
		XERR_RECOVER(stat);
	}
	}

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_IsSameEvent(_in_   XRCM_JOB_HANDLE   jobHandle1,
                                 _in_   XRCM_JOB_HANDLE   jobHandle2,
                                 _out_  XBOOL             *p_isSame)
{
    XSTATUS             stat = X_OK;
    RCM_JOB             *p_job[2];
    XLOCATOR_EVENT      events[2];
	XBOOL				is_null[2];
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XUCHAR event1_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];
	XUCHAR event2_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];
#endif

    XDEBUG_DEFINE_FUNC(JOBS_IsSameEvent)

	*p_isSame = XFALSE;

    stat = JOBS_GetJobByHandle (jobHandle1, &p_job[0]);
    XERR_OK_GO(stat);

    stat = JOBS_GetJobByHandle (jobHandle2, &p_job[1]);
    XERR_OK_GO(stat);

    stat = JOB_GetEvent(p_job[0], &events[0], &is_null[0]);
	if ( stat != X_OK )
	{
		XDEBUG_LOW_REPORT_1(0u, "Try to get event with job with job-handle 0x%0 ", jobHandle1);
	}
    XERR_OK_GO(stat);

    stat = JOB_GetEvent(p_job[1], &events[1], &is_null[1]);
	if ( stat != X_OK )
	{
		XDEBUG_LOW_REPORT_1(0u, "Try to get event with job with job-handle 0x%0 ", jobHandle2);
	}
    XERR_OK_GO(stat);

	if ( (is_null[1] == XTRUE) && (is_null[0] == XTRUE) )
	{
		XDEBUG_ERROR_2(0u, "these jobs have NULL locators 0x&x and 0x%x", jobHandle1, jobHandle2);
	}
	else
	{
		if ( (is_null[1] == XFALSE) && (is_null[0] == XFALSE) )
		{
    stat = XMW_LOCATOR_EVENT_IsSame (&events[0], &events[1], p_isSame);
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	if ( stat != X_OK )
	{
		TYPE2STR_XlocatorEvent(&events[0], event1_str);
		TYPE2STR_XlocatorEvent(&events[1], event2_str);
		XDEBUG_LOW_REPORT_2(0u, "After XMW_LOCATOR_EVENT_IsSame with events: %s and %s",event1_str, event2_str);
	}
#endif
    XERR_OK_GO(stat);
		}
	}

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_IsSameAssociatedDisplay(
	_in_   XRCM_JOB_HANDLE   jobHandle1,
                                             _in_   XRCM_JOB_HANDLE   jobHandle2,
                                             _out_  XBOOL             *p_isSame)
{
    XSTATUS             stat = X_OK;
    RCM_JOB             *p_job[2];
    XLOCATOR            locator[2];

    XDEBUG_DEFINE_FUNC(JOBS_IsSameAssociatedDisplay)

    *p_isSame = XFALSE;

    stat = JOBS_GetJobByHandle (jobHandle1, &p_job[0]);
    XERR_GO(stat == X_OK);

    stat = JOBS_GetJobByHandle (jobHandle2, &p_job[1]);
    XERR_GO(stat == X_OK);

    /* get the associated display of the two jobs */

	stat = JOB_GetAssociatedDisplay(p_job[0], &locator[0] );
    XERR_GO(stat == X_OK);

    stat = JOB_GetAssociatedDisplay(p_job[1], &locator[1] );
    XERR_GO(stat == X_OK);

    stat = XMW_LOCATOR_IsSame (&locator[0], &locator[1], p_isSame);
    XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetContextId(
                    _in_    XRCM_JOB_HANDLE     jobHandle,
                    _out_   XULONG              *p_ContextId)
{
    XSTATUS             stat = X_OK;
    RCM_JOB             *p_job;
    XLOCATOR            locator;
    XUCHAR              tag;
    XDEBUG_DEFINE_FUNC(JOBS_GetContextId)

    stat = JOBS_GetJobByHandle (jobHandle, &p_job);
    XERR_GO(stat == X_OK);

    /* get the associated display of the job */

    stat = JOB_GetAssociatedDisplay(p_job, &locator );
    XERR_GO(stat == X_OK);

    tag = locator.type.event.tag & 0xF0;

    if(tag == XLOCATOR_TYPE_CONTEXT)
    {
        *p_ContextId = locator.type.context.context_id;;
    }
    else
    {
        stat == X_ERROR;
    }
    XERR_GO(stat == X_OK);

    XDEBUG_EXIT_POINT;
    return stat;

}


/*===========================================================================*/
PUBFUNC XSTATUS JOBS_UpdateJob(
                _in_    XRCM_JOB_HANDLE     job_handle,
                _in_    JOB_UPDATE_INFO     *p_update_info,
                _out_  JOB_PRIORITY_CHANGE  *p_effect)
{
    RCM_JOB     *p_job = XNULL;
    XSTATUS     stat = X_OK;

    XDEBUG_DEFINE_FUNC(JOBS_UpdateJob)

	stat = JOBS_GetJobByHandle(job_handle, &p_job);
    XERR_AB(stat == X_OK && p_job);

    stat = JOB_Update(p_job, p_update_info, p_effect);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetJobClonedChild (
	_in_  XRCM_JOB_HANDLE job,
	_out_ XRCM_JOB_HANDLE *p_childJob)
{
    XSTATUS					stat = X_OK;
	RCM_JOB					*p_job;
    RCM_JOB_PROPERTY_VALUE  propValue;

	XDEBUG_DEFINE_FUNC(JOBS_GetJobClonedChild)

    stat = JOBS_GetJobByHandle (job, &p_job);
	XERR_OK_AB(stat);

    stat = JOB_GetProp (p_job, E_COMMON_PROP_JOB_CHILD, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);

	*p_childJob = propValue.value.ulongVal;

    XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetClonedJobParent (
	_in_  XRCM_JOB_HANDLE job,
	_out_ XRCM_JOB_HANDLE *p_parentJob)
{
    XSTATUS					stat = X_OK;
	RCM_JOB					*p_job;
    RCM_JOB_PROPERTY_VALUE  propValue;

	XDEBUG_DEFINE_FUNC(JOBS_GetClonedJobParent)

    stat = JOBS_GetJobByHandle (job, &p_job);
	XERR_OK_AB(stat);

    stat = JOB_GetProp (p_job, E_COMMON_PROP_JOB_PARENT, PROP_USE_ILLEGAL, &propValue);
	XERR_OK_AB(stat);

	*p_parentJob = propValue.value.ulongVal;

    XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetPropItemHandle(
								_in_		RCM_JOB_TYPE    type,
	_in_out_	JOB_PROP_INFO	*p_prop_info)
{
	XDEBUG_DEFINE_FUNC(JOBS_GetPropItemHandle)

	XSTATUS stat = X_OK;
	RCM_JOB_FACTORY *p_job_factory;

	XDEBUG_ASSERT(p_prop_info);

	p_job_factory = getFactoryByType(type);
	XERR_AB(stat == X_OK);

	if(!p_job_factory)
	{
		XDEBUG_ASSERT_ZERO("unknown job type");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = JOB_FACTORY_GetPropItemHandle(p_job_factory, p_prop_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_ReleasePropItemHandle(
								_in_		RCM_JOB_TYPE    type,
	_in_		JOB_PROP_INFO	*p_prop_info)
{
	XDEBUG_DEFINE_FUNC(JOBS_ReleasePropItemHandle)

	XSTATUS stat = X_OK;
	RCM_JOB_FACTORY *p_job_factory;

	XDEBUG_ASSERT(p_prop_info);

	p_job_factory = getFactoryByType(type);
	XERR_AB(stat == X_OK);

	if(!p_job_factory)
	{
		XDEBUG_ASSERT_ZERO("unknown job type");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = JOB_FACTORY_ReleasePropItemHandle(p_job_factory, p_prop_info);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetAssignmentResult(
	_in_	XRCM_JOB_HANDLE					job_handle,
	_out_	RCM_ASSIGNMENT_REQUEST_STATUS	*p_result)
{
	XDEBUG_DEFINE_FUNC(JOBS_GetAssignmentResult)

	XSTATUS stat = X_OK;
	RCM_JOB *p_job;

	/* get the job object */
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_AB(stat == X_OK);

	/* redirect the call */
	stat = JOB_GetAssignmentResult(p_job, p_result);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_UpdateDB(_in_ RCM_JOB *p_job)
{
	XDEBUG_DEFINE_FUNC(JOBS_UpdateDB)

	XSTATUS				stat = X_OK;
	XRCM_JOB_HANDLE		job_handle;

	XDEBUG_ASSERT(p_job);

	stat = JOB_GetHandle(p_job, &job_handle);
	XERR_OK_AB(stat);

	stat = OBC_UpdateObject(job_handle);
	XERR_OK_AB(stat);

	stat = OBC_CompleteActions();
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOBS_GetRequirementStatus(
	_in_	XRCM_JOB_HANDLE			job_handle,
	_out_	JOB_REQUIREMENT_STATUS	*p_status)
{
	XDEBUG_DEFINE_FUNC(JOBS_GetRequirementStatus)

    XSTATUS stat = X_OK;
	RCM_JOB *p_job;

	/* get the job object */
	stat = JOBS_GetJobByHandle(job_handle, &p_job);
	XERR_AB(stat == X_OK);

	stat = JOB_GetRequirementStatus(p_job, p_status);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS	JOBS_ReplaceJob (
				  _in_		XRCM_JOB_HANDLE		orig_job_handle,
				  _in_		RCM_JOB_PARAMS_HANDLE	pbag_handle,
				  _in_		RCM_CLIENT_HANDLE	client_handle,
				  _out_ 	XRCM_JOB_HANDLE		*p_new_job_handle)
{

	XDEBUG_DEFINE_FUNC(JOBS_ReplaceJob)

	XSTATUS		stat = X_OK;
	RCM_JOB		*p_job;
	RCM_JOB		*p_orig_job;


	/* Create the new job with the given job params */
	stat = JOBS_CreateJob(pbag_handle, client_handle, p_new_job_handle);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobByHandle(*p_new_job_handle, &p_job);
	XERR_OK_AB(stat);

	stat = JOBS_GetJobByHandle(orig_job_handle, &p_orig_job);
	XERR_OK_AB(stat);

	/* Copy the assignments from the original job into the new job.*/
	stat = JR_Init(&p_job->job_resources);
	XERR_OK_AB(stat);

	stat = JR_Clone(&p_orig_job->job_resources, &p_job->job_resources);
	XERR_OK_AB(stat);

	/* Destroy the origianl job */
	stat = JOBS_DestroyJob(orig_job_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS	JOBS_UpdateJobStrategy (
				  _in_		XRCM_JOB_HANDLE			job_handle,
				  _in_		XULONG					strategy)
{
    XSTATUS   stat = X_OK;
    RCM_JOB  *p_job;

    XDEBUG_DEFINE_FUNC(JOBS_UpdateJobStrategy)

	stat = JOBS_GetJobByHandle (job_handle, &p_job);
    XERR_GO(stat == X_OK);

    stat = JOB_UpdateJobStrategy (p_job, strategy);
	XERR_OK_AB(stat);

    XDEBUG_EXIT_POINT;
	return stat;
}


/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC RCM_JOB_FACTORY* getFactoryByType(_in_ RCM_JOB_TYPE job_type)
/*!<
	\Description: Return the factory generating jobs of this type. XNULL if
	no factory found.
	\Parameters:
		\- job_type
	\Returns: X_OK or X_ERROR
\*===========================================================================*/
{
	/* XDEBUG_DEFINE_FUNC(getFactoryByType) */

	int	i;

	/* search for the relevant job factory */
	for(i = 0 ; i < first_free_factory ; ++i)
	{
		if(job_factories[i]->type == job_type)
		{
			return job_factories[i];
		}
	}

	return XNULL;
}

/*===========================================================================*/
PRVFUNC XRCM_JOB_HANDLE JOBS_AddJobToCurrentOBC(_in_ RCM_JOB *p_job)
/*!<
	\Description: Adds the given job to currently active OBC.
	\Parameters:
		\- p_job:
  \Returns: X_OK or E_XRROR
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(JOBS_AddJobToCurrentOBC)

    XSTATUS                 stat = X_OK;
    XRCM_JOB_HANDLE         job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    OBC                     obc;

	XDEBUG_ASSERT(p_job);

	stat = RCM_CONTEXT_GetCurrentOBC(&obc);
	XERR_OK_AB(stat);

	if(!obc)
	{
		XDEBUG_ASSERT_ZERO("not a valid OBC");
		XERR_RAISE(stat, X_ERROR);
	}

	/* Adding the job's pointer to the jobs' container */
	stat = OBC_AddItem(obc, p_job, &job_handle);
	XERR_AB(stat == X_OK && job_handle != OBC_ILLEGAL_HANDLE);

	XDEBUG_HIGH_REPORT_3(0u, "adding item in 0x%x to obc in 0x%x with handle 0x%x",
		p_job, obc, job_handle);

	/* set job OBC handle property */
    stat = JOB_SetPropNumber(p_job, E_COMMON_PROP_JOB_HANDLE, PROP_USE_ILLEGAL, job_handle);
	XERR_AB(stat == X_OK);

	/* completion of addition only after self reference is set */
	stat = OBC_CompleteActions();
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	}

	return job_handle;
}
