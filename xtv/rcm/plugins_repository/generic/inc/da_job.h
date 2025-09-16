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
#ifndef _DA_JOB_H_
#define _DA_JOB_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job.h"

/* DA properties */

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)			E_##a,
#define RCM_BCACHED_PROP(a, b, c, d)		E_##a,
#define RCM_NON_CACHED_PROP(a, b, c, d)		E_##a,

typedef enum _DA_JOB_PROP {

    E_DA_PROP_UNDEF = E_COMMON_PROP_LAST - 1,
    #include "da_prop_def.h"
    E_DA_PROP_LAST

} DA_JOB_PROP;


#endif /* _DA_JOB_H_ */
