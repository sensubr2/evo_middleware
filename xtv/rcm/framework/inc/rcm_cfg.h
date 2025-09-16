/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: concentrate all the configuration calls. The idea is that the
  implementor of a configurator for a specific platform, would have one entry
  point for all the plug-ins. This way makes it easier to know what plug-ins
  need to be collected.


\*****************************************************************************/
#ifndef _RCM_CFG_H_
#define _RCM_CFG_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "job_factory.h"
#include "conflict_factory.h"
#include "rcm.h"
#include "resource_factory.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS	RCM_CFG_AddJobType(_in_ RCM_JOB_FACTORY *p_jobFactory);

PUBFUNC XSTATUS RCM_CFG_AddConflictType(CONFLICT_FACTORY *p_factory);

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CFG_AddResourceFactory(
				_in_	RESOURCE_FACTORY	*p_resource_factory);					
/*!<			
  \Description: Adds a resource factory.
  \Parameters: 
	\- p_resource_factory : resource-factory to be added.
  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CFG_AddResourceInstance(
				_in_	RCM_RESOURCE_USES_ASSIGNMENT 		*p_resource);
/*!<			
  \Description: Adds a resource instance.
  \Parameters: 
	\- p_resource : The resource that is added.
  \Returns: X_OK when no problems occurred, X_ERROR otherwise.
\*===========================================================================*/

#endif /* _RCM_CFG_H_ */

