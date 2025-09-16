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
#ifndef __CONT_STR_JOB_H__
#define __CONT_STR_JOB_H__

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* content streaming job properties */

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_BCACHED_PROP(a, b, c, d)		E_##a,

/* Properties which are specific to Content streaming job type.
   Must be squential to the common job properties (which are common to all job types)
   since the property enumeration is also the entry to its cached value */

typedef enum _CONT_STR_JOB_PROP {

	E_REC_PROP_UNDEF = E_COMMON_PROP_LAST - 1,

	#include "cont_str_prop_def.h"

	E_CONT_STR_PROP_LAST

} CONT_STR_JOB_PROP;

#endif /* __CONT_STR_JOB_H__ */

