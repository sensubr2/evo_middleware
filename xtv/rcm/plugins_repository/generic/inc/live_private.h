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
#ifndef _LIVE_PRIVATE_H_
#define _LIVE_PRIVATE_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Adding a new prop requires increasing the cache pool size!!! */
/*increased from 50 to 54 for adding the new property LIVE_PROP_FRONTEND_TYPE*/
/*increased from 54 to 58 for adding the new property LIVE_PROP_LIVE_PLAY_TYPE*/

#ifdef ENABLE_LP64_SUPPORT
#define LIVE_PROP_CACHE_SIZE     160
#else
#define LIVE_PROP_CACHE_SIZE     58
#endif /* ENABLE_LP64_SUPPORT */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define LIVE_DOWNCAST(p_job)      ((LIVE_JOB *)(p_job))

/* Live job object */
typedef struct _LIVE_JOB{

    RCM_JOB             baseJob;        /* Common base job data */
    RCM_DEST_LOCATOR	destination;    /* received on creation, accessed as xdata prop */
    XLOCATOR_EVENT      eventRef;       /* received on creation, not updated. Accessed as xdata prop */
    char	            cacheMemory[LIVE_PROP_CACHE_SIZE];
XBOOL				isEventNull;	/* boolean that tells if the live job has a NULL locator */

	E_JOB_PRIORITY		pre_request_priority;
	E_JOB_PRIORITY		post_request_priority;

} LIVE_JOB;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS LIVE_JOB_InitVirtualTable(_out_ JOB_INTERFACE *virtualTable);

#endif

