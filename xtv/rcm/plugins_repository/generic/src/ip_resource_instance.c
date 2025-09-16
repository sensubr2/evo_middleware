/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implements the function's virtual table of
  RESOURCE_INSTANCE.

  Ip resource is degenerate resource, since it is not a shareable resource and
  since the assumption is that whenever there is request to IP it is available.
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rm_common.h"
#include "ip_resource_instance.h"
#include "job.h"
#include "rcm_proj_defs.h"
#include "xtv1_037.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ip_resource_instance.c", RCM)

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

/*===========================================================================*/
/* Private static functions
\*===========================================================================*/

PRVFUNC XBOOL IP_INSTANCE_CanAssign(
                 _in_    RESOURCE_INSTANCE				*_this,
				 _in_	 XRCM_JOB_HANDLE				job_handle,
                 _in_    RCM_RESOURCE_USES_ASSIGNMENT    *p_resource_request,
                 _out_   RM_RESOURCE_ASSIGNMENT			*p_resource_assignment);

PRVFUNC XSTATUS	IP_INSTANCE_GetResourceInfo(
				_in_		RESOURCE_INSTANCE           *_this,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS IP_INSTANCE_Init(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT *p_ip,
					_out_	IP_INSTANCE					 *_this)
{
	/* assign the virtual functions to their implementation	*/
	_this->canAssign		= IP_INSTANCE_CanAssign;
	_this->getResourceInfo	= IP_INSTANCE_GetResourceInfo;

	/* Initiate the resource data fields	*/
	_this->resource_data.resource_identifier = p_ip->resource_identifier;
	_this->is_enable			= XTRUE;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL IP_INSTANCE_CanAssign(
                _in_    RESOURCE_INSTANCE				*_this,
				_in_	XRCM_JOB_HANDLE					job_handle,
                _in_    RCM_RESOURCE_USES_ASSIGNMENT    *p_resource_request,
                _out_   RM_RESOURCE_ASSIGNMENT			*p_resource_assignment)
/*!<
	\Description: Checks if IP can be assign. In current implementatino the 
	assumptuion is that if there is a request of IP the IP is available.
	Therefor the function returns always true. 
	For more details see resource_instance.h
\---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IP_INSTANCE_CanAssign)

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)job_handle;
	p_rcm_un_used_var = (char*)p_resource_request;

	/* set resource information */
	p_resource_assignment->resource = _this->resource_data;
	p_resource_assignment->resource.use_assignments[0].state =
				E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	p_resource_assignment->assign_result = F_ASSIGN_METHOD_ASSIGNED;
	XDEBUG_ASSERT(p_resource_request->use_assignments[0].resource_use.use_type == 
		E_RCM_USE_TYPE_IP_BANDWIDTH);

	p_resource_assignment->resource.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_IP_BANDWIDTH;
	p_resource_assignment->resource.num_uses = 1;
		
	
	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS	IP_INSTANCE_GetResourceInfo(
				_in_		RESOURCE_INSTANCE           *_this,
				_in_out_	RM_RESOURCE_QUERY			*p_resource_query)
{
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)_this;
	p_rcm_un_used_var = (char*)p_resource_query;

	/* TBD: Do we want to implement query such as IS_IP_FREE in order to check that when
	we assign IP it is free. */
	return X_OK;
}

/*============================  E   O    F  =================================*/
