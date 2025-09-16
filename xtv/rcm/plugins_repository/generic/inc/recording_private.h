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
#ifndef _RECORDING_PRIVATE_H_
#define _RECORDING_PRIVATE_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job_private.h"
#include "recording_job.h"


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Adding a new prop requires increasing the cache pool size!!! */

/* REC_PROP_BOOKCONF_DATA is changed from XUCHAR to XUSHORT, since the MAX_CONCURRENT_BOOKING_CONFLICTS 
is 4, 4bytes addition + 4 bytes for the new property added REC_PROP_FRONTEND_TYPE , so REC_PROP_CACHE_SIZE 
is increased from 74 to 82*/

#ifdef ENABLE_LP64_SUPPORT
#define REC_PROP_CACHE_SIZE     130
#else
#define REC_PROP_CACHE_SIZE     82
#endif /* ENABLE_LP64_SUPPORT */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define REC_DOWNCAST(this)		((REC_JOB *)(this))

/* TBD: to be entered to xcatalog */
#ifndef E_XCATALOG_PROP_UNDEF
#define E_XCATALOG_PROP_UNDEF - 1
#endif

/* start addition for job resources stub */
typedef enum _REC_JOB_REQ_MODE{
    E_REC_JOB_REQ_MODE_UNDEF = 0,
    E_REC_JOB_REQ_MODE_BEFORE,
    E_REC_JOB_REQ_MODE_PTT,
    E_REC_JOB_REQ_MODE_RECORDING,
    E_REC_JOB_REQ_MODE_STORED,
    E_REC_JOB_REQ_MODE_LAST
} REC_JOB_REQ_MODE;
/* end addition for job resources stub */

/*
== To be defined in job_resources.h ==
#define JOB_RESOURCES_ILLEGAL_CONFIG_ID	(-1)
*/

/*
== Two fields are needed to be added to REC_JOB:
int tuner_id;
REC_JOB_REQ_MODE	position;
*/


/*****************************************************************************/
/* Recording job object */
/*****************************************************************************/

typedef struct _REC_JOB{
	RCM_JOB baseJob;   /* Common base job data */
    	char	cacheMemory[REC_PROP_CACHE_SIZE];
	REC_JOB_STRATEGY	strategy;
	unsigned int		strategy_caching_stamp;
} REC_JOB;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS REC_JOB_InitVirtualTable (_out_ JOB_INTERFACE *virtualTable);

#endif /* _RECORDING_PRIVATE_H_ */

