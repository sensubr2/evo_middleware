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
#ifndef _RECORDING_JOB_H_
#define _RECORDING_JOB_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* convert duration in milisec to seconds */
#ifndef PC_TEST
#define MSEC_DURATION_TO_SEC(duration)     (duration / 1000)
#else
#define MSEC_DURATION_TO_SEC(duration)     (duration)
#endif

/* Recording properties */

#undef RCM_CACHED_PROP
#undef RCM_BCACHED_PROP
#undef RCM_NON_CACHED_PROP

#define RCM_CACHED_PROP(a, b, c, d)			E_##a,
#define RCM_BCACHED_PROP(a, b, c, d)		E_##a,
#define RCM_NON_CACHED_PROP(a, b, c, d)		E_##a,


/* Properties which are specific to Recording job type.
   Must be squential to the common job properties (which are common to all job types)
   since the property enumeration is also the entry to its cached value */

typedef enum _REC_JOB_PROP {

	E_REC_PROP_UNDEF = E_COMMON_PROP_LAST - 1,

	#include "recording_prop_def.h"

	E_REC_PROP_LAST

} REC_JOB_PROP;

typedef enum _REC_JOB_STRATEGY{
	/* dummy */
	E_REC_JOB_STRATEGY_UNDEF = 0,

	/* reminder */
	E_REC_JOB_STRATEGY_REMINDER,

	/* RB dummy */
	E_REC_JOB_STRATEGY_RB_DUMMY,

	/* Toggled off recording */
	E_REC_JOB_STRATEGY_TOGGLED_OFF,

	/* A true, good, simple recording (may also be manual) */
	E_REC_JOB_STRATEGY_RECORD,

	/* A recording job that is either being deleted or is ghost */
	E_REC_JOB_STRATEGY_INVISIBLE,

	/* dummy */
	E_REC_JOB_STRATEGY_LAST
} REC_JOB_STRATEGY;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RECORDING_JOB_GetStrategy(
	_in_    RCM_JOB             *p_job,
	_out_   REC_JOB_STRATEGY    *p_strategy);
/*!<
  \Description: Returns current startegy of the job: background, foreground,
                reminder, invisible etc. (See REC_JOB_STRATEGY values)
  \Parameters:
      \- this :  the job object.
      \- p_strategy : strategy value
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL RECORDING_JOB_IsPVOD(_in_  RCM_JOB  *p_job);
/*!<
  \Description: Returns whether the job is a pVOD asset or not, i.e has PUSH
                booking type and is on the network quota.
                For projects without pVOD support - will always return false.
  \Parameters:
      \- this :  the job object.
  \Returns: XTRUE if recording is pVOD else XFALSE
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL RECORDING_JOB_IsBDL(_in_  RCM_JOB  *p_job);
/*!<
  \Description: Returns whether the job is a BDL (Broadcast Download) asset.
  \Parameters:
      \- this :  the job object.
  \Returns: XTRUE if recording is BDL else XFALSE
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RECORDING_JOB_GetApproxDiskLimit(
                                _in_    RCM_JOB     *p_job,
                                _out_   XULONG      *p_rec_limit);
/*!<
  \Description: Returns the disk size limit for a specific recording.
  \Parameters:
      \- p_job :  the job object.
      \- p_rec_limit :  the returned limit size
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS REC_GetCatalogProperty (
	_in_	XCATHANDLE				db_handle,
	_in_	XPROGHANDLE				progHandle,
	_in_	XCATALOG_PROP			prop,
	_out_	RCM_JOB_PROPERTY_VALUE  *p_propVal);
/*!<
  \Description: Returns the disk size limit for a specific recording.
  \Parameters:
      \- p_job :  the job object.
      \- p_rec_limit :  the returned limit size
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XPROGHANDLE REC_GetProgHandle(_in_ RCM_JOB *p_job);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL REC_IsFg(_in_ RCM_JOB *p_job);
/*!<
	\Description: Returns true if the record job is a FG recording (defined by
		E_REC_PROP_IS_FOREGROUND property.
	\Parameters:
		\- p_job :  the job object.
	\Returns: XTRUE or XFALSE

	This method is supposed to be called only when the runtime profile indicates
	E_PLG_CONFIG_FLAG_FG_BG_SUPPORT and the record's strategy is 
	E_REC_JOB_STRATEGY_RECORD. Both conditions are guarded with assert and 
	function returns XFALSE in error conditions.

\*===========================================================================*/



#endif /* _RECORDING_JOB_H_ */
