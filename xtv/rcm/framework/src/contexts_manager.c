/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This module is responsible for creating

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <math.h>
#include <limits.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "obc_views.h"
#include "contexts_manager.h"
#include "views_manager.h"
#include "jobs_api.h"
#include "job.h"
#include "job_private.h"
#include "job_factory.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define ILLEAGAL_CONTEXT_INDEX  (-1)


/* context item in contexts stack */
typedef struct _CONTEXT_INFO  {

	int					obcIdx;
	CONTEXT_REF_POINT	refPointType;

}CONTEXT_INFO;



/* item in the an array of obcs */
typedef struct OBC_ITEM {
	OBC		obc;
	XBOOL   in_use;
} OBC_ITEM;




XDEBUG_DEFINE_FILE("contexts_manager.c", RCM)


/*****************************************************************************\
	\Private Functions Declarations
\*****************************************************************************/
PRVFUNC XSTATUS CreateContextsOBCs (void);
PRVFUNC XSTATUS AllocateOBC(_in_ int max_items, _out_ int *p_obcIdx);
PRVFUNC XSTATUS FreeOBC(_in_ int obcIdx);

PRVFUNC XSTATUS CreateContextJobs(
								  _in_	OBC_READ_ITERATOR	itr,
								  _in_	RCM_CLIENT_HANDLE	client,
								  _in_	CONTEXT_REF_POINT	ref_point);

PRVFUNC XSTATUS DestroyContextJobs(_in_	OBC  currentContextOBC);

#ifdef DEAD_CODE

PRVFUNC XSTATUS SetJobContextData(
	_in_out_	RCM_JOB			*p_job,
	_in_		XRCM_JOB_HANDLE	job_handle,
	_in_		XRCM_JOB_HANDLE	parent_handle,
	_in_		XRCM_JOB_HANDLE	child_handle);

#endif

/*===========================================================================*/
PRVFUNC XSTATUS RCM_CONTEXT_AttachJobs(
	_in_ XRCM_JOB_HANDLE parent,
	_in_ XRCM_JOB_HANDLE child);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XSTATUS RCM_CONTEXT_DetachJobs(
	_in_ XRCM_JOB_HANDLE parent,
	_in_ XRCM_JOB_HANDLE child);
/*===========================================================================*/

/*****************************************************************************\
	\Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* list of all OBCs */
static OBC_ITEM		obcs_list[RCM_MAX_OBCS];
static int			defaultOBCIndex = -1; /* index of default OBC in obcs_list */


/* contexts stack  */
static CONTEXT_INFO contextStack[RCM_MAX_CONTEXTS];

/* index to the latest context */
static int	stackHead = ILLEAGAL_CONTEXT_INDEX;

/* index to the current active context */
static int	currentContext = ILLEAGAL_CONTEXT_INDEX;

/*****************************************************************************\
\Public Functions Bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_Init(void){

	XSTATUS stat = X_OK;

	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_Init)

	/* create obcs */
	stat = CreateContextsOBCs ();
	XERR_OK_AB(stat);

	/* on boot the real OBC is loaded */
	currentContext = 0;
	contextStack[currentContext].obcIdx = defaultOBCIndex;
	contextStack[currentContext].refPointType = E_CTX_REF_POINT_CLEAN;

	/* need placeholder to the head of the stack since current
	   context index can be lower (by SwitchToParentContext etc.)*/
	stackHead = currentContext;

	obcs_list[defaultOBCIndex].in_use = XTRUE;

	/* create views */
	stat = VIEWS_MANAGER_CreateViews();
	XERR_OK_AB(stat);

	/* views manager should be notified about active OBC for
    	accesing the correct shared views instances */

	stat = VIEWS_MANAGER_SetCurrentOBC (defaultOBCIndex);
	XERR_OK_AB(stat);


	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_Open(
					_in_	int									jobs_num,
					_in_	OBC_READ_ITERATOR					itr,
					_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET 	*p_resources,
					_in_	RCM_CLIENT_HANDLE					client,
					_in_	CONTEXT_REF_POINT					ref_point)
{

	XSTATUS	  stat = X_OK;


	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_Open)

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_resources;

	/* check that the input iterator is legal */
	XDEBUG_ASSERT( itr != XNULL );

	/* check there is enough space in stack */
	if ( stackHead == (RCM_MAX_CONTEXTS - 1) ) {

		XDEBUG_ASSERT_ZERO ("context stack overflow \n");
		XERR_RAISE(stat, X_ERROR); /* for nondebug */
	}


	/* get available OBC */
	stat = AllocateOBC (jobs_num, &contextStack[stackHead+1].obcIdx);
    XERR_OK_GO(stat);

	/* open a new context in stack */
	stackHead++;

	/* the current context is the new created one */
	currentContext = stackHead;
	contextStack[currentContext].refPointType = ref_point;

	/* views manager should be notified about active OBC for
	accesing the correct shared views instances */

	stat = VIEWS_MANAGER_SetCurrentOBC (contextStack[currentContext].obcIdx);
	XERR_OK_AB(stat);

	stat = CreateContextJobs(itr, client, ref_point);
    XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_Close(void)
{

	XSTATUS	  stat = X_OK;
	OBC		  obc;

	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_Close)

	/* assert if the current context is not the head of the stack
	   that is to enforce restore of original context after explicitly
	   switching current context with a previous one (SwitchToParent etc.) */

	if ( currentContext != stackHead ) {
		XDEBUG_ASSERT_ZERO ("can't close switched context \n");
		XERR_RAISE(stat, X_ERROR); /* for nondebug */
	}


	/* check it is legal to close context */
	if ( stackHead == 0 ) {
		XDEBUG_ASSERT_ZERO ("can't close default context \n");
		XERR_RAISE(stat, X_ERROR); /* for nondebug */
	}


	obc = obcs_list[contextStack[currentContext].obcIdx].obc;

	/* clean all jobs */
	stat = DestroyContextJobs (obc);
    XERR_OK_GO(stat);

	/* free current OBC */
	stat = FreeOBC (contextStack[currentContext].obcIdx);
    XERR_OK_GO(stat);

	stackHead--;
	currentContext = stackHead;

	/* views manager should be notified about active OBC for
	accesing the correct shared views instances */
	stat = VIEWS_MANAGER_SetCurrentOBC (contextStack[currentContext].obcIdx);
	XERR_OK_AB(stat);


	XDEBUG_EXIT_POINT;

	return stat;
}



/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_SwitchToParent(void)
{
	XSTATUS	  stat = X_OK;

	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_SwitchToParent)

	if ( currentContext == 0 ) {
		XDEBUG_ASSERT_ZERO ("current context has no parent \n");
		XERR_RAISE(stat, X_ERROR); /* for nondebug */
	}

	currentContext--;

	/* views manager should be notified about active OBC for
	accesing the correct shared views instances */
	stat = VIEWS_MANAGER_SetCurrentOBC (contextStack[currentContext].obcIdx);
	XERR_OK_AB(stat);


	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_SwitchToChild(void)
{
	XSTATUS	  stat = X_OK;

	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_SwitchToChild)

	if ( currentContext == stackHead) {
		XDEBUG_ASSERT_ZERO ("current context has no child \n");
		XERR_RAISE(stat, X_ERROR); /* for nondebug */
	}

	currentContext++;

	/* views manager should be notified about active OBC for
	accesing the correct shared views instances */
	stat = VIEWS_MANAGER_SetCurrentOBC (contextStack[currentContext].obcIdx);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_ResetCurrentContext(void)
{
	XSTATUS				stat = X_OK;
	OBC					currentOBC;
	XRCM_JOB_HANDLE		jobHandle;
	OBC_READ_ITERATOR	itr;
	int					numReturned;
	XBOOL				isDirty;


	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_ResetCurrentContext)

	currentOBC = obcs_list[contextStack[currentContext].obcIdx].obc;

	/* get iterator over the default view of the obc */
	stat = OBC_View_GetIterator (currentOBC, OBC_DEFAULT_VIEW, &itr);
    XERR_OK_AB(stat);

    stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &isDirty);
    XERR_OK_AB(stat);

	/* go over all jobs in obc default view and reset */
	while (numReturned == 1) {

		stat = RCM_CONTEXT_ResetJob (jobHandle);
	    XERR_OK_AB(stat);

	    stat = OBC_Iterator_GetNext(itr, 1, &jobHandle, &numReturned, &isDirty);
	    XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_ResetJob(_in_ XRCM_JOB_HANDLE	jobHandle)
{
	return JOBS_SetJobToReferencePoint(jobHandle,
		contextStack[currentContext].refPointType);
}

#ifdef DEAD_CODE
/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_GetResources(
	_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	**p_resources_addr)
{
	XSTATUS	  stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_GetResources)

	XDEBUG_ASSERT_ZERO ("function is not implemented yet \n");

	return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_GetCurrentOBC(_out_ OBC *p_obc)
{
	XDEBUG_DEFINE_FUNC(GetCurrentOBC)

	/* ensuring init */
	XDEBUG_ASSERT(currentContext > -1);

	return RCM_CONTEXT_GetOBCbyIndex(
		contextStack[currentContext].obcIdx, p_obc);
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_IsRCMOnDefaultContext(void)
{
    XDEBUG_DEFINE_FUNC(RCM_CONTEXT_IsRCMOnDefaultContext)

    if(currentContext==0)
    {
        return XTRUE;
    }
    else
    {
        return XFALSE;
    }
    
}


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_GetOBCbyIndex(
	_in_  int obcIdx,
										  _out_ OBC *p_obc)
{
	XDEBUG_DEFINE_FUNC(GetCurrentOBC)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(obcIdx >= 0);
	XDEBUG_ASSERT(obcIdx < RCM_MAX_CONTEXTS);
	XDEBUG_ASSERT(p_obc);

	*p_obc = obcs_list[obcIdx].obc;

	return stat;
}

/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/


/*---------------------------------------------------------------------------*\
 * Description: Creates all OBCs
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CreateContextsOBCs (void)
{

	XDEBUG_DEFINE_FUNC(CreateContextsOBCs)

	XSTATUS				stat = X_OK;
	int					obcs_num;
	int					obc_idx;
	OBC_DESCRIPTION		*p_obc_desc = XNULL;

	/* get number of OBCs */
	stat = OBC_VIEWS_GetNumberOfOBCs(&obcs_num);
	XERR_OK_AB(stat);

	XDEBUG_LOW_REPORT_1(0u, "number of OBCs %d\n", obcs_num);

	/* create all OBCs */
	for (obc_idx = 0; obc_idx < obcs_num; obc_idx++)
	{
		obcs_list[obc_idx].in_use = XFALSE;

		stat = OBC_VIEWS_GetOBCDescription(obc_idx, &p_obc_desc);
		XERR_OK_AB(stat);

		stat = OBC_Create(p_obc_desc->max_items, &obcs_list[obc_idx].obc);
		XERR_OK_AB(stat);

		if (p_obc_desc->is_default) {
			defaultOBCIndex = obc_idx;
		}
	}

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*\
 * Description: Allocate a free OBC for context use
\*---------------------------------------------------------------------------*/
/*===========================================================================*/
PRVFUNC XSTATUS AllocateOBC(_in_ int max_items, _out_ int *p_obcIdx)
{
	XDEBUG_DEFINE_FUNC(AllocateOBC)

	XSTATUS				stat = X_OK;
	OBC_DESCRIPTION		*p_obc_desc;
	int					obc_idx;
    int                 impreciseSize_idx;
    XULONG				imprecise_diff, gap;
	int					obcs_num;

	*p_obcIdx = -1;
    impreciseSize_idx = -1;
    imprecise_diff = LONG_MAX; /* set max value */

	/* get number of OBCs */
	stat = OBC_VIEWS_GetNumberOfOBCs(&obcs_num);
	XERR_OK_AB(stat);

	/* search for an empty OBC in the requested size */
	for (obc_idx = 0; obc_idx < obcs_num; obc_idx++) {

		if ( !obcs_list[obc_idx].in_use ) {

			stat = OBC_VIEWS_GetOBCDescription(obc_idx, &p_obc_desc);
	        XERR_AB(stat == X_OK);

            /* try founding free obc with the requested jobs size */
            if (p_obc_desc->max_items == max_items ){
				*p_obcIdx = obc_idx;
				obcs_list[obc_idx].in_use = XTRUE;
				break;
			}
            else if( p_obc_desc->max_items > max_items ){
                /* in case the exact number not found get the closest size */
                gap = (XULONG) ((XULONG)p_obc_desc->max_items - (XULONG)max_items);

                if ( gap < imprecise_diff ) {
                    impreciseSize_idx = obc_idx;
                    imprecise_diff = gap;
				}
            }
		}
	}

    /* if precise size was not found get the closest found size */
    if ( *p_obcIdx == -1 && impreciseSize_idx != -1 ) {
        *p_obcIdx = impreciseSize_idx;
        obcs_list[impreciseSize_idx].in_use = XTRUE;
    }

	/* num of OBCs must be configured correctly for the project use! */
	XDEBUG_ASSERT( *p_obcIdx != -1);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*\
 * Description: Free a used OBC
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS FreeOBC(_in_ int obcIdx)
{
	XSTATUS 	stat = X_OK;

	/* XDEBUG_DEFINE_FUNC(FreeOBC) */

	obcs_list[obcIdx].in_use = XFALSE;
	return stat;
}



/*---------------------------------------------------------------------------*\
 * Description: Create cloned jobs of the new created obc
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CreateContextJobs(
	_in_	OBC_READ_ITERATOR	itr,
	_in_	RCM_CLIENT_HANDLE	client,
	_in_	CONTEXT_REF_POINT	ref_point)
{

	XSTATUS				stat = X_OK;

	XRCM_JOB_HANDLE		jobHandle;
	XRCM_JOB_HANDLE		newJobHandle;
	int					numReturned;
	XBOOL				isDirty;

	XDEBUG_DEFINE_FUNC(CreateContextJobs)

	/* add to the OBC all jobs relevant for the new context */
	do {
		stat = OBC_Iterator_GetNext(
                    itr, 1, &jobHandle, &numReturned, &isDirty);
		XERR_OK_AB(stat);

		if(numReturned > 0)
		{
			stat = JOBS_CloneJob (jobHandle, client, &newJobHandle);
			XERR_OK_GO(stat);

			stat = RCM_CONTEXT_AttachJobs(jobHandle, newJobHandle);
			XERR_OK_AB(stat);

			stat = JOBS_SetJobToReferencePoint(newJobHandle, ref_point);
			XERR_OK_AB(stat);
		}
	} while(numReturned > 0);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*\
 * Description: Destroy all jobs of the obc
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DestroyContextJobs(_in_	OBC  currentContextOBC)
{

	XSTATUS				stat = X_OK;
	XSTATUS				itr_stat = X_ERROR;
	OBC_READ_ITERATOR	itr;
	XRCM_JOB_HANDLE		job_handle;
	XRCM_JOB_HANDLE		parent_handle;
	int					numReturned;
	XBOOL				isDirty;
	RCM_JOB				*p_job;

	XDEBUG_DEFINE_FUNC(DestroyContextJobs)

	/* get iterator over the default view of the obc */
	itr_stat = OBC_View_GetIterator(currentContextOBC, OBC_DEFAULT_VIEW, &itr);
	stat = itr_stat;
    XERR_OK_AB(stat);

    do {
		stat = OBC_Iterator_GetNext(
			itr, 1, &job_handle, &numReturned, &isDirty);
		XERR_OK_AB(stat);

		if(numReturned > 0)
		{
			stat = JOBS_GetClonedJobParent(job_handle, &parent_handle);
			XERR_OK_AB(stat);

			stat = RCM_CONTEXT_DetachJobs(parent_handle, job_handle);
			XERR_OK_AB(stat);

			stat = JOBS_GetJobByHandle(job_handle, &p_job);
			XERR_OK_AB(stat);

			stat = JOB_FACTORY_DestroyJob(p_job->p_factory, p_job);
			XERR_OK_AB(stat);
		}
	} while(numReturned > 0);

	stat = OBC_Clean(currentContextOBC);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if(itr_stat == X_OK)
	{
		itr_stat = OBC_View_ReleaseIterator(itr);
		XDEBUG_ASSERT(itr_stat == X_OK);
	}

	return stat;
}

#ifdef DEAD_CODE

/*---------------------------------------------------------------------------*\
 * Description: sets the job handle and the parent and child handles
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetJobContextData(
                                _in_out_    RCM_JOB         *p_job,
                                _in_        XRCM_JOB_HANDLE job_handle,
                                _in_        XRCM_JOB_HANDLE parent_handle,
                                _in_        XRCM_JOB_HANDLE child_handle)
{
	XDEBUG_DEFINE_FUNC(SetJobContextData)

    XSTATUS                 stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(job_handle != XRCM_JOB_HANDLE_ILLEGAL);

	/* setting self ID */
    stat = JOB_SetPropNumber(p_job, E_COMMON_PROP_JOB_HANDLE, PROP_USE_ILLEGAL, job_handle);
	XERR_OK_AB(stat);

	/* setting the child's ID */
    stat = JOB_SetPropNumber(p_job, E_COMMON_PROP_JOB_CHILD, PROP_USE_ILLEGAL, child_handle);
	XERR_OK_AB(stat);

	/* setting the parent's ID */
    stat = JOB_SetPropNumber(p_job, E_COMMON_PROP_JOB_PARENT, PROP_USE_ILLEGAL, parent_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}

#endif


/*---------------------------------------------------------------------------*\
 \Description: Sets the given couple as parent-child.
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_CONTEXT_AttachJobs(
                                    _in_ XRCM_JOB_HANDLE parent,
                                    _in_ XRCM_JOB_HANDLE child)
{
	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_AttachJobs)

    XSTATUS                 stat = X_OK;
    RCM_JOB                 *p_parentJob = XNULL;
    RCM_JOB                 *p_childJob = XNULL;

	XDEBUG_ASSERT(parent != child);
	XDEBUG_ASSERT(parent != XRCM_JOB_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(child != XRCM_JOB_HANDLE_ILLEGAL);

    stat = JOBS_GetJobByHandle (parent, &p_parentJob);
    XERR_OK_AB(stat);

    stat = JOBS_GetJobByHandle (child, &p_childJob);
    XERR_OK_AB(stat);

	/* setting the parent's child */
    stat = JOB_SetPropNumber(p_parentJob, E_COMMON_PROP_JOB_CHILD, PROP_USE_ILLEGAL, child);
	XERR_OK_AB(stat);

	/* setting the child's parent */
    stat = JOB_SetPropNumber(p_childJob, E_COMMON_PROP_JOB_PARENT, PROP_USE_ILLEGAL, parent);

	XDEBUG_EXIT_POINT;

	return stat;
}


/*---------------------------------------------------------------------------*\
\Description: Opposed to AttachJobs it unties the relation between the two jobs
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RCM_CONTEXT_DetachJobs(
                                    _in_ XRCM_JOB_HANDLE parent,
                                    _in_ XRCM_JOB_HANDLE child)
{
	XDEBUG_DEFINE_FUNC(RCM_CONTEXT_DetachJobs)

    XSTATUS                 stat = X_OK;
    RCM_JOB                 *p_parentJob = XNULL;
    RCM_JOB                 *p_childJob = XNULL;

	XDEBUG_ASSERT(parent != child);
	XDEBUG_ASSERT(parent != XRCM_JOB_HANDLE_ILLEGAL);
	XDEBUG_ASSERT(child != XRCM_JOB_HANDLE_ILLEGAL);

    stat = JOBS_GetJobByHandle (parent, &p_parentJob);
    XERR_OK_AB(stat);

    stat = JOBS_GetJobByHandle (child, &p_childJob);
    XERR_OK_AB(stat);

	/* setting the parent's child */
    stat = JOB_SetPropNumber(p_parentJob, E_COMMON_PROP_JOB_CHILD, PROP_USE_ILLEGAL, XRCM_JOB_HANDLE_ILLEGAL);
	XERR_OK_AB(stat);

	/* setting the child's parent */
    stat = JOB_SetPropNumber(p_childJob, E_COMMON_PROP_JOB_PARENT, PROP_USE_ILLEGAL, XRCM_JOB_HANDLE_ILLEGAL);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}
