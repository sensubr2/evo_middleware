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
#ifndef _DA_PRIVATE_H_
#define _DA_PRIVATE_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job_private.h"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Adding a new prop requires increasing the cache pool size!!! 
3 XULONG is for the common properties and the speciifc: 2 XDATA +1 XULONG */
#define DA_PROP_CACHE_SIZE    (3*sizeof(XULONG) + 2*sizeof(XDATA) + sizeof(XULONG))

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DA_DOWNCAST(p_job)      ((DA_JOB *)(p_job))

/* Data Acquisition job object */
typedef struct _DA_JOB{

    RCM_JOB             baseJob;        /* Common base job data */
	XLOCATOR_DECODER	destination;    /* received on creation, accessed as xdata prop */
    XLOCATOR_EVENT      eventLoc;       /* received on creation, not updated. Accessed as xdata prop */
	char	            cacheMemory[DA_PROP_CACHE_SIZE];
} DA_JOB;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS DA_JOB_InitVirtualTable(_out_ JOB_INTERFACE *virtualTable);

#endif /* _DA_PRIVATE_H_ */
