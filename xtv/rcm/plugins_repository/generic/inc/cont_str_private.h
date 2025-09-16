/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  \IMPLEMENTATION DETAILS:

\*****************************************************************************/
#ifndef __CONT_STR_PRIVATE_H__
#define __CONT_STR_PRIVATE_H__


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job_private.h"


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Adding a new prop requires increasing the cache pool size!!! */

/* define memory size for common properties (defined in job_prop_def.h) + for the cached property*/
#define CONT_STR_PROP_CACHE_SIZE     (3*sizeof(XULONG) + 4)



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CONT_STR_DOWNCAST(this)		((CONT_STR_JOB *)(this))

#ifndef E_XCATALOG_PROP_UNDEF
#define E_XCATALOG_PROP_UNDEF - 1
#endif


/*****************************************************************************/
/* Content stream job object */
/*****************************************************************************/

typedef struct _CONT_STR_JOB
{
	RCM_JOB baseJob;   /* Common base job data */
   	char	cacheMemory[CONT_STR_PROP_CACHE_SIZE];
	unsigned int		strategy_caching_stamp;
} CONT_STR_JOB;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS CONT_STR_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable);


#endif /* __CONT_STR_PRIVATE_H__ */

