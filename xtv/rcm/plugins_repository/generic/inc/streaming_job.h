/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  \IMPLEMENTATION DETAILS:

  \Author: Prabhu S

\*****************************************************************************/
#ifndef __STREAMING_JOB_H__
#define __STREAMING_JOB_H__

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "rcm_common.h"
#include "job_private.h"
#include "job.h"

/* Streaming job properties */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)     a,
#define RCM_BCACHED_PROP(a, b, c, d)    a,
#define RCM_NON_CACHED_PROP(a, b, c, d) a,

/* Properties which are specific to Streaming job type.
   Must be squential to the common job properties (which are common to all job types)
   since the property enumeration is also the entry to its cached value */
typedef enum _STREAMING_JOB_PROP
{
    E_STREAMING_PROP_UNDEF  = E_COMMON_PROP_LAST - 1,

#include "streaming_job_prop_def.h"

    E_STREAMING_PROP_LAST

} STREAMING_JOB_PROP;

#ifdef ENABLE_LP64_SUPPORT
#define STREAMING_JOB_PROP_CACHE_SIZE   122
#else
#define STREAMING_JOB_PROP_CACHE_SIZE   82
#endif /* ENABLE_LP64_SUPPORT */

typedef struct _RCM_STREAMING_DEST_LOCATOR
{
    XLOCATOR_CONTEXT    context;
} RCM_STREAMING_DEST_LOCATOR;

typedef struct _STREAMING_JOB
{
    RCM_JOB                     baseJob;                /* Common base job data */
    XLOCATOR_EVENT              src_locator;            /* received on creation, not updated. Accessed as xdata prop */
    RCM_STREAMING_DEST_LOCATOR  destination_locator;    /* received on creation, accessed as xdata prop */
    XBOOL                       is_src_locator_null;
    char                        cacheMemory[STREAMING_JOB_PROP_CACHE_SIZE];
} STREAMING_JOB;

#define STREAMING_JOB_DOWNCAST(this)    ((STREAMING_JOB *) (this))

PUBFUNC XSTATUS    STREAMING_JOB_InitVirtualTable(_out_ JOB_INTERFACE* virtualTable);

#endif /*__STREAMING_JOB_H__*/
