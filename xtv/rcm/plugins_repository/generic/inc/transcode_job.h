/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  \IMPLEMENTATION DETAILS:

  \Author:

\*****************************************************************************/
#ifndef __TRANSCODE_JOB_H__
#define __TRANSCODE_JOB_H__

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Transcoding properties */
#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)       E_##a,
#define RCM_BCACHED_PROP(a, b, c, d)      E_##a,
#define RCM_NON_CACHED_PROP(a, b, c, d)   E_##a,

/* Properties which are specific to Transcode job type.
   Must be squential to the common job properties (which are common to all job types)
   since the property enumeration is also the entry to its cached value */
typedef enum _TRANSCODE_JOB_PROP
{

   E_TRANSCODE_JOB_PROP_UNDEF = E_COMMON_PROP_LAST - 1,

#include "transcode_job_prop_def.h"

   E_TRANSCODE_JOB_PROP_LAST

} TRANSCODE_JOB_PROP;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS      TRANSCODE_JOB_GetCatalogProperty(
											_in_ XCATHANDLE db_handle,
											_in_ XPROGHANDLE progHandle, 
											_in_ XCATALOG_PROP prop, 
											_out_ RCM_JOB_PROPERTY_VALUE* p_propVal);

/*!<
  \Description: Returns catalog prop value for the specific program handle and the catalog property.
  \Parameters:
	\- db_handle :  the job's db handle.
      \- progHandle :  the job's program handle.
      \- prop :  catalog property
      \- p_propVal :  output param, prop value
  \Returns: X_OK or X_ERROR
\*===========================================================================*/
PUBFUNC XPROGHANDLE  TRANSCODE_JOB_GetProgHandle(_in_ RCM_JOB* p_job);
#endif /* __TRANSCODE_JOB_H__ */
