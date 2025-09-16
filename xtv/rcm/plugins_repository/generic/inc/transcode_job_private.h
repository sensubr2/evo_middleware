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
#ifndef __TRANSCODE_JOB_PRIVATE_H__
#define __TRANSCODE_JOB_PRIVATE_H__

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job_private.h"
#include "transcode_job.h"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Adding a new prop requires increasing the cache pool size!!! */

#ifdef ENABLE_LP64_SUPPORT
#define TRANSCODE_JOB_PROP_CACHE_SIZE  50
#else
#define TRANSCODE_JOB_PROP_CACHE_SIZE  30
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define TRANSCODE_JOB_DOWNCAST(this)   ((TRANSCODE_JOB *) (this))

/* TBD: to be entered to xcatalog */
#ifndef E_XCATALOG_PROP_UNDEF
#define E_XCATALOG_PROP_UNDEF - 1
#endif
/*****************************************************************************/

/* Transcoding job object */

/*****************************************************************************/
typedef struct _TRANSCODE_JOB
{
   RCM_JOB  baseJob; /* Common base job data */
   XPROGHANDLE	prog_handle;
   char     cacheMemory[TRANSCODE_JOB_PROP_CACHE_SIZE];
} TRANSCODE_JOB;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS   TRANSCODE_JOB_InitVirtualTable(_out_ JOB_INTERFACE* virtualTable);


/*================================Private Functions End ===========================================*/
#endif /* __TRANSCODE_JOB_PRIVATE_H__ */
