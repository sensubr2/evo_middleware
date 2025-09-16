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
#ifndef _RB_PRIVATE_H_
#define _RB_PRIVATE_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Adding a new prop requires increasing the cache pool size!!! */
/*increased from 35 to 39 for adding new property RB_PROP_FRONTEND_TYPE*/
/*increased from 39 to 44 for adding new property RB_PROP_IS_FORGROUND & RB_PROP_USER_PRIORITY*/

#ifdef ENABLE_LP64_SUPPORT
#define RB_PROP_CACHE_SIZE     88
#else
#define RB_PROP_CACHE_SIZE     44
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define RB_DOWNCAST(p_job)      ((RB_JOB *)(p_job))


/* Live job object */
typedef struct _RB_JOB{

    RCM_JOB             baseJob;   /* Common base job data */
    RCM_DEST_LOCATOR	destination;
	XLOCATOR_EVENT		eventRef;
    char	            cacheMemory[RB_PROP_CACHE_SIZE];

} RB_JOB;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS RB_JOB_InitVirtualTable(_in_out_ JOB_INTERFACE *virtualTable);

#endif
