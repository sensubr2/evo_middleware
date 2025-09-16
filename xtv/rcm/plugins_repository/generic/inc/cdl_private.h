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
#ifndef _CDL_PRIVATE_H_
#define _CDL_PRIVATE_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job_private.h"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CDL_DOWNCAST(this)		((CDL_JOB *)(this))

/* define memory size for common properties (defined in job_prop_def.h) + CDL XLOCATOR property*/
#define CDL_PROP_CACHE_SIZE     ((3*sizeof(XULONG))+sizeof(XDATA))
/*****************************************************************************/
/* Recording job object */
/*****************************************************************************/

typedef struct _CDL_JOB{
	RCM_JOB				baseJob;   /* Common base job data */
	XPROGHANDLE			prog_handle;
	XPROGRAM_ID			prog_id;
	RCM_ASSIGN_PURPOSE	assign_purpose;
    char	            cacheMemory[CDL_PROP_CACHE_SIZE];
} CDL_JOB;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS CDL_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable);

PUBFUNC XSTATUS CDL_FACTORY_CreateFactory(
	_out_ RCM_JOB_FACTORY **p_cdl_factory);


#endif /* _CDL_PRIVATE_H_ */

