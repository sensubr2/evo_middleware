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
#ifndef _RB_JOB_H_
#define _RB_JOB_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/


/* Live properties */

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)		E_##a,
#define RCM_BCACHED_PROP(a, b, c, d)		E_##a,
#define RCM_NON_CACHED_PROP(a, b, c, d)	E_##a,

typedef enum _RB_JOB_PROP {

    E_RB_PROP_UNDEF = E_COMMON_PROP_LAST - 1,
    #include "rb_prop_def.h"
    E_RB_PROP_LAST

} RB_JOB_PROP;


/*===========================================================================*/
PUBFUNC XSTATUS RB_JOB_GetApproxDiskLimit(
                                _in_    RCM_JOB     *p_job,
                                _out_   XULONG      *p_rec_limit);
/*!<
  \Description: Returns the disk size limit for the review buffer.
  \Parameters:
      \- p_job :  the job object.
      \- p_rec_limit :  the returned limit size
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif
