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
#ifndef _LIVE_JOB_H_
#define _LIVE_JOB_H_

#include "job.h"

/*****************************************************************************\
\Include files
\*****************************************************************************/


/* Live properties */

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)			E_##a,
#define RCM_BCACHED_PROP(a, b, c, d)		E_##a,
#define RCM_NON_CACHED_PROP(a, b, c, d)		E_##a,

typedef enum _LIVE_JOB_PROP {

    E_LIVE_PROP_UNDEF = E_COMMON_PROP_LAST - 1,
    #include "live_prop_def.h"
    E_LIVE_PROP_LAST

} LIVE_JOB_PROP;

typedef enum  _F_LIVE_TUNER_IMM_CONF_DATA
{
	F_LIVE_TUNER_IMM_CONF_UNDEF = 0x0,
	F_LIVE_TUNER_IMM_CONF_MONITORED = 0x01,
	F_LIVE_TUNER_IMM_CONF_PROTECTED = 0x02,
	F_LIVE_TUNER_IMM_CONF_BOOSTED = 0x04,
	/* OPEN: this flag indicates whether the live job has lost its resources in
	a conflict.*/
	F_LIVE_TUNER_IMM_CONF_LOSER = 0x08
} F_LIVE_TUNER_IMM_CONF_DATA;

/* This definition is to be masked in the live's strategy. The chosen value is 
the MSB of a unsigned long. Currently only 6 bits are used in 
XPVR_LIVE_STRATEGY */
#define DUMMY_LIVE_STRATEGY	((XULONG)0x80000000)

typedef struct _LiveJobInfo
{
   XULONG strategy;
   XULONG priority;
   XULONG physical_id;
   XULONG creation_time;
   XULONG frontend_type;
   XBOOL is_protected;
   XBOOL is_boosted;
   XBOOL is_fake_boosted;
   XBOOL not_assigned;
   XBOOL dummy_monitored;
   XBOOL is_conf_loser;
   XBOOL jr_term;
   XBOOL force_processed;
   XBOOL is_degraded;
   XBOOL is_cc_same_service;
}LiveJobInfo;
/*****************************************************************************\
	\Coordination Functions
	Between the factory and the instances.
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS LIVE_JOB_IsSrcLocatorNull(
	_in_    RCM_JOB             *p_job,
	_out_	XBOOL				*p_si_null);

PUBFUNC XSTATUS LIVE_JOB_GetPropValues(_in_ XRCM_JOB_HANDLE job_handle, _out_ LiveJobInfo* p_live_info);
	
#endif
