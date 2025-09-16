/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: dispatches the configuration calls to the relevant
  objects. No much brain here.


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "rcm_common.h"
#include "observed_container.h"
#include "rcm_cfg.h"
#include "cm_api.h"
#include "rm_api.h"
#include "assigner.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* PLACE HOLDER: XDEBUG_DEFINE_FILE("rcm_cfg.c", RCM); */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*\
	\Description:
\*===========================================================================*/

/*===========================================================================*\
	\Description:
\*===========================================================================*/
PUBFUNC XSTATUS	RCM_CFG_AddJobType(RCM_JOB_FACTORY *p_jobFactory)
{
	return JOBS_AddJobFactory(p_jobFactory);
}

/*===========================================================================*\
	\Description:
\*===========================================================================*/
PUBFUNC XSTATUS RCM_CFG_AddConflictType(CONFLICT_FACTORY *p_factory)
{
	return CM_AddConcreteFactory (p_factory);
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CFG_AddResourceFactory(
				_in_	RESOURCE_FACTORY	*p_resource_factory)
{
	/* XDEBUG_DEFINE_FUNC(RCM_CFG_AddResourceFactory) */

	return RM_AddResourceFactory(p_resource_factory);
}

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CFG_AddResourceInstance(
				_in_ RCM_RESOURCE_USES_ASSIGNMENT *p_resource)
{
	/* XDEBUG_DEFINE_FUNC(RCM_CFG_AddResourceInstance) */

	return RM_AddResourceInstance(p_resource);
}
