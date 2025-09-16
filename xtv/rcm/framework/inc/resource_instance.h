/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of *this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: RESOURCE_INSTANCE represents a base class for all specific
  resources in the system.
  The instance module has the following:
	1.Ability to detrmine whether it can be assigned to a specific job.
	2.Supplying iterator over jobs that holding/pending/releasing it.
	3.Returning information about itself.
  
\*****************************************************************************/

#ifndef _RESOURCE_INSTANCE_H_
#define _RESOURCE_INSTANCE_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm_common.h"
#include "rm_common.h"
#include "resource_factory.h"
#include "job_resources.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*===========================================================================*/
typedef XBOOL (*RI_CanAssign)(
                _in_    RESOURCE_INSTANCE				*this,
				_in_	XRCM_JOB_HANDLE					job_handle,
                _in_    RCM_RESOURCE_USES_ASSIGNMENT	*p_resource_request,
                _out_   RM_RESOURCE_ASSIGNMENT			*p_resource_assignment);
/*!<
  \Description: Decides whether instance can be assigned to job according to
  its request. The assign algorithm may change between each resource type.
  \Parameters: 
      \- this : Pointer to the instance itself.
	  \- job_handle : Handle for the requesting job.
      \- p_resource_request : Pointer to job request.
      \- p_resource_assignment : The assignment for the job with this instance
	  see definition of RM_RESOURCE_ASSIGNMENT in rm_common.h
  \Returns: X_TRUE when resource can be assigned otherwise XFALSE.
			
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*RI_GetResourceInfo)(
			    _in_		RESOURCE_INSTANCE			*this,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);
/*!<
  \Description: Returns information about the resource. 
  \Parameters: 
      \- this : Pointer to the resource instance.
      \- p_resource_query : see definition of RM_RESOURCE_QUERY.
  \Returns: X_OK when no problems occurred
			X_ERROR otherwise.
\*===========================================================================*/


/*****************************************************************************\
  Debug definitions
\*****************************************************************************/
#ifdef DEBUG_RESOURCES_STATE

#define DEBUG_MAX_RELEASEING    (10) /* max concurrent releasing jobs */
#define DEBUG_STATE_TRACKING    (2) /* keep current and old state */
#define DEBUG_OLD_STATE          0
#define DEBUG_NEW_STATE          1

typedef struct _REOSURCE_RELATED_JOBS {
    XRCM_JOB_HANDLE     assignedJob;
    XRCM_JOB_HANDLE     pendingJob;
    XRCM_JOB_HANDLE     releasingJobs[DEBUG_MAX_RELEASEING];
    int                 max_releasing;
} REOSURCE_RELATED_JOBS;
#endif
/*****************************************************************************/


/* This struct represents a resource instance. */
struct _RESOURCE_INSTANCE
{
	/* Virtual functions	*/
	RI_CanAssign					canAssign;
	RI_GetResourceInfo				getResourceInfo;
	/* resource's data */
	RCM_RESOURCE_USES_ASSIGNMENT	resource_data;
	/*Indicates whether the instance is enable*/
	XBOOL							is_enable;

#ifdef DEBUG_RESOURCES_STATE
    REOSURCE_RELATED_JOBS           state[DEBUG_STATE_TRACKING];
#endif
};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif/*_RESOURCE_INSTANCE_H_*/
